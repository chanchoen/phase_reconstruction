include(util/external_project_manager)
include(util/download_binary_package)
include(external/fetch_content/vulkan_loader)

# KosmicKrisp (Mesa 26.3.1, MIT): the other Vulkan driver of macOS (phase_apple_vulkan_driver set
# to kosmickrisp), Vulkan on Metal 4 (macOS 26 or later, Apple Silicon). Built from the Mesa release
# source with only this driver (kosmickrisp/CMakeLists.txt
# runs Mesa's Meson build): no OpenGL, no other driver, no X11 or Wayland, no zstd, no XML
# configuration, static SPIRV-Tools, so libvulkan_kosmickrisp.dylib links only system libraries and
# frameworks. The engine opens it next to itself and hands its vk_icdGetInstanceProcAddr to the
# bundled loader (vulkan_loader.cmake) as the only driver; the build copies it beside the binaries
# (PHASE_APPLE_VULKAN_RUNTIME_FILES names the runtime). One Release build serves every configuration.
#
# Build tools (nothing of them is bundled):
#   LLVM 21.1.8 release archive for macOS arm64 (llvm-config, static LLVM and clang libraries):
#     Mesa's mesa_clc and kk_clc compile the driver's OpenCL C kernels at build time. Its LLVMSupport
#     links zstd, which the archive names by its build machine's path (/opt/homebrew/lib/libzstd.a):
#     zstd 1.5.7 is built here (static) and given to the translator's find_package(zstd) and, through
#     a llvm-config wrapper the overlay writes, to Meson;
#   SPIRV-LLVM-Translator v21.1.14 (static LLVMSPIRVLib against that LLVM) for mesa_clc;
#   SPIRV-Headers at the commit the translator pins, SPIRV-Tools vulkan-sdk-1.4.363.0 (static);
#   Meson, Mako, PyYAML, packaging and pkgconf from pyproject.toml (the uv environment's Python).
find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(PHASE_KOSMICKRISP_MESA_VERSION 26.3.1)
set(kKosmicKrispRecipeDir "${CMAKE_CURRENT_LIST_DIR}/kosmickrisp")

PhaseDownloadBinaryPackage(
    external_name   kosmickrisp_llvm
    url             "https://github.com/llvm/llvm-project/releases/download/llvmorg-21.1.8/LLVM-21.1.8-macOS-ARM64.tar.xz"
    url_hash        b95bdd32a33a81ee4d40363aaeb26728a26783fcef26a4d80f65457433ea4669
)
set(kKosmicKrispLlvmDir "${kProjectExternalRoot}/kosmickrisp_llvm_src")

PhaseBuildExternalProject(
    external_name          kosmickrisp_zstd
    git_repository         "https://github.com/facebook/zstd.git"
    git_tag                v1.5.7
    source_subdir          build/cmake
    configs                Release
    cmake_configure_args   "-DZSTD_BUILD_STATIC=ON"
                           "-DZSTD_BUILD_SHARED=OFF"
                           "-DZSTD_BUILD_PROGRAMS=OFF"
                           "-DZSTD_BUILD_TESTS=OFF"
                           "-DZSTD_LEGACY_SUPPORT=OFF"
)
set(kKosmicKrispZstdDir "${kProjectExternalRoot}/kosmickrisp_zstd_install/Release")

PhaseBuildExternalProject(
    external_name    kosmickrisp_spirv_headers
    git_repository   "https://github.com/KhronosGroup/SPIRV-Headers.git"
    git_tag          5c6004e758e0c80185ef2cee93ae5c10fa342a5b
    source_only
)
set(kKosmicKrispSpirvHeadersDir "${kProjectExternalRoot}/kosmickrisp_spirv_headers_src")

PhaseBuildExternalProject(
    external_name          kosmickrisp_spirv_tools
    git_repository         "https://github.com/KhronosGroup/SPIRV-Tools.git"
    git_tag                vulkan-sdk-1.4.363.0
    configs                Release
    cmake_configure_args   "-DSPIRV-Headers_SOURCE_DIR=${kKosmicKrispSpirvHeadersDir}"
                           "-DBUILD_SHARED_LIBS=OFF"
                           "-DSPIRV_TOOLS_BUILD_STATIC=ON"
                           "-DSPIRV_SKIP_EXECUTABLES=ON"
                           "-DSPIRV_SKIP_TESTS=ON"
                           "-DSPIRV_WERROR=OFF"
                           "-DPython3_EXECUTABLE=${Python3_EXECUTABLE}"
)
set(kKosmicKrispSpirvToolsDir "${kProjectExternalRoot}/kosmickrisp_spirv_tools_install/Release")

