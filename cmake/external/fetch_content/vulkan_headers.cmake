include(util/external_project_manager)

# Headers only; the presenter loads the Vulkan loader at run time (VK_NO_PROTOTYPES). The install
# (headers and the VulkanHeaders CMake package, nothing compiled) is what the macOS loader recipe
# (vulkan_loader.cmake) builds against, so loader and engine share one header version.
PhaseBuildExternalProject(
    external_name          vulkan_headers
    git_repository         "https://github.com/KhronosGroup/Vulkan-Headers.git"
    git_tag                v1.4.363
    configs                Release
    cmake_configure_args   "-DVULKAN_HEADERS_ENABLE_TESTS=OFF"
                           "-DVULKAN_HEADERS_ENABLE_MODULE=OFF"
)
set(kVulkanHeadersInstallDir "${kProjectExternalRoot}/vulkan_headers_install/Release")

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/vulkan_headers_src/include"
)

set(project_external_definitions
    ${project_external_definitions}
    VK_NO_PROTOTYPES
)
