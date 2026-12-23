include(util/external_project_manager)

# glog 0.7.1 (BSD-3-Clause): the argument checks of Spatial-Hash's headers (CHECK). Static,
# without gflags, libunwind or gtest.
PhaseBuildExternalProject(
    external_name          glog
    git_repository         "https://github.com/google/glog.git"
    git_tag                v0.7.1
    cmake_configure_args   "-D BUILD_SHARED_LIBS=OFF"
                           "-D BUILD_TESTING=OFF"
                           "-D WITH_GFLAGS=OFF"
                           "-D WITH_GTEST=OFF"
                           "-D WITH_UNWIND=none"
                           "-D WITH_PKGCONFIG=OFF"
                           "-D CMAKE_DISABLE_FIND_PACKAGE_Unwind=ON"
                           "-D CMAKE_DISABLE_FIND_PACKAGE_GTest=ON"
                           "-D CMAKE_DISABLE_FIND_PACKAGE_gflags=ON"
)

set(kGlogRoot "${kProjectExternalRoot}/glog_install/$<CONFIG>")

if(kPlatform STREQUAL "windows")
    set(kGlogBinary "${kGlogRoot}/lib/glog$<$<CONFIG:Debug>:d>.lib")
    # The static glog symbolizes stack traces through DbgHelp (glog-targets.cmake links it).
    set(kGlogSystemBinaries dbghelp)
else()
    set(kGlogBinary "${kGlogRoot}/lib/libglog$<$<CONFIG:Debug>:d>.a")
endif()

set(project_external_includes
    ${project_external_includes}
    "${kGlogRoot}/include"
)

set(project_external_source_includes
    ${project_external_source_includes}
    "${kGlogRoot}/include"
)

set(project_external_binaries
    ${project_external_binaries}
    "${kGlogBinary}"
    ${kGlogSystemBinaries}
)

set(project_external_definitions
    ${project_external_definitions}
    GLOG_USE_GLOG_EXPORT
    GLOG_STATIC_DEFINE
)

set(project_external_source_definitions
    ${project_external_source_definitions}
    GLOG_USE_GLOG_EXPORT
    GLOG_STATIC_DEFINE
)
