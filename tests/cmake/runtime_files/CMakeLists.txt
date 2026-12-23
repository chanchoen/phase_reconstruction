cmake_minimum_required(VERSION 3.30)
project(PhaseRuntimeFilesTest LANGUAGES C)

# phase_copy_runtime_files with stub libraries.
include("../../../cmake/util/runtime_files.cmake")
add_library(phase_base INTERFACE)
set(names first_library.stub second_library.stub)
set(stub_dir "${CMAKE_CURRENT_BINARY_DIR}/stub")
foreach(name ${names})
    file(WRITE "${stub_dir}/${name}" "stub ${name}")
endforeach()
if(UNIX)
    # As libtbb.so.12 is: the copy must be a file, not a link into the build folder.
    file(CREATE_LINK first_library.stub "${stub_dir}/linked_library.stub" SYMBOLIC)
    list(APPEND names linked_library.stub)
endif()
list(TRANSFORM names PREPEND "${stub_dir}/" OUTPUT_VARIABLE files)
set_property(TARGET phase_base PROPERTY PHASE_RUNTIME_FILES "${files}")

# Two programs in one folder, as an application and its tests are.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/main.c" "int main(void) { return 0; }\n")
foreach(program first second)
    add_executable(${program} "${CMAKE_CURRENT_BINARY_DIR}/main.c")
    phase_copy_runtime_files(${program})
endforeach()

enable_testing()
foreach(name ${names})
    add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}" -E compare_files
        "$<TARGET_FILE_DIR:first>/${name}" "${stub_dir}/${name}")
endforeach()
if(UNIX)
    add_test(NAME copies_the_file_of_a_link COMMAND test ! -L "$<TARGET_FILE_DIR:first>/linked_library.stub")
endif()
