include(util/external_project_manager)

PhaseBuildExternalProject(
    external_name          zlib
    git_repository         "https://github.com/madler/zlib.git"
    git_tag                v1.3.1
    cmake_configure_args   "-DZLIB_BUILD_EXAMPLES=OFF"
)

set(kZlibRoot "${kProjectExternalRoot}/zlib_install/$<CONFIG>")

if(kPlatform STREQUAL "windows")
    set(kZlibBinary "${kZlibRoot}/lib/zlibstatic$<$<CONFIG:Debug>:d>.lib")
else()
    set(kZlibBinary "${kZlibRoot}/lib/libz.a")
endif()

set(project_external_includes
    ${project_external_includes}
    "${kZlibRoot}/include"
)

set(project_external_binaries
    ${project_external_binaries}
    "${kZlibBinary}"
)
