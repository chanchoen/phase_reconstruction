# Post-build script of phase_copy_runtime_files() (cmake/util/runtime_files.cmake):
#
#   cmake -DOUTPUT_DIRECTORY=<dir> -DLOCK_FILE=<file> -P copy_runtime_files.cmake -- <file>...
#
# Programs of one folder can finish linking at the same time; the lock keeps their copies apart, and
# the second finds nothing left to change. A link (libtbb.so.12) becomes a file of its name.
file(LOCK "${LOCK_FILE}" GUARD PROCESS TIMEOUT 600)
math(EXPR last "${CMAKE_ARGC} - 1")
set(is_file FALSE)
foreach(index RANGE ${last})
    set(argument "${CMAKE_ARGV${index}}")
    if(is_file)
        get_filename_component(name "${argument}" NAME)
        file(REAL_PATH "${argument}" source)
        file(COPY_FILE "${source}" "${OUTPUT_DIRECTORY}/${name}" ONLY_IF_DIFFERENT)
    elseif(argument STREQUAL "--")
        set(is_file TRUE)
    endif()
endforeach()
