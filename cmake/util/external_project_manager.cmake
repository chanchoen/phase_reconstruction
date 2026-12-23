include(util/external_git)
include(util/download_binary_package)

# Builds one pinned external CMake project at configure time, once per configuration:
#
#   PhaseBuildExternalProject(
#       external_name          <name>
#       git_repository         <url>   git_tag <tag>        (or: url <archive url> [url_hash <sha256>])
#       [source_subdir         <dir with the CMakeLists.txt, relative to the source>]
#       [patch_command         <command...>]                 (runs once in the source after fetching)
#       [configs               <Release;Debug>]               (default: ${phase_external_build_configs})
#       [source_only]                                         (header-only: fetch and patch, no build)
#       [no_install]
#       [cmake_configure_args  "-D NAME=value" ...]
#       [tool_args             -G <generator> "-DCMAKE_C_COMPILER=..." ...]  (in place of the
#                                                     forwarded generator and compilers: a
#                                                     sub-build that needs another compiler)
#       [step_environment      "NAME=value" ...]              (the configure, build and install
#                                                     steps run with these; not in the build key)
#       [list_cmake_args       "NAME=a|b|c" ...]              (list values, '|' separated)
#       [is_first_or_updated   <out variable>]
#   )
#
#   source   ${kProjectExternalRoot}/<name>_src
#   build    ${kProjectExternalRoot}/<name>_build/<Config>
#   install  ${kProjectExternalRoot}/<name>_install/<Config>   (recipes link $<CONFIG> paths in it)
#
# A changed pin (repository, tag, URL or patch) deletes the source, build and install trees and
# fetches again; a changed configure argument or toolchain (compiler ID, major version and target
# architecture) re-runs configure, build and install for each configuration. Nothing is pulled or
# updated otherwise. Paths of tools are not part of either key: an update of Visual Studio, the
# build tool or the CMake that runs a patch command rebuilds nothing.
function(PhaseBuildExternalProject)
    set(options source_only no_install)
    set(one_value_args external_name git_repository git_tag url url_hash source_subdir is_first_or_updated)
    set(multi_value_args patch_command configs cmake_configure_args list_cmake_args tool_args
        step_environment)
    cmake_parse_arguments(
        parsed_args
        "${options}"
        "${one_value_args}"
        "${multi_value_args}"
        ${ARGN}
    )

    set(name        ${parsed_args_external_name})
    set(src_dir     "${kProjectExternalRoot}/${name}_src")
    set(build_root  "${kProjectExternalRoot}/${name}_build")
    set(install_root "${kProjectExternalRoot}/${name}_install")

    if(parsed_args_url)
        set(source_key "url=${parsed_args_url}")
    else()
        set(source_key "git=${parsed_args_git_repository}@${parsed_args_git_tag}")
    endif()
    string(APPEND source_key "\npatch=${parsed_args_patch_command}")
    NormalizeExternalSourceKey(source_key)

    set(source_stamp "${kProjectExternalRoot}/${name}_source.stamp")
    set(source_ready FALSE)
    if(EXISTS "${source_stamp}" AND EXISTS "${src_dir}")
        file(READ "${source_stamp}" stamped_source_key)
        NormalizeExternalSourceKey(stamped_source_key)
        if(stamped_source_key STREQUAL source_key)
            set(source_ready TRUE)
        endif()
    endif()

    if(NOT source_ready)
        file(REMOVE_RECURSE "${src_dir}" "${build_root}" "${install_root}")
        file(REMOVE "${source_stamp}")
        if(parsed_args_url)
            PhaseDownloadBinaryPackage(
                external_name   ${name}
                url             "${parsed_args_url}"
                url_hash        "${parsed_args_url_hash}"
                src_dir         "${src_dir}"
            )
        else()
            PhaseCloneGitRepository(
                git_repository   ${parsed_args_git_repository}
                src_dir          ${src_dir}
                git_tag          ${parsed_args_git_tag}
            )
        endif()
        if(parsed_args_patch_command)
            message(STATUS "phase_reconstruction : patching ${name}")
            execute_process(
                COMMAND             ${parsed_args_patch_command}
                WORKING_DIRECTORY   "${src_dir}"
                RESULT_VARIABLE     patch_result
            )
            if(NOT patch_result EQUAL 0)
                file(REMOVE_RECURSE "${src_dir}")
                message(FATAL_ERROR "phase_reconstruction : patching ${name} failed (${patch_result})")
            endif()
        endif()
        file(WRITE "${source_stamp}" "${source_key}")
    endif()

    if(parsed_args_source_only)
        return()
    endif()

    set(cmake_src_dir "${src_dir}")
    if(parsed_args_source_subdir)
        set(cmake_src_dir "${src_dir}/${parsed_args_source_subdir}")
    endif()

    set(configs ${phase_external_build_configs})
    if(parsed_args_configs)
        set(configs ${parsed_args_configs})
    endif()

    set(install_arg "")
    if(parsed_args_no_install)
        set(install_arg no_install)
    endif()

    set(is_first_or_updated FALSE)
    foreach(config ${configs})
        ExecuteBuildProcess(
            external_name          ${name}
            src_dir                "${cmake_src_dir}"
            build_dir              "${build_root}/${config}"
            install_dir            "${install_root}/${config}"
            build_config           ${config}
            source_key             "${source_key}"
            cmake_configure_args   ${parsed_args_cmake_configure_args}
            list_cmake_args        ${parsed_args_list_cmake_args}
            tool_args              ${parsed_args_tool_args}
            step_environment       ${parsed_args_step_environment}
            out_built              built
            ${install_arg}
        )
        if(built)
            set(is_first_or_updated TRUE)
        endif()
    endforeach()

    if(parsed_args_is_first_or_updated)
        set(${parsed_args_is_first_or_updated} ${is_first_or_updated} PARENT_SCOPE)
    endif()
