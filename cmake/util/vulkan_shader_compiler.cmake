# Compiles <shader> (GLSL) to SPIR-V with the pinned glslang (external/fetch_content/glslang) at
# build time and writes its words as a comma-separated list, <spirv_include>, for the
# *_kernels.h headers to embed.
function(AddVulkanShader)
    set(one_value_args shader spirv_include include_directory)
    set(multi_value_args depends)
    cmake_parse_arguments(parsed_args "" "${one_value_args}" "${multi_value_args}" ${ARGN})

    set(kScript "${PROJECT_SOURCE_DIR}/cmake/util/compile_vulkan_shader.cmake")
    get_filename_component(shader_name "${parsed_args_shader}" NAME)
    add_custom_command(
        OUTPUT    "${parsed_args_spirv_include}"
        COMMAND   ${CMAKE_COMMAND} "-DPHASE_GLSL_COMPILER=${kGlslCompiler}" "-DSHADER=${parsed_args_shader}"
                  "-DSPIRV_INCLUDE=${parsed_args_spirv_include}"
                  "-DINCLUDE_DIRECTORY=${parsed_args_include_directory}" -P "${kScript}"
        DEPENDS   "${parsed_args_shader}" ${parsed_args_depends} "${kGlslCompiler}" "${kScript}"
        COMMENT   "glslang: ${shader_name} -> SPIR-V"
        VERBATIM
    )
endfunction()
