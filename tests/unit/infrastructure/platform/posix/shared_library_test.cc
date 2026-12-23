#include "infrastructure/platform/posix/shared_library.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::platform::posix {

static std::string SystemCLibraryName() {
#if defined(__APPLE__)
  return "/usr/lib/libSystem.B.dylib";
#else
  return "libc.so.6";
#endif
}

TEST(SharedLibraryTest, FileNameFollowsThePlatformConvention) {
#if defined(__APPLE__)
  EXPECT_EQ(SharedLibrary::FileName("vulkan", 1), "libvulkan.1.dylib");
  EXPECT_EQ(SharedLibrary::FileName("llama", 0), "libllama.0.dylib");
#else
  EXPECT_EQ(SharedLibrary::FileName("vulkan", 1), "libvulkan.so.1");
  EXPECT_EQ(SharedLibrary::FileName("llama", 0), "libllama.so.0");
#endif
}

TEST(SharedLibraryTest, OpensTheSystemCLibraryAndResolvesItsSymbols) {
  std::string reason;
  const std::unique_ptr<SharedLibrary> library =
      SharedLibrary::OpenSystem(SystemCLibraryName(), &reason);
  ASSERT_NE(library, nullptr) << reason;
  EXPECT_NE(library->Symbol("getpid"), nullptr);
  EXPECT_NE(library->Symbol("malloc"), nullptr);
  EXPECT_EQ(library->Symbol("phase_no_such_symbol_7f3a"), nullptr);
}

TEST(SharedLibraryTest, MissingLibraryReportsAReason) {
  std::string reason;
  EXPECT_EQ(SharedLibrary::Open("/nonexistent/libphase_no_such_library.so", &reason), nullptr);
  EXPECT_FALSE(reason.empty());
  EXPECT_EQ(SharedLibrary::OpenSystem("libphase_no_such_library_7f3a.so", nullptr), nullptr);
}

TEST(SharedLibraryTest, RejectsAFileThatIsNotALibrary) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / SharedLibrary::FileName("phase_fake", 1);
  std::ofstream(path) << "not a shared library";
  std::string reason;
  EXPECT_EQ(SharedLibrary::Open(path, &reason), nullptr);
  EXPECT_FALSE(reason.empty());
}

}  // namespace phase::infrastructure::platform::posix
