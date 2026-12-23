cmake_minimum_required(VERSION 3.30)
project(PhaseParentTest LANGUAGES C CXX)

# Release integration test (Windows x64 and Linux x64). Use the standalone build as a parent
# installation without sharing any writable dependency or generated directory.
get_filename_component(phase_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(parent_deps "${phase_source}/build/_deps" CACHE PATH "Standalone dependency installation")
set(configs_before "${CMAKE_CONFIGURATION_TYPES}")
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(project_external_sources "parent_only.cpp")
set(project_external_binaries "parent_only${CMAKE_STATIC_LIBRARY_SUFFIX}")
set(project_external_runtime_files "parent_only${CMAKE_SHARED_LIBRARY_SUFFIX}")
function(BuildExternalProject)
    set(parent_helper_called TRUE PARENT_SCOPE)
endfunction()

function(ParentHeaders target path)
    add_library(${target} INTERFACE IMPORTED)
    set_target_properties(${target} PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${parent_deps}/${path}")
endfunction()
ParentHeaders(Eigen3::Eigen eigen_src)
ParentHeaders(nlohmann_json::nlohmann_json json_src/single_include)
ParentHeaders(nanoflann::nanoflann nanoflann_src/include)

set(tiny "${parent_deps}/tiny_ply_src/source")
add_library(parent_tinyply STATIC "${tiny}/tinyply.cpp")
target_include_directories(parent_tinyply PUBLIC "${tiny}")
add_library(tinyply::tinyply ALIAS parent_tinyply)

if(WIN32)
    set(zlib_library zlibstatic.lib)
else()
    set(zlib_library libz.a)
endif()
set(zlib "${parent_deps}/zlib_install/Release")
add_library(ZLIB::ZLIB STATIC IMPORTED)
set_target_properties(ZLIB::ZLIB PROPERTIES
    IMPORTED_LOCATION "${zlib}/lib/${zlib_library}"
    INTERFACE_INCLUDE_DIRECTORIES "${zlib}/include")
find_package(TBB CONFIG REQUIRED COMPONENTS tbb
    PATHS "${parent_deps}/tbb_install/Release" NO_DEFAULT_PATH)

add_library(onnxruntime::onnxruntime SHARED IMPORTED)
if(WIN32)
    set(ort "${parent_deps}/windowsml_src")
    set(native "${ort}/runtimes/win-x64/native")
    set_target_properties(onnxruntime::onnxruntime PROPERTIES
        IMPORTED_IMPLIB "${ort}/lib/native/x64/onnxruntime.lib"
        IMPORTED_LOCATION "${native}/onnxruntime.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${ort}/include/winml")
else()
    set(ort "${parent_deps}/onnxruntime_src")
    set_target_properties(onnxruntime::onnxruntime PROPERTIES
        IMPORTED_LOCATION "${ort}/runtimes/linux-x64/native/libonnxruntime.so.1"
        INTERFACE_INCLUDE_DIRECTORIES "${ort}/build/native/include")
endif()

set(ffmpeg "${parent_deps}/ffmpeg_install/Release")
file(GLOB ffmpeg_dlls "${ffmpeg}/bin/*.dll")
ParentHeaders(FFmpeg::FFmpeg ffmpeg_install/Release/include)
foreach(library avformat avcodec swscale avutil)
    find_library(ffmpeg_${library} ${library} PATHS "${ffmpeg}/lib" REQUIRED NO_DEFAULT_PATH)
    target_link_libraries(FFmpeg::FFmpeg INTERFACE "${ffmpeg_${library}}")
endforeach()

set(PHASE_REQUIRED_PARENT_DEPS eigen json nanoflann tiny_ply zlib tbb onnxruntime ffmpeg)
add_subdirectory("${phase_source}" phase)
BuildExternalProject()
if(NOT parent_helper_called)
    message(FATAL_ERROR "Phase replaced the parent's BuildExternalProject function")
endif()
if(TARGET phase_reconstruction OR TARGET phase_unit_test OR NOT TARGET phase_sfm)
    message(FATAL_ERROR "Unexpected embedded targets")
endif()
if(NOT configs_before STREQUAL CMAKE_CONFIGURATION_TYPES)
    message(FATAL_ERROR "Phase changed the parent configurations")
endif()
get_target_property(files phase_base PHASE_RUNTIME_FILES)
if(files MATCHES "tbb12|libtbb|onnxruntime|DirectML|avformat|avcodec|swscale|avutil|parent_only")
    message(FATAL_ERROR "Phase would deploy a parent runtime: ${files}")
endif()
foreach(key IN LISTS PHASE_REQUIRED_PARENT_DEPS ITEMS windowsml ffmpeg_msys2)
    if(EXISTS "${CMAKE_CURRENT_BINARY_DIR}/phase/_deps/${key}_src")
        message(FATAL_ERROR "Phase fetched a parent dependency: ${key}")
    endif()
endforeach()

# The parent provides every runtime file, so give phase_copy_runtime_files() one to copy.
set(runtime_probe "${CMAKE_CURRENT_BINARY_DIR}/phase_runtime_probe.txt")
file(WRITE "${runtime_probe}" "probe\n")
set_property(TARGET phase_base APPEND PROPERTY PHASE_RUNTIME_FILES "${runtime_probe}")

add_executable(phase_consumer main.cc)
target_link_libraries(phase_consumer PRIVATE phase::point_cloud phase::sfm phase::depth phase::splat phase::video)
if(WIN32)
    # Elsewhere the program records the folders of the parent's libraries.
    add_custom_command(TARGET phase_consumer POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:TBB::tbb>" "$<TARGET_FILE:onnxruntime::onnxruntime>" "${native}/DirectML.dll"
            ${ffmpeg_dlls} "$<TARGET_FILE_DIR:phase_consumer>" VERBATIM)
endif()
phase_copy_runtime_files(phase_consumer)
enable_testing()
add_test(NAME parent_reuse COMMAND phase_consumer)
add_test(NAME runtime_files_copied COMMAND "${CMAKE_COMMAND}" -E compare_files
    "${runtime_probe}" "$<TARGET_FILE_DIR:phase_consumer>/phase_runtime_probe.txt")
