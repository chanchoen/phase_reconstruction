include(util/download_binary_package)

# MoltenVK (Apache-2.0): the Vulkan runtime of macOS (phase_apple_vulkan_driver), the pinned prebuilt
# release, Vulkan on Metal. No Vulkan SDK and no loader: the engine opens libMoltenVK.dylib itself
# next to the engine library (vulkan/loader/vulkan_library_accessor_macos_moltenvk.cc), so the build
# copies it there (PHASE_APPLE_VULKAN_RUNTIME_FILES names the runtime). The
# release's driver interface (version 5) is older than the loader's VK_LUNARG_direct_driver_loading
# asks for, which is why the loader of the KosmicKrisp build is left out here.
set(kMoltenVkVersion "1.4.2")

PhaseDownloadBinaryPackage(
    external_name   moltenvk
    url             "https://github.com/KhronosGroup/MoltenVK/releases/download/v${kMoltenVkVersion}/MoltenVK-macos.tar"
    url_hash        f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e
)
set(kMoltenVkRoot "${kProjectExternalRoot}/moltenvk_src")
set(kMoltenVkLibrary "${kMoltenVkRoot}/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib")

set(PHASE_APPLE_VULKAN_RUNTIME_FILES "${kMoltenVkLibrary}" CACHE INTERNAL "macOS Vulkan runtime the engine opens" FORCE)
message(STATUS "MoltenVK : ${kMoltenVkVersion} (MoltenVK-macos.tar)")

set(project_external_runtime_files
    ${project_external_runtime_files}
    "${kMoltenVkLibrary}"
)