endfunction()

# Ninja (uv pins it, pyproject.toml), for a sub-build whose compiler the Visual Studio generator
# cannot drive (tool_args): the absolute path in <out_var>.
function(FindExternalNinja out_var)
    find_program(phase_ninja_executable NAMES ninja REQUIRED)
    set(${out_var} "${phase_ninja_executable}" PARENT_SCOPE)
endfunction()

# The CMake that runs a patch command (the first word of patch=) is not part of a pin: the one uv
# provides, the one on PATH and the one Visual Studio regenerates with must not fetch again.
function(NormalizeExternalSourceKey key_var)
    string(REGEX REPLACE "(^|\n)patch=[^;\n]*cmake(\\.exe)?;" "\\1patch=cmake;" key "${${key_var}}")
    set(${key_var} "${key}" PARENT_SCOPE)
endfunction()

# What every external is configured with, in two lists:
#   out_tool_args     the generator, build tool, compilers and SDK - by path, so not in the build key
#   out_setting_args  the settings that change the binaries - in the build key
# Ninja Multi-Config builds the externals with single-config Ninja (one build tree per
# configuration).
function(CalculateForwardedConfigureArgs out_tool_args out_setting_args)
    if(CMAKE_GENERATOR MATCHES "^Ninja")
        set(tool_args -G Ninja)
    else()
        set(tool_args -G "${CMAKE_GENERATOR}")
        if(CMAKE_GENERATOR_PLATFORM)
            list(APPEND tool_args -A "${CMAKE_GENERATOR_PLATFORM}")
        endif()
        if(CMAKE_GENERATOR_TOOLSET)
            list(APPEND tool_args -T "${CMAKE_GENERATOR_TOOLSET}")
        endif()
    endif()
    if(CMAKE_MAKE_PROGRAM)
        list(APPEND tool_args "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}")
    endif()
    list(APPEND tool_args
        "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
        "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
    )
    if(CMAKE_OSX_SYSROOT)
        list(APPEND tool_args "-DCMAKE_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}")
    endif()

    # File names compiled into the libraries (__FILE__ of asserts and logs) become relative to the
    # repository, so the shipped binaries keep no path of the build machine (the engine's own
    # sources get the same flag in CMakeLists.txt). A sub-build with another compiler
    # (tool_args) passes its own CMAKE_<LANG>_FLAGS_INIT after these.
    set(repository_root "${CMAKE_SOURCE_DIR}")
    if(MSVC)
        set(trim_flag "/d1trimfile:${repository_root}/")
    else()
        set(trim_flag "-ffile-prefix-map=${repository_root}/=")
    endif()
    set(setting_args
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"
        "-DCMAKE_INSTALL_LIBDIR=lib"
        "-DCMAKE_C_FLAGS_INIT=${trim_flag}"
        "-DCMAKE_CXX_FLAGS_INIT=${trim_flag}"
    )
    foreach(variable CMAKE_OSX_DEPLOYMENT_TARGET CMAKE_OSX_ARCHITECTURES)
        if(${variable})
            list(APPEND setting_args "-D${variable}=${${variable}}")
        endif()
    endforeach()

    set(${out_tool_args} ${tool_args} PARENT_SCOPE)
    set(${out_setting_args} ${setting_args} PARENT_SCOPE)
