include(util/file_utils)

# Clones <git_repository> at <git_tag> (a tag or branch name, or a full 40-hex commit; shallow) into <src_dir> together with
# its submodules. Externals are pinned by tag and never pulled: a different tag in a recipe makes
# PhaseBuildExternalProject delete the source and clone it again.
function(PhaseCloneGitRepository)
    set(options)
    set(one_value_args git_repository src_dir git_tag)
    set(multi_value_args)
    cmake_parse_arguments(
        parsed_args
        "${options}"
        "${one_value_args}"
        "${multi_value_args}"
        ${ARGN}
    )

    if(NOT parsed_args_git_tag)
        message(FATAL_ERROR "phase_reconstruction : ${parsed_args_git_repository} has no git_tag; externals are pinned by tag")
    endif()

    PhaseHasFilesInDirectory(${parsed_args_src_dir} has_files)
    if (NOT ${has_files} AND parsed_args_git_tag MATCHES "^[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$")
        file(MAKE_DIRECTORY "${parsed_args_src_dir}")
        set(clone_result 0)
        foreach(git_arguments
                "init;--quiet"
                "fetch;--quiet;--depth;1;${parsed_args_git_repository};${parsed_args_git_tag}"
                "-c;advice.detachedHead=false;checkout;--quiet;FETCH_HEAD")
            if(clone_result EQUAL 0)
                execute_process(COMMAND "${phase_git_executable}" ${git_arguments}
                                WORKING_DIRECTORY "${parsed_args_src_dir}"
                                RESULT_VARIABLE clone_result)
            endif()
        endforeach()
        if(NOT clone_result EQUAL 0)
            file(REMOVE_RECURSE "${parsed_args_src_dir}")
            message(FATAL_ERROR "phase_reconstruction : git fetch of ${parsed_args_git_repository} (${parsed_args_git_tag}) failed")
        endif()
    elseif (NOT ${has_files})
        execute_process(COMMAND "${phase_git_executable}"
                                -c advice.detachedHead=false
                                clone
                                --quiet
                                --depth 1
                                --branch "${parsed_args_git_tag}"
                                "${parsed_args_git_repository}"
                                "${parsed_args_src_dir}"
                        RESULT_VARIABLE clone_result
        )
        if(NOT clone_result EQUAL 0)
            file(REMOVE_RECURSE "${parsed_args_src_dir}")
            message(FATAL_ERROR "phase_reconstruction : git clone of ${parsed_args_git_repository} (${parsed_args_git_tag}) failed")
        endif()
    endif()

    PhaseExecuteGitSubmodule(${parsed_args_src_dir})
endfunction()

function(PhaseExecuteGitSubmodule src_dir)
    if(EXISTS "${src_dir}/.gitmodules")
        execute_process(
            COMMAND             "${phase_git_executable}" submodule --quiet update --init --recursive --depth 1
            WORKING_DIRECTORY   ${src_dir}
            RESULT_VARIABLE     submodule_result
        )
        if(NOT submodule_result EQUAL 0)
            message(FATAL_ERROR "phase_reconstruction : git submodule update failed in ${src_dir}")
        endif()
    endif ()
endfunction()
