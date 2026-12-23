include(util/external_project_manager)

# Host GLSL -> SPIR-V compiler for the Vulkan presenter's shaders (no Vulkan SDK). A tool, so
# Release only on every configuration.
find_package(Python3 COMPONENTS Interpreter REQUIRED)

PhaseBuildExternalProject(
    external_name          glslang
    git_repository         "https://github.com/KhronosGroup/glslang.git"
    git_tag                16.6.0
    configs                Release
    cmake_configure_args   "-DBUILD_SHARED_LIBS=OFF"
                           "-DBUILD_EXTERNAL=OFF"
                           "-DBUILD_WERROR=OFF"
                           "-DENABLE_SPIRV=ON"
                           "-DENABLE_OPT=OFF"
                           "-DENABLE_HLSL=OFF"
                           "-DENABLE_GLSLANG_BINARIES=ON"
                           "-DENABLE_GLSLANG_JS=OFF"
                           "-DENABLE_PCH=OFF"
                           "-DGLSLANG_TESTS=OFF"
                           "-DGLSLANG_ENABLE_INSTALL=ON"
                           "-DCMAKE_INSTALL_BINDIR=bin"
                           "-DPython3_EXECUTABLE=${Python3_EXECUTABLE}"
)

set(kGlslCompiler "${kProjectExternalRoot}/glslang_install/Release/bin/glslang${CMAKE_EXECUTABLE_SUFFIX}")
