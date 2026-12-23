# Downloads <url> (a .zip, .tgz, .tar.gz, ... or a NuGet package) once and extracts it into
# <src_dir> (default ${kProjectExternalRoot}/<external_name>_src). A single top-level directory in
# the archive becomes <src_dir> itself. The URL is the pin: the sentinel file holds it, and a
# different URL in a recipe downloads again. url_hash (SHA-256) is checked when given.
function(PhaseDownloadBinaryPackage)
    set(one_value_args external_name url url_hash src_dir)
    cmake_parse_arguments(parsed_args "" "${one_value_args}" "" ${ARGN})

    set(src_dir "${kProjectExternalRoot}/${parsed_args_external_name}_src")
    if(parsed_args_src_dir)
        set(src_dir "${parsed_args_src_dir}")
    endif()
    set(sentinel "${src_dir}/.downloaded")

    if(EXISTS "${sentinel}")
        file(READ "${sentinel}" downloaded_url)
        if(downloaded_url STREQUAL parsed_args_url)
            return()
        endif()
        file(REMOVE_RECURSE "${src_dir}")
    endif()

    get_filename_component(archive_name "${parsed_args_url}" NAME)
    string(REGEX REPLACE "[?].*$" "" archive_name "${archive_name}")
    if(NOT archive_name MATCHES "[.](zip|tgz|gz|bz2|xz|zst|7z|tar)$")
        set(archive_name "${archive_name}.zip")
    endif()
    set(zip_path "${kProjectExternalRoot}/${parsed_args_external_name}_${archive_name}")
    set(tmp_dir  "${kProjectExternalRoot}/${parsed_args_external_name}_tmp")

    set(hash_args)
    if(parsed_args_url_hash)
        set(hash_args EXPECTED_HASH SHA256=${parsed_args_url_hash})
    endif()

    message(STATUS "phase_reconstruction : downloading ${parsed_args_url}")
    file(DOWNLOAD "${parsed_args_url}" "${zip_path}"
        TLS_VERIFY ON
        ${hash_args}
        STATUS download_status
    )

    list(GET download_status 0 download_code)
    if(NOT download_code EQUAL 0)
        list(GET download_status 1 download_message)
        file(REMOVE "${zip_path}")
        message(FATAL_ERROR "phase_reconstruction : download of ${parsed_args_url} failed: ${download_message}")
    endif()

    file(REMOVE_RECURSE "${tmp_dir}")
    file(MAKE_DIRECTORY "${tmp_dir}")
    execute_process(
        COMMAND           ${CMAKE_COMMAND} -E tar xf "${zip_path}"
        WORKING_DIRECTORY "${tmp_dir}"
        RESULT_VARIABLE   extract_result
    )
    # cmake -E tar stops at a member name the process code page cannot hold (Boost's UTF-8 test file
    # names under a Korean Windows); Windows' own tar skips such members and extracts the rest.
    if(NOT extract_result EQUAL 0 AND WIN32 AND EXISTS "$ENV{SystemRoot}/System32/tar.exe")
        file(REMOVE_RECURSE "${tmp_dir}")
        file(MAKE_DIRECTORY "${tmp_dir}")
        execute_process(
            COMMAND           "$ENV{SystemRoot}/System32/tar.exe" -xf "${zip_path}"
            WORKING_DIRECTORY "${tmp_dir}"
            ERROR_VARIABLE    skipped_members
        )
        file(GLOB extracted LIST_DIRECTORIES true "${tmp_dir}/*")
        if(extracted)
            set(extract_result 0)
            message(STATUS "phase_reconstruction : ${parsed_args_external_name}: members with names this code page cannot hold were skipped:\n${skipped_members}")
        endif()
    endif()
    file(REMOVE "${zip_path}")
    if(NOT extract_result EQUAL 0)
        file(REMOVE_RECURSE "${tmp_dir}")
        message(FATAL_ERROR "phase_reconstruction : extracting ${parsed_args_url} failed")
    endif()

    file(GLOB top_entries LIST_DIRECTORIES true "${tmp_dir}/*")
    list(LENGTH top_entries entry_count)

    file(REMOVE_RECURSE "${src_dir}")
    if(entry_count EQUAL 1)
        list(GET top_entries 0 single_entry)
        if(IS_DIRECTORY "${single_entry}")
            file(RENAME "${single_entry}" "${src_dir}")
            file(REMOVE_RECURSE "${tmp_dir}")
        else()
            file(RENAME "${tmp_dir}" "${src_dir}")
        endif()
    else()
        file(RENAME "${tmp_dir}" "${src_dir}")
    endif()

    file(WRITE "${sentinel}" "${parsed_args_url}")
endfunction()
