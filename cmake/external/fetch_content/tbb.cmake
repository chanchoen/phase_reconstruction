include(util/external_project_manager)

# OpenUSD's dependency (the version OpenUSD's build_usd.py pins); tbb only, no tbbmalloc.
PhaseBuildExternalProject(
    external_name          tbb
    git_repository         "https://github.com/uxlfoundation/oneTBB.git"
    git_tag                v2021.12.0
    cmake_configure_args   "-DTBB_TEST=OFF"
                           "-DTBB_EXAMPLES=OFF"
                           "-DTBB_STRICT=OFF"
                           "-DTBBMALLOC_BUILD=OFF"
                           "-DTBBMALLOC_PROXY_BUILD=OFF"
                           "-DBUILD_SHARED_LIBS=ON"
)

set(kTbbRoot "${kProjectExternalRoot}/tbb_install")
set(kTbbConfigRoot "${kTbbRoot}/$<CONFIG>")

if(kPlatform STREQUAL "windows")
    set(kTbbLibs "${kTbbConfigRoot}/lib/tbb12$<$<CONFIG:Debug>:_debug>.lib")
    set(kTbbDlls "${kTbbConfigRoot}/bin/tbb12$<$<CONFIG:Debug>:_debug>.dll")
else()
    set(kTbbLibs "${kTbbConfigRoot}/lib/libtbb$<$<CONFIG:Debug>:_debug>${CMAKE_SHARED_LIBRARY_SUFFIX}")
    set(kTbbDlls)
    if(kPlatform STREQUAL "linux")
        set(kTbbDlls "${kTbbLibs}.12")
    endif()
endif()

set(project_external_includes
    ${project_external_includes}
    "${kTbbConfigRoot}/include"
)

set(project_external_binaries
    ${project_external_binaries}
    ${kTbbLibs}
)

set(project_external_runtime_files
    ${project_external_runtime_files}
    ${kTbbDlls}
)
