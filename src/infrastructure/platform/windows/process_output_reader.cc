#include "infrastructure/platform/windows/process_output_reader.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/platform/windows/process_command_line_converter.h"

namespace phase::infrastructure::platform::windows {

ProcessOutput ProcessOutputReader::Run(const std::filesystem::path& executable,
                                       const std::vector<std::string>& arguments,
                                       ProcessErrorLineConsumer* error_line_consumer,
                                       std::stop_token stop_token) {
  const std::string program = core::io::PathTextConverter::Run(executable);
  if (!executable.is_absolute()) {
    throw std::invalid_argument("The program path " + program + " must be absolute.");
  }
  std::wstring command_line = ProcessCommandLineConverter::Run(executable, arguments);
  ChildHandles handles = CreateHandles(program);
  void* process = Spawn(executable, &command_line, &handles, program);
  ProcessOutputReader reader(error_line_consumer);
  return reader.ReadUntilExit(process, &handles, stop_token);
}

ProcessOutputReader::ProcessOutputReader(ProcessErrorLineConsumer* error_line_consumer)
    : collector_(error_line_consumer) {}

ProcessOutputReader::ChildHandles ProcessOutputReader::CreateHandles(const std::string& program) {
  ChildHandles handles;
  if (!OpenHandles(&handles)) {
    const DWORD pipe_error = ::GetLastError();
    CloseChildHandles(&handles);
    throw std::runtime_error("Could not create pipes for " + program + ": " +
                             SystemErrorText(pipe_error) + ".");
  }
  return handles;
}

bool ProcessOutputReader::OpenHandles(ChildHandles* handles) {
  const bool are_pipes_ready =
      ::CreatePipe(&handles->output_read, &handles->output_write, nullptr,
                   static_cast<DWORD>(kReadChunkBytes_)) != 0 &&
      ::CreatePipe(&handles->error_read, &handles->error_write, nullptr,
                   static_cast<DWORD>(kReadChunkBytes_)) != 0 &&
      ::SetHandleInformation(handles->output_write, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) !=
          0 &&
      ::SetHandleInformation(handles->error_write, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) != 0;
  if (!are_pipes_ready) {
    return false;
  }
  SECURITY_ATTRIBUTES inheritable = {static_cast<DWORD>(sizeof(SECURITY_ATTRIBUTES)), nullptr,
                                     TRUE};
  const HANDLE input = ::CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                     &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (input == INVALID_HANDLE_VALUE) {
    return false;
  }
  handles->input = input;
  return true;
}

void* ProcessOutputReader::Spawn(const std::filesystem::path& executable,
                                 std::wstring* command_line, ChildHandles* handles,
                                 const std::string& program) {
  void* process = nullptr;
  const unsigned long spawn_error = StartWithHandles(executable, command_line, *handles, &process);
  CloseHandleIfOpen(&handles->input);
  CloseHandleIfOpen(&handles->output_write);
  CloseHandleIfOpen(&handles->error_write);
  if (process == nullptr) {
    CloseReadHandles(handles);
    throw std::runtime_error("Could not start " + program + ": " + SystemErrorText(spawn_error) +
                             ".");
  }
  return process;
}

unsigned long ProcessOutputReader::StartWithHandles(const std::filesystem::path& executable,
                                                    std::wstring* command_line,
                                                    const ChildHandles& handles, void** process) {
  std::array<HANDLE, kInheritedHandleCount_> inherited_handles = {
      handles.input, handles.output_write, handles.error_write};
  SIZE_T attribute_list_bytes = 0;
  ::InitializeProcThreadAttributeList(nullptr, kAttributeCount_, 0, &attribute_list_bytes);
  std::unique_ptr<unsigned char[]> attribute_list_storage(new unsigned char[attribute_list_bytes]);
  LPPROC_THREAD_ATTRIBUTE_LIST attribute_list =
      reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attribute_list_storage.get());
  const bool is_attribute_list_ready =
      ::InitializeProcThreadAttributeList(attribute_list, kAttributeCount_, 0,
                                          &attribute_list_bytes) != 0;
  const bool is_handle_list_set =
      is_attribute_list_ready &&
      ::UpdateProcThreadAttribute(attribute_list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                  inherited_handles.data(),
                                  inherited_handles.size() * sizeof(HANDLE), nullptr, nullptr) != 0;
  BOOL is_created = FALSE;
  PROCESS_INFORMATION process_information = {};
  if (is_handle_list_set) {
    STARTUPINFOEXW startup = {};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = handles.input;
    startup.StartupInfo.hStdOutput = handles.output_write;
    startup.StartupInfo.hStdError = handles.error_write;
    startup.lpAttributeList = attribute_list;
    is_created = ::CreateProcessW(executable.c_str(), command_line->data(), nullptr, nullptr, TRUE,
                                  CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                                  &startup.StartupInfo, &process_information);
  }
  const DWORD spawn_error = is_created == FALSE ? ::GetLastError() : ERROR_SUCCESS;
  if (is_attribute_list_ready) {
    ::DeleteProcThreadAttributeList(attribute_list);
  }
  if (is_created != FALSE) {
    ::CloseHandle(process_information.hThread);
    *process = process_information.hProcess;
  }
  return spawn_error;
}

