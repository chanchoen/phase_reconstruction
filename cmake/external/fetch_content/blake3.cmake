include(util/external_project_manager)

# BLAKE3 (CC0-1.0 / Apache-2.0): the content hash of input files, model weights, cache keys and
# stamps (replaces the scalar SHA-256). The official C implementation with its SIMD kernels, built
# static from c/.
PhaseBuildExternalProject(
    external_name          blake3
    git_repository         "https://github.com/BLAKE3-team/BLAKE3.git"
    git_tag                1.8.2
    source_subdir          c
    cmake_configure_args   "-D BUILD_SHARED_LIBS=OFF"
                           "-D BLAKE3_USE_TBB=OFF"
                           "-D BLAKE3_EXAMPLES=OFF"
)

set(kBlake3Root "${kProjectExternalRoot}/blake3_install/$<CONFIG>")

if(kPlatform STREQUAL "windows")
    set(kBlake3Binary "${kBlake3Root}/lib/blake3.lib")
else()
    set(kBlake3Binary "${kBlake3Root}/lib/libblake3.a")
endif()

set(project_external_includes
    ${project_external_includes}
    "${kBlake3Root}/include"
)

set(project_external_binaries
    ${project_external_binaries}
    "${kBlake3Binary}"
)