endfunction()

# The compilers as the build key sees them: ID, major version and target architecture, not their
# paths. A minor compiler update (MSVC 19.40 -> 19.44) keeps the binaries compatible.
function(CalculateExternalToolchainKey out_key)
    set(key "")
    foreach(language C CXX)
        string(REGEX MATCH "^[0-9]+" major_version "${CMAKE_${language}_COMPILER_VERSION}")
        string(APPEND key "${language}=${CMAKE_${language}_COMPILER_ID}-${major_version}-${CMAKE_${language}_COMPILER_ARCHITECTURE_ID};")
    endforeach()
    set(${out_key} "${key}" PARENT_SCOPE)
endfunction()

function(RunExternalStep)
    set(one_value_args external_name build_dir step)
    set(multi_value_args command environment)
    cmake_parse_arguments(parsed_args "" "${one_value_args}" "${multi_value_args}" ${ARGN})

    string(REPLACE " " "_" log_name "${parsed_args_step}")
    set(log_file "${parsed_args_build_dir}/phase_${log_name}.log")
    set(command ${parsed_args_command})
    if(parsed_args_environment)
        set(command ${CMAKE_COMMAND} -E env ${parsed_args_environment} -- ${command})
    endif()
    execute_process(
        COMMAND           ${command}
        OUTPUT_FILE       "${log_file}"
        ERROR_FILE        "${log_file}"
        RESULT_VARIABLE   result
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "phase_reconstruction : ${parsed_args_external_name} ${parsed_args_step} failed (${result}); see ${log_file}")
    endif()
endfunction()

# CMake refuses to configure a build tree made at another path (a moved checkout or build
# directory) or with another generator; such a tree is deleted, and that external builds afresh.
function(RemoveForeignBuildTree build_dir tool_args)
    set(cache_file "${build_dir}/CMakeCache.txt")
    if(NOT EXISTS "${cache_file}")
        return()
    endif()
    file(STRINGS "${cache_file}" cache_dir_line REGEX "^CMAKE_CACHEFILE_DIR:INTERNAL=")
    file(STRINGS "${cache_file}" generator_line REGEX "^CMAKE_GENERATOR:INTERNAL=")
    string(REPLACE "CMAKE_CACHEFILE_DIR:INTERNAL=" "" cache_dir "${cache_dir_line}")
    string(REPLACE "CMAKE_GENERATOR:INTERNAL=" "" generator "${generator_line}")
    list(GET tool_args 1 expected_generator)
    file(TO_CMAKE_PATH "${build_dir}" expected_cache_dir)
    set(made_at "${cache_dir}")
    if(WIN32)
        string(TOLOWER "${cache_dir}" cache_dir)
        string(TOLOWER "${expected_cache_dir}" expected_cache_dir)
    endif()
    if(NOT cache_dir STREQUAL expected_cache_dir OR NOT generator STREQUAL expected_generator)
        message(STATUS "phase_reconstruction : ${build_dir} was made at ${made_at} with ${generator}; building it afresh")
        file(REMOVE_RECURSE "${build_dir}")
    endif()
endfunction()

