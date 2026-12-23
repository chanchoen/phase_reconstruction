include("${CMAKE_CURRENT_LIST_DIR}/download_binary_package.cmake")

# Call from the directory that creates the final executable or shared library.
# Runtime files from reused targets remain the parent's responsibility.
function(phase_copy_runtime_files target)
    get_target_property(files phase_base PHASE_RUNTIME_FILES)
    if(files)
        if(UNIX AND NOT APPLE)
            # Windows looks for libraries beside the program; the ELF loader does when told to.
            set_property(TARGET "${target}" APPEND PROPERTY BUILD_RPATH "$ORIGIN")
        endif()
        add_custom_command(TARGET "${target}" POST_BUILD
            COMMAND "${CMAKE_COMMAND}" "-DOUTPUT_DIRECTORY=$<TARGET_FILE_DIR:${target}>"
                "-DLOCK_FILE=${CMAKE_BINARY_DIR}/CMakeFiles/phase_runtime_files.lock"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/copy_runtime_files.cmake" -- ${files}
            VERBATIM)
    endif()
endfunction()

# Puts the depth model beside the target, in models/depth_anything/, where phase::point_cloud and the
# CLI look for it. The model comes from the first of these that applies:
#   1. PHASE_DEPTH_MODEL_DIR, a folder that already holds it (builds without network access);
#   2. this platform's package pinned in cmake/external/depth_model.json, downloaded once when the
#      project is configured;
#   3. the export of scripts/package_depth_model.py (needs uv), when no package is pinned.
function(phase_package_depth_model target)
    set(manifest "manifest.json")
    get_filename_component(source_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../.." ABSOLUTE)
    set(pin_file "${source_dir}/cmake/external/depth_model.json")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${pin_file}")
    # The precision each execution provider runs best (python/generators/depth_anything_generator.py).
    set(precision "int8-weights")
    if(APPLE)
        set(precision "int8-qdq")
    endif()
    file(READ "${pin_file}" pins)
    string(JSON url ERROR_VARIABLE no_package GET "${pins}" packages ${precision} url)

    set(export_target "")
    if(PHASE_DEPTH_MODEL_DIR)
        file(TO_CMAKE_PATH "${PHASE_DEPTH_MODEL_DIR}" model_dir)
        if(NOT EXISTS "${model_dir}/${manifest}")
            message(FATAL_ERROR "phase_reconstruction: PHASE_DEPTH_MODEL_DIR has no ${manifest}: ${model_dir}")
        endif()
    elseif(NOT no_package)
        string(JSON sha256 GET "${pins}" packages ${precision} sha256)
        get_target_property(binary_dir phase_base BINARY_DIR)
        set(kProjectExternalRoot "${binary_dir}/_deps")
        PhaseDownloadBinaryPackage(external_name depth_model url "${url}" url_hash "${sha256}")
        set(model_dir "${kProjectExternalRoot}/depth_model_src")
    else()
        find_program(PHASE_UV uv)
        if(NOT PHASE_UV)
            message(FATAL_ERROR "phase_reconstruction: no ${precision} depth model package is published yet, and exporting the model needs uv (https://docs.astral.sh/uv/). Install uv or set PHASE_DEPTH_MODEL_DIR.")
        endif()
        set(model_dir "${source_dir}/build/Release/models/depth_anything")
        set(export_target phase_depth_model_export)
        if(NOT TARGET ${export_target})
            add_custom_target(${export_target}
                COMMAND "${PHASE_UV}" run python scripts/package_depth_model.py
                WORKING_DIRECTORY "${source_dir}"
                VERBATIM)
        endif()
    endif()

    # A target instead of a post-build step: a deleted model comes back without relinking. The
    # generated script holds the target's folder, because a command that names it would depend on the
    # target, a cycle, when the parent's policies are older than CMake 3.19 (CMP0112). The lock keeps
    # the copies of two programs in one folder apart: Ninja runs them at the same time.
    set(copy_script "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}_depth_model_$<CONFIG>.cmake")
    file(GENERATE OUTPUT "${copy_script}" CONTENT "\
file(LOCK [==[${CMAKE_BINARY_DIR}/CMakeFiles/phase_depth_model.lock]==] GUARD PROCESS TIMEOUT 600)
set(output_dir [==[$<TARGET_FILE_DIR:${target}>/models/depth_anything]==])
file(MAKE_DIRECTORY \"\${output_dir}\")
foreach(name depth_anything_3_small.onnx ${manifest})
    file(COPY_FILE \"${model_dir}/\${name}\" \"\${output_dir}/\${name}\" ONLY_IF_DIFFERENT)
endforeach()
")
    add_custom_target(${target}_depth_model COMMAND "${CMAKE_COMMAND}" -P "${copy_script}" VERBATIM)
    if(export_target)
        add_dependencies(${target}_depth_model ${export_target})
    endif()
    add_dependencies(${target} ${target}_depth_model)
endfunction()
