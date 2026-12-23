cmake_minimum_required(VERSION 3.30)
project(PhaseParentTest LANGUAGES C CXX)

# Windows Release integration test. Use the standalone build as a parent
# installation without sharing any writable dependency or generated directory.
get_filename_component(phase_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(parent_deps "${phase_source}/build/_deps" CACHE PATH "Standalone dependency installation")
set(configs_before "${CMAKE_CONFIGURATION_TYPES}")
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(project_external_sources "parent_only.cpp")
set(project_external_binaries "parent_only.lib")
set(project_external_runtime_files "parent_only.dll")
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

set(zlib "${parent_deps}/zlib_install/Release")
add_library(ZLIB::ZLIB STATIC IMPORTED)
set_target_properties(ZLIB::ZLIB PROPERTIES
    IMPORTED_LOCATION "${zlib}/lib/zlibstatic.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${zlib}/include")
find_package(TBB CONFIG REQUIRED COMPONENTS tbb
    PATHS "${parent_deps}/tbb_install/Release" NO_DEFAULT_PATH)

set(ort "${parent_deps}/windowsml_src")
set(native "${ort}/runtimes/win-x64/native")
add_library(onnxruntime::onnxruntime SHARED IMPORTED)
set_target_properties(onnxruntime::onnxruntime PROPERTIES
    IMPORTED_IMPLIB "${ort}/lib/native/x64/onnxruntime.lib"
    IMPORTED_LOCATION "${native}/onnxruntime.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${ort}/include/winml")

set(PHASE_REQUIRED_PARENT_DEPS eigen json nanoflann tiny_ply zlib tbb onnxruntime)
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
if(files MATCHES "tbb12|onnxruntime|DirectML|parent_only")
    message(FATAL_ERROR "Phase would deploy a parent runtime: ${files}")
endif()
foreach(key IN LISTS PHASE_REQUIRED_PARENT_DEPS ITEMS windowsml)
    if(EXISTS "${CMAKE_CURRENT_BINARY_DIR}/phase/_deps/${key}_src")
        message(FATAL_ERROR "Phase fetched a parent dependency: ${key}")
    endif()
endforeach()

add_executable(phase_consumer main.cc)
target_link_libraries(phase_consumer PRIVATE phase::point_cloud phase::sfm phase::depth phase::splat phase::video)
add_custom_command(TARGET phase_consumer POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:TBB::tbb>" "$<TARGET_FILE:onnxruntime::onnxruntime>" "${native}/DirectML.dll"
        "$<TARGET_FILE_DIR:phase_consumer>" VERBATIM)
phase_copy_runtime_files(phase_consumer)
enable_testing()
add_test(NAME parent_reuse COMMAND phase_consumer)
