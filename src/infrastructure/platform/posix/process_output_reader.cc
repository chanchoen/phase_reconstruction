#include "infrastructure/platform/posix/process_output_reader.h"

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <string_view>

#include "core/io/path/path_text_converter.h"

extern char** environ;

namespace phase::infrastructure::platform::posix {

ProcessOutput ProcessOutputReader::Run(const std::filesystem::path& executable,
                                       const std::vector<std::string>& arguments,
                                       ProcessErrorLineConsumer* error_line_consumer,
                                       std::stop_token stop_token) {
  if (!executable.is_absolute()) {
    throw std::invalid_argument("The program path " + core::io::PathTextConverter::Run(executable) +
                                " must be absolute.");
  }
  ChildPipes pipes = CreatePipes(executable);
  const pid_t process = Spawn(executable, arguments, &pipes);
  return ReadUntilExit(process, &pipes, error_line_consumer, stop_token);
}

ProcessOutputReader::ChildPipes ProcessOutputReader::CreatePipes(
    const std::filesystem::path& executable) {
  std::optional<std::array<int, 2>> output = CreatePipe();
  std::optional<std::array<int, 2>> error = output.has_value() ? CreatePipe() : std::nullopt;
  if (!output.has_value() || !error.has_value()) {
    const int pipe_error = errno;
    if (output.has_value()) {
      ClosePipe(&*output);
    }
    throw std::runtime_error("Could not create pipes for " +
                             core::io::PathTextConverter::Run(executable) + ": " +
                             std::strerror(pipe_error) + ".");
  }
  ChildPipes pipes;
  pipes.output = *output;
  pipes.error = *error;
  return pipes;
}

std::optional<std::array<int, 2>> ProcessOutputReader::CreatePipe() {
  std::array<int, 2> descriptors = {-1, -1};
  if (::pipe(descriptors.data()) != 0) {
    return std::nullopt;
  }
  for (const auto& descriptor : descriptors) {
    if (::fcntl(descriptor, F_SETFD, FD_CLOEXEC) != 0) {
      const int fcntl_error = errno;
      ClosePipe(&descriptors);
      errno = fcntl_error;
      return std::nullopt;
    }
  }
  return descriptors;
}

pid_t ProcessOutputReader::Spawn(const std::filesystem::path& executable,
                                 const std::vector<std::string>& arguments, ChildPipes* pipes) {
  std::string program = core::io::PathTextConverter::Run(executable);
  std::vector<std::string> argument_storage(arguments);
  std::vector<char*> argument_vector;
  argument_vector.reserve(argument_storage.size() + 2);
  argument_vector.push_back(program.data());
  for (auto& argument : argument_storage) {
    argument_vector.push_back(argument.data());
  }
  argument_vector.push_back(nullptr);

  pid_t process = -1;
  const int spawn_status = SpawnWithPipes(program, &argument_vector, *pipes, &process);
  CloseDescriptor(&pipes->output[kWriteEnd_]);
  CloseDescriptor(&pipes->error[kWriteEnd_]);
  if (spawn_status != 0) {
    CloseReadEnds(pipes);
    throw std::runtime_error("Could not start " + program + ": " + std::strerror(spawn_status) +
                             ".");
  }
  return process;
}

int ProcessOutputReader::SpawnWithPipes(const std::string& program,
                                        std::vector<char*>* argument_vector,
                                        const ChildPipes& pipes, pid_t* process) {
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, kNullDevice_, O_RDONLY, 0);
  posix_spawn_file_actions_adddup2(&actions, pipes.output[kWriteEnd_], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, pipes.error[kWriteEnd_], STDERR_FILENO);
  posix_spawnattr_t attributes;
  posix_spawnattr_init(&attributes);
  short flags = POSIX_SPAWN_SETPGROUP;
#if defined(__APPLE__)
  flags |= POSIX_SPAWN_CLOEXEC_DEFAULT;
#endif
  posix_spawnattr_setflags(&attributes, flags);
  posix_spawnattr_setpgroup(&attributes, 0);
  const int spawn_status = posix_spawn(process, program.c_str(), &actions, &attributes,
                                       argument_vector->data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  posix_spawnattr_destroy(&attributes);
  return spawn_status;
}

ProcessOutput ProcessOutputReader::ReadUntilExit(pid_t process, ChildPipes* pipes,
                                                 ProcessErrorLineConsumer* error_line_consumer,
                                                 std::stop_token stop_token) {
  ProcessOutputCollector collector(error_line_consumer);
  try {
    const std::stop_callback stop_callback(
        stop_token, std::bind_front(&ProcessOutputReader::KillGroup, process));
    ReadUntilClosed(pipes->output[kReadEnd_], pipes->error[kReadEnd_], &collector);
  } catch (...) {
    KillGroup(process);
    CloseReadEnds(pipes);
    Reap(process);
    throw;
  }
  CloseReadEnds(pipes);
  const ProcessOutput exit_status = Reap(process);
  return collector.Finish(exit_status, stop_token.stop_requested());
}

void ProcessOutputReader::ReadUntilClosed(int output_descriptor, int error_descriptor,
                                          ProcessOutputCollector* collector) {
  std::string buffer(kReadChunkBytes_, '\0');
  std::array<pollfd, 2> descriptors = {
      {{output_descriptor, POLLIN, 0}, {error_descriptor, POLLIN, 0}}};
  std::size_t open_count = descriptors.size();
  while (open_count > 0) {
    const int ready = ::poll(descriptors.data(), descriptors.size(), -1);
    if (ready < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::runtime_error(std::string("Waiting for child process output failed: ") +
                               std::strerror(errno) + ".");
    }
    for (auto& entry : descriptors) {
      if (entry.fd >= 0 && entry.revents != 0 &&
          !ReadReadyDescriptor(output_descriptor, &entry.fd, &buffer, collector)) {
        --open_count;
      }
    }
  }
}

bool ProcessOutputReader::ReadReadyDescriptor(int output_descriptor, int* descriptor,
                                              std::string* buffer,
                                              ProcessOutputCollector* collector) {
  const ssize_t count = ::read(*descriptor, buffer->data(), buffer->size());
  if (count < 0 && (errno == EINTR || errno == EAGAIN)) {
    return true;
  }
  if (count <= 0) {
    *descriptor = -1;
    return false;
  }
  const std::string_view bytes(buffer->data(), static_cast<std::size_t>(count));
  if (*descriptor == output_descriptor) {
    collector->AppendOutputBytes(bytes);
  } else {
    collector->AppendErrorBytes(bytes);
  }
  return true;
}

ProcessOutput ProcessOutputReader::Reap(pid_t process) {
  ProcessOutput exit_status;
  int status = 0;
  pid_t waited = -1;
  do {
    waited = ::waitpid(process, &status, 0);
  } while (waited < 0 && errno == EINTR);
  if (waited < 0) {
    exit_status.set_exit_code(-1);
    return exit_status;
  }
  if (WIFEXITED(status)) {
    exit_status.set_exit_code(WEXITSTATUS(status));
    exit_status.set_term_signal(0);
  } else if (WIFSIGNALED(status)) {
    exit_status.set_exit_code(-1);
    exit_status.set_term_signal(WTERMSIG(status));
  }
  return exit_status;
}

void ProcessOutputReader::KillGroup(pid_t process) {
  if (::kill(-process, SIGKILL) != 0) {
    ::kill(process, SIGKILL);
  }
}

void ProcessOutputReader::CloseDescriptor(int* descriptor) {
  if (*descriptor >= 0) {
    ::close(*descriptor);
    *descriptor = -1;
  }
}

void ProcessOutputReader::ClosePipe(std::array<int, 2>* descriptors) {
  CloseDescriptor(&(*descriptors)[kReadEnd_]);
  CloseDescriptor(&(*descriptors)[kWriteEnd_]);
}

void ProcessOutputReader::CloseReadEnds(ChildPipes* pipes) {
  CloseDescriptor(&pipes->output[kReadEnd_]);
  CloseDescriptor(&pipes->error[kReadEnd_]);
}

}  // namespace phase::infrastructure::platform::posix
