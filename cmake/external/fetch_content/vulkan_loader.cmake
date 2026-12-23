include(util/external_project_manager)

# The Vulkan loader of the macOS KosmicKrisp build (Apache-2.0), built from the tag of the Vulkan
# headers (vulkan_headers.cmake) and included by kosmickrisp.cmake. macOS has no system loader, so
# the engine opens this libvulkan.1.dylib next to itself
# (vulkan/loader/vulkan_library_accessor_macos_kosmickrisp.cc) and hands it the KosmicKrisp driver
# directly (VK_LUNARG_direct_driver_loading): no ICD manifest is searched. The build copies it beside
# the binaries (PHASE_APPLE_VULKAN_RUNTIME_FILES names the runtime). One Release build serves every
# configuration.
PhaseBuildExternalProject(
    external_name          vulkan_loader
    git_repository         "https://github.com/KhronosGroup/Vulkan-Loader.git"
    git_tag                v1.4.363
    configs                Release
    cmake_configure_args   "-DVulkanHeaders_DIR=${kVulkanHeadersInstallDir}/share/cmake/VulkanHeaders"
                           "-DBUILD_TESTS=OFF"
                           "-DBUILD_WERROR=OFF"
                           "-DLOADER_CODEGEN=OFF"
)
set(kVulkanLoaderDir "${kProjectExternalRoot}/vulkan_loader_install/Release")

message(STATUS "Vulkan loader : v1.4.363 (${kVulkanLoaderDir})")

set(project_external_runtime_files
    ${project_external_runtime_files}
    "${kVulkanLoaderDir}/lib/libvulkan.1.dylib"
)
