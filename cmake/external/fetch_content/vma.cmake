include(util/external_project_manager)

# Header only; one translation unit (infrastructure/rendering/vulkan/memory/vulkan_allocator.cc)
# compiles the implementation and loads every Vulkan function through vkGetInstanceProcAddr.
PhaseBuildExternalProject(
    external_name    vma
    git_repository   "https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git"
    git_tag          v3.5.0
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/vma_src/include"
)
