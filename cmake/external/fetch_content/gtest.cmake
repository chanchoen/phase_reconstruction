include(util/external_project_manager)

PhaseBuildExternalProject(
    external_name          gtest
    git_repository         "https://github.com/google/googletest.git"
    git_tag                v1.15.2
    cmake_configure_args   "-DBUILD_GMOCK=OFF"
                           "-DINSTALL_GTEST=ON"
                           "-Dgtest_force_shared_crt=ON"
)

set(kGtestRoot "${kProjectExternalRoot}/gtest_install/$<CONFIG>")

# googletest names its Debug libraries gtestd / gtest_maind on MSVC only.
set(kGtestDebugPostfix "")
if(kPlatform STREQUAL "windows")
    set(kGtestDebugPostfix d)
endif()

ExternalLibraryPath(
    dir             "${kGtestRoot}/lib"
    name            gtest
    debug_postfix   "${kGtestDebugPostfix}"
    out_path        kGtestBinary
)
ExternalLibraryPath(
    dir             "${kGtestRoot}/lib"
    name            gtest_main
    debug_postfix   "${kGtestDebugPostfix}"
    out_path        kGtestMainBinary
)

# Linked by the test targets only (tests/CMakeLists.txt).
set(kGtestIncludeDir "${kGtestRoot}/include")
set(kGtestBinaries "${kGtestMainBinary}" "${kGtestBinary}")