PhaseBuildExternalProject(
    external_name          kosmickrisp_spirv_llvm_translator
    git_repository         "https://github.com/KhronosGroup/SPIRV-LLVM-Translator.git"
    git_tag                v21.1.14
    configs                Release
    cmake_configure_args   "-DLLVM_DIR=${kKosmicKrispLlvmDir}/lib/cmake/llvm"
                           "-DLLVM_EXTERNAL_SPIRV_HEADERS_SOURCE_DIR=${kKosmicKrispSpirvHeadersDir}"
                           "-Dzstd_LIBRARY=${kKosmicKrispZstdDir}/lib/libzstd.a"
                           "-Dzstd_INCLUDE_DIR=${kKosmicKrispZstdDir}/include"
                           "-DLLVM_SPIRV_INCLUDE_TESTS=OFF"
                           "-DBUILD_SHARED_LIBS=OFF"
)
set(kKosmicKrispTranslatorDir "${kProjectExternalRoot}/kosmickrisp_spirv_llvm_translator_install/Release")

set(kKosmicKrispMesonOptions
    -Dbuildtype=release -Db_ndebug=true -Dprefer_static=true -Dcpp_rtti=false
    -Dplatforms=macos -Dvulkan-drivers=kosmickrisp -Dgallium-drivers= -Dvulkan-layers= -Dtools=
    -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled
    -Dllvm=enabled -Dshared-llvm=disabled -Dspirv-tools=enabled
    -Dzstd=disabled -Dexpat=disabled -Dxmlconfig=disabled -Dvalgrind=disabled -Dlibunwind=disabled
    -Dlmsensors=disabled -Dbuild-tests=false -Dvideo-codecs=
)
list(JOIN kKosmicKrispMesonOptions "|" kKosmicKrispMesonOptionList)

file(SHA256 "${kKosmicKrispRecipeDir}/patch.cmake" kKosmicKrispPatchHash)
file(SHA256 "${kKosmicKrispRecipeDir}/CMakeLists.txt" kKosmicKrispOverlayHash)
string(APPEND kKosmicKrispPatchHash "-${kKosmicKrispOverlayHash}")
get_filename_component(kKosmicKrispTrimPrefix "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)

PhaseBuildExternalProject(
    external_name          kosmickrisp
    url                    "https://archive.mesa3d.org/mesa-${PHASE_KOSMICKRISP_MESA_VERSION}.tar.xz"
    url_hash               4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961
    patch_command          "${CMAKE_COMMAND}" "-DkKosmicKrispRecipeDir=${kKosmicKrispRecipeDir}"
                           "-DkKosmicKrispPatchHash=${kKosmicKrispPatchHash}" -P "${kKosmicKrispRecipeDir}/patch.cmake"
    configs                Release
    cmake_configure_args   "-DPHASE_MESA_PYTHON=${Python3_EXECUTABLE}"
                           "-DPHASE_MESA_LLVM_CONFIG=${kKosmicKrispLlvmDir}/bin/llvm-config"
                           "-DPHASE_MESA_ZSTD_LIBRARY=${kKosmicKrispZstdDir}/lib/libzstd.a"
                           "-DPHASE_MESA_PKG_CONFIG_PATH=${kKosmicKrispSpirvToolsDir}/lib/pkgconfig:${kKosmicKrispTranslatorDir}/lib/pkgconfig"
                           "-DPHASE_MESA_TRIM_PREFIX=${kKosmicKrispTrimPrefix}"
    list_cmake_args        "PHASE_MESA_OPTIONS=${kKosmicKrispMesonOptionList}"
)
set(kKosmicKrispDir "${kProjectExternalRoot}/kosmickrisp_install/Release")

set(PHASE_APPLE_VULKAN_RUNTIME_FILES "${kVulkanLoaderDir}/lib/libvulkan.1.dylib;${kKosmicKrispDir}/lib/libvulkan_kosmickrisp.dylib" CACHE INTERNAL "macOS Vulkan runtime the engine opens" FORCE)
message(STATUS "KosmicKrisp : Mesa ${PHASE_KOSMICKRISP_MESA_VERSION} (${kKosmicKrispDir})")

set(project_external_runtime_files
    ${project_external_runtime_files}
    "${kKosmicKrispDir}/lib/libvulkan_kosmickrisp.dylib"
)
