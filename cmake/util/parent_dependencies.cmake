# A prebuilt runtime can be checked before the first external build. Targets
# compiled by the parent (including interface wrappers) are checked at build time.
function(PhaseCheckParentRuntime target source)
    get_target_property(imported "${target}" IMPORTED)
    get_target_property(type "${target}" TYPE)
    if(NOT imported OR type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()
    list(GET phase_external_build_configs 0 CMAKE_TRY_COMPILE_CONFIGURATION)
    try_compile(compatible
        SOURCE_FROM_CONTENT probe.cc "${source}"
        LINK_LIBRARIES "${target}"
        NO_CACHE
        OUTPUT_VARIABLE log)
    if(NOT compatible)
        message(FATAL_ERROR "phase_reconstruction: cannot compile and link with ${target} in ${CMAKE_TRY_COMPILE_CONFIGURATION}.\n${log}")
    endif()
endfunction()

# Decide which recipes to skip before any configure-time download or build.
# Only the named targets cross the directory boundary. The parent's own
# project_external_* lists may also contain unrelated headers and libraries.
function(PhaseSelectParentDependencies)
    cmake_parse_arguments(PARSE_ARGV 0 args "" "out_keys;out_targets" "required")
    set(keys "")
    set(targets "")
    set(remaining ${args_required})
    foreach(pair IN ITEMS
            "eigen;Eigen3::Eigen"
            "zlib;ZLIB::ZLIB"
            "json;nlohmann_json::nlohmann_json"
            "tiny_ply;tinyply::tinyply"
            "nanoflann;nanoflann::nanoflann"
            "tbb;TBB::tbb"
            "onnxruntime;onnxruntime::onnxruntime"
            "ffmpeg;FFmpeg::FFmpeg")
        list(GET pair 0 key)
        list(GET pair 1 target)
        if(TARGET "${target}")
            get_target_property(type "${target}" TYPE)
            if(NOT type MATCHES "^(STATIC|SHARED|INTERFACE|UNKNOWN|OBJECT)_LIBRARY$")
                message(FATAL_ERROR "phase_reconstruction: ${target} must be a library, got ${type}")
            endif()
            list(APPEND keys "${key}")
            list(APPEND targets "${target}")
            message(STATUS "phase_reconstruction: reuse ${target}")
        elseif(key IN_LIST remaining)
            message(FATAL_ERROR "phase_reconstruction: missing required parent target ${target}")
        endif()
        list(REMOVE_ITEM remaining "${key}")
    endforeach()
    if(remaining)
        message(FATAL_ERROR "phase_reconstruction: unknown PHASE_REQUIRED_PARENT_DEPS: ${remaining}")
    endif()
    if("tbb" IN_LIST keys)
        PhaseCheckParentRuntime(TBB::tbb [=[
            #include <tbb/parallel_for.h>
            #include <tbb/task_arena.h>
            int main() {
                tbb::task_arena arena;
                arena.execute([] { tbb::parallel_for(0, 4, [](int) {}); });
            }
        ]=])
    endif()
    if("onnxruntime" IN_LIST keys)
        PhaseCheckParentRuntime(onnxruntime::onnxruntime [=[
            #include <onnxruntime_cxx_api.h>
            #ifdef _WIN32
            #include <dml_provider_factory.h>
            #endif
            int main() {
                Ort::SessionOptions options;
                #ifdef _WIN32
                Ort::ThrowOnError(OrtSessionOptionsAppendExecutionProvider_DML(options, 0));
                #endif
                return Ort::GetVersionString().empty();
            }
        ]=])
    endif()
    set(${args_out_keys} "${keys}" PARENT_SCOPE)
    set(${args_out_targets} "${targets}" PARENT_SCOPE)
endfunction()
