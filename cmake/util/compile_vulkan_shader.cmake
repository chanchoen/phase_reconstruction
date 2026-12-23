# Build-time script of AddVulkanShader() (cmake/util/vulkan_shader_compiler.cmake):
#
#   cmake -DPHASE_GLSL_COMPILER=<glslang> -DSHADER=<shader> -DSPIRV_INCLUDE=<out.inc>
#         [-DINCLUDE_DIRECTORY=<shader root>[|<shader root>...]] -P compile_vulkan_shader.cmake
#
# 1. glslang -V --target-env vulkan1.3 compiles SHADER to the binary module <out.inc minus .inc>.spv
#    (#include "x.glsl" resolves next to the shader, then under each INCLUDE_DIRECTORY root:
#    GL_GOOGLE_include_directive).
# 2. Any warning fails, like the glslc -Werror the shaders were written against (glslang's
#    standalone has no warnings-as-errors flag).
# 3. The module's 32-bit words are written to SPIRV_INCLUDE as "0x%08x," lines, the C initializer
#    the *_kernels.h headers embed into std::uint32_t arrays (the same word values glslc
#    -mfmt=num printed). SPIR-V files are written in host byte order; the magic number check below
#    rejects anything but the little-endian layout every supported host uses.
foreach(variable PHASE_GLSL_COMPILER SHADER SPIRV_INCLUDE)
  if(NOT DEFINED ${variable})
    message(FATAL_ERROR "compile_vulkan_shader.cmake: -D${variable}=... is required")
  endif()
endforeach()

string(REGEX REPLACE "\\.inc$" ".spv" spirv "${SPIRV_INCLUDE}")
get_filename_component(output_directory "${SPIRV_INCLUDE}" DIRECTORY)
file(MAKE_DIRECTORY "${output_directory}")
file(REMOVE "${spirv}" "${SPIRV_INCLUDE}")

set(include_arguments)
if(DEFINED INCLUDE_DIRECTORY AND NOT INCLUDE_DIRECTORY STREQUAL "")
  string(REPLACE "|" ";" include_directories "${INCLUDE_DIRECTORY}")
  foreach(include_directory ${include_directories})
    list(APPEND include_arguments "-I${include_directory}")
  endforeach()
endif()
execute_process(
  COMMAND "${PHASE_GLSL_COMPILER}" -V --target-env vulkan1.3 ${include_arguments} -o "${spirv}"
          "${SHADER}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "glslang failed (${result}) on ${SHADER}:\n${output}")
endif()
if(output MATCHES "WARNING:")
  file(REMOVE "${spirv}")
  message(FATAL_ERROR "glslang warned on ${SHADER} (warnings are errors):\n${output}")
endif()

file(READ "${spirv}" hex HEX)
string(LENGTH "${hex}" hex_length)
math(EXPR word_remainder "${hex_length} % 8")
if(hex_length LESS 40 OR NOT word_remainder EQUAL 0)
  message(FATAL_ERROR "${spirv} is not a SPIR-V module (${hex_length} hex digits)")
endif()
string(SUBSTRING "${hex}" 0 8 magic)
if(NOT magic STREQUAL "03022307")
  message(FATAL_ERROR "${spirv} does not start with the little-endian SPIR-V magic (${magic})")
endif()
string(REGEX REPLACE "(..)(..)(..)(..)" "0x\\4\\3\\2\\1,\n" words "${hex}")
file(WRITE "${SPIRV_INCLUDE}" "${words}")