ProcessOutput ProcessOutputReader::ReadUntilExit(void* process, ChildHandles* handles,
                                                 std::stop_token stop_token) {
  std::thread output_thread;
  try {
    output_thread =
        std::thread(&ProcessOutputReader::ReadOutputUntilClosed, this, handles->output_read);
    const std::stop_callback stop_callback(
        stop_token, std::bind_front(&ProcessOutputReader::Terminate, process));
    ReadErrorUntilClosed(handles->error_read);
  } catch (...) {
    Terminate(process);
    Reap(process);
    ::CloseHandle(process);
    StopOutputThread(&output_thread);
    CloseReadHandles(handles);
    throw;
  }
  output_thread.join();
  CloseReadHandles(handles);
  const ProcessOutput exit_status = Reap(process);
  const bool was_stopped = stop_token.stop_requested();
  ::CloseHandle(process);
  if (output_failure_) {
    std::rethrow_exception(output_failure_);
  }
  return collector_.Finish(exit_status, was_stopped);
}

void ProcessOutputReader::ReadOutputUntilClosed(void* output_handle) {
  char buffer[kReadChunkBytes_];
  bool is_appending = true;
  while (true) {
    DWORD count = 0;
    if (::ReadFile(output_handle, buffer, static_cast<DWORD>(sizeof(buffer)), &count, nullptr) ==
            0 ||
        count == 0) {
      return;
    }
    if (!is_appending) {
      continue;
    }
    try {
      collector_.AppendOutputBytes(std::string_view(buffer, count));
    } catch (...) {
      output_failure_ = std::current_exception();
      is_appending = false;
    }
  }
}

void ProcessOutputReader::ReadErrorUntilClosed(void* error_handle) {
  std::string buffer(kReadChunkBytes_, '\0');
  while (true) {
    DWORD count = 0;
    if (::ReadFile(error_handle, buffer.data(), static_cast<DWORD>(buffer.size()), &count,
                   nullptr) == 0 ||
        count == 0) {
      return;
    }
    collector_.AppendErrorBytes(std::string_view(buffer.data(), count));
  }
}

void ProcessOutputReader::StopOutputThread(std::thread* output_thread) {
  if (!output_thread->joinable()) {
    return;
  }
  const HANDLE thread = output_thread->native_handle();
  while (::WaitForSingleObject(thread, kCancelRetryMilliseconds_) == WAIT_TIMEOUT) {
    ::CancelSynchronousIo(thread);
  }
  output_thread->join();
}

ProcessOutput ProcessOutputReader::Reap(void* process) {
  ProcessOutput exit_status;
  DWORD exit_code = 0;
  if (::WaitForSingleObject(process, INFINITE) != WAIT_OBJECT_0 ||
      ::GetExitCodeProcess(process, &exit_code) == 0) {
    exit_status.set_exit_code(-1);
    return exit_status;
  }
  exit_status.set_exit_code(static_cast<int>(exit_code));
  exit_status.set_term_signal(0);
  return exit_status;
}

void ProcessOutputReader::Terminate(void* process) {
  ::TerminateProcess(process, kTerminatedExitCode_);
}

void ProcessOutputReader::CloseHandleIfOpen(void** handle) {
  if (*handle != nullptr) {
    ::CloseHandle(*handle);
    *handle = nullptr;
  }
}

void ProcessOutputReader::CloseChildHandles(ChildHandles* handles) {
  CloseHandleIfOpen(&handles->output_read);
  CloseHandleIfOpen(&handles->output_write);
  CloseHandleIfOpen(&handles->error_read);
  CloseHandleIfOpen(&handles->error_write);
  CloseHandleIfOpen(&handles->input);
}

void ProcessOutputReader::CloseReadHandles(ChildHandles* handles) {
  CloseHandleIfOpen(&handles->output_read);
  CloseHandleIfOpen(&handles->error_read);
}

std::string ProcessOutputReader::SystemErrorText(unsigned long error_code) {
  wchar_t* message = nullptr;
  const DWORD length = ::FormatMessageW(
      FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
      nullptr, error_code, 0, reinterpret_cast<wchar_t*>(&message), 0, nullptr);
  std::wstring wide_text = length > 0 ? std::wstring(message, length) : std::wstring();
  if (message != nullptr) {
    ::LocalFree(message);
  }
  while (!wide_text.empty() && (wide_text.back() <= L' ' || wide_text.back() == L'.')) {
    wide_text.pop_back();
  }
  std::string text = core::io::PathTextConverter::Run(std::filesystem::path(wide_text));
  if (text.empty()) {
    text = "System error";
  }
  return text + " (error " + std::to_string(error_code) + ")";
}

}  // namespace phase::infrastructure::platform::windows
