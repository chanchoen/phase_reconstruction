cmake_minimum_required(VERSION 3.30)
project(PhaseDepthModelTest LANGUAGES C)

# phase_package_depth_model without network access: the download is replaced, the model is a stub.
include("../../../cmake/util/runtime_files.cmake")
add_library(phase_base INTERFACE)
# A parent can have older policies than Phase; with this one, a command that names a target's folder
# depends on the target.
cmake_policy(SET CMP0112 OLD)

set(stub_dir "${CMAKE_CURRENT_BINARY_DIR}/stub")
function(PhaseDownloadBinaryPackage)
    cmake_parse_arguments(args "" "external_name;url;url_hash" "" ${ARGN})
    if(NOT args_url MATCHES "^https://github.com/.+[.]zip$" OR NOT args_url_hash MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "Unexpected pin: ${args_url} ${args_url_hash}")
    endif()
    file(COPY "${stub_dir}/" DESTINATION "${kProjectExternalRoot}/${args_external_name}_src")
endfunction()

file(WRITE "${stub_dir}/manifest.json" "stub manifest")
file(WRITE "${stub_dir}/depth_anything_3_small.onnx" "stub model")
if(CASE STREQUAL "folder")
    file(TO_NATIVE_PATH "${stub_dir}" PHASE_DEPTH_MODEL_DIR)
elseif(CASE STREQUAL "empty")
    set(PHASE_DEPTH_MODEL_DIR "${CMAKE_CURRENT_BINARY_DIR}")
endif()

# Two programs in one folder, as an application and its tests are.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/main.c" "int main(void) { return 0; }\n")
foreach(program first second)
    add_executable(${program} "${CMAKE_CURRENT_BINARY_DIR}/main.c")
    phase_package_depth_model(${program})
endforeach()

# Builds, deletes the model and builds again: it must come back although nothing is relinked.
enable_testing()
set(build "${CMAKE_COMMAND}" --build "${CMAKE_CURRENT_BINARY_DIR}" --config Release)
set(models "$<TARGET_FILE_DIR:first>/models")
set(model "${models}/depth_anything/depth_anything_3_small.onnx")
add_test(NAME build COMMAND ${build})
add_test(NAME packaged COMMAND "${CMAKE_COMMAND}" -E compare_files "${model}" "${stub_dir}/depth_anything_3_small.onnx")
add_test(NAME delete COMMAND "${CMAKE_COMMAND}" -E rm -r "${models}")
add_test(NAME rebuild COMMAND ${build})
add_test(NAME restored COMMAND "${CMAKE_COMMAND}" -E compare_files "${model}" "${stub_dir}/depth_anything_3_small.onnx")
set_tests_properties(packaged PROPERTIES DEPENDS build)
set_tests_properties(delete PROPERTIES DEPENDS packaged)
set_tests_properties(rebuild PROPERTIES DEPENDS delete)
set_tests_properties(restored PROPERTIES DEPENDS rebuild)