function(ExecuteBuildProcess)
    set(options no_install)
    set(one_value_args external_name src_dir build_dir install_dir build_config source_key out_built)
    set(multi_value_args cmake_configure_args list_cmake_args tool_args step_environment)
    cmake_parse_arguments(
        parsed_args
        "${options}"
        "${one_value_args}"
        "${multi_value_args}"
        ${ARGN}
    )

    set(${parsed_args_out_built} FALSE PARENT_SCOPE)
    if(NOT EXISTS "${parsed_args_src_dir}/CMakeLists.txt")
        message(FATAL_ERROR "phase_reconstruction : ${parsed_args_src_dir} has no CMakeLists.txt")
    endif()

    CalculateForwardedConfigureArgs(forwarded_tool_args forwarded_setting_args)
    CalculateExternalToolchainKey(toolchain_key)
    if(parsed_args_tool_args)
        set(forwarded_tool_args ${parsed_args_tool_args})
    endif()

    # List values (CMAKE_IGNORE_PREFIX_PATH and the recipe's list_cmake_args) go through an
    # initial cache script, so their semicolons survive the command line.
    set(initial_cache "")
    if(CMAKE_IGNORE_PREFIX_PATH)
        string(APPEND initial_cache "set(CMAKE_IGNORE_PREFIX_PATH \"${CMAKE_IGNORE_PREFIX_PATH}\" CACHE STRING \"\" FORCE)\n")
    endif()
    foreach(list_arg ${parsed_args_list_cmake_args})
        string(FIND "${list_arg}" "=" separator)
        string(SUBSTRING "${list_arg}" 0 ${separator} list_name)
        math(EXPR value_begin "${separator} + 1")
        string(SUBSTRING "${list_arg}" ${value_begin} -1 list_value)
        string(REPLACE "|" ";" list_value "${list_value}")
        string(APPEND initial_cache "set(${list_name} \"${list_value}\" CACHE STRING \"\" FORCE)\n")
    endforeach()

    set(build_key "${parsed_args_source_key}\ntoolchain=${toolchain_key}\n${forwarded_setting_args}\n${parsed_args_cmake_configure_args}\n${initial_cache}\ninstall=${parsed_args_install_dir}")
    set(build_stamp "${parsed_args_build_dir}/phase_built.stamp")
    if(EXISTS "${build_stamp}")
        file(READ "${build_stamp}" stamped_build_key)
        if(stamped_build_key STREQUAL build_key)
            return()
        endif()
    endif()

    message(STATUS "phase_reconstruction : building ${parsed_args_external_name} (${parsed_args_build_config}); first builds of large externals take minutes")
    file(REMOVE "${build_stamp}")
    # A changed key configures from a fresh cache: initial values (CMAKE_<LANG>_FLAGS_INIT) apply only
    # to a new cache.
    file(REMOVE "${parsed_args_build_dir}/CMakeCache.txt")
    RemoveForeignBuildTree("${parsed_args_build_dir}" "${forwarded_tool_args}")
    file(MAKE_DIRECTORY "${parsed_args_build_dir}")
    set(initial_cache_file "${parsed_args_build_dir}/phase_initial_cache.cmake")
    file(WRITE "${initial_cache_file}" "${initial_cache}")

    RunExternalStep(
        external_name   ${parsed_args_external_name}
        build_dir       "${parsed_args_build_dir}"
        step            "configure"
        environment     ${parsed_args_step_environment}
        command         ${CMAKE_COMMAND}
                        -C "${initial_cache_file}"
                        -S "${parsed_args_src_dir}"
                        -B "${parsed_args_build_dir}"
                        ${forwarded_tool_args}
                        ${forwarded_setting_args}
                        "-DCMAKE_BUILD_TYPE=${parsed_args_build_config}"
                        "-DCMAKE_INSTALL_PREFIX=${parsed_args_install_dir}"
                        ${parsed_args_cmake_configure_args}
    )

    RunExternalStep(
        external_name   ${parsed_args_external_name}
        build_dir       "${parsed_args_build_dir}"
        step            "build"
        environment     ${parsed_args_step_environment}
        command         ${CMAKE_COMMAND}
                        --build "${parsed_args_build_dir}"
                        --config "${parsed_args_build_config}"
                        --parallel
    )

    if(NOT parsed_args_no_install)
        RunExternalStep(
            external_name   ${parsed_args_external_name}
            build_dir       "${parsed_args_build_dir}"
            step            "install"
            environment     ${parsed_args_step_environment}
            command         ${CMAKE_COMMAND}
                            --install "${parsed_args_build_dir}"
                            --config  "${parsed_args_build_config}"
        )
    endif()

    file(WRITE "${build_stamp}" "${build_key}")
    set(${parsed_args_out_built} TRUE PARENT_SCOPE)
endfunction()
