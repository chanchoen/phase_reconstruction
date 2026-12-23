cmake_minimum_required(VERSION 3.30)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
	# Compiler and linker flags from the shell are not build inputs (a Homebrew LLVM profile's LDFLAGS
	# would link its libunwind); the externals' sub-builds inherit this environment.
	foreach(kShellFlagVariable CFLAGS CXXFLAGS CPPFLAGS LDFLAGS MAKEFLAGS MFLAGS LIBRARY_PATH CPATH CPLUS_INCLUDE_PATH)
		unset(ENV{${kShellFlagVariable}})
	endforeach()

	# =============================================================================
	# Project Setup
	# =============================================================================
	set(CMAKE_CONFIGURATION_TYPES "Release;Debug" CACHE STRING "Build configurations" FORCE)
	if(CMAKE_GENERATOR STREQUAL "Ninja Multi-Config")
		set(CMAKE_DEFAULT_BUILD_TYPE "Release" CACHE STRING "Configuration of a plain cmake --build")
	else()
		unset(CMAKE_DEFAULT_BUILD_TYPE CACHE)
	endif()

	# The oldest macOS the binaries run on, by the Vulkan driver (phase_apple_vulkan_driver, set on the
	# command line or kept in the cache): 15.5 with MoltenVK (the prebuilt MoltenVK and ONNX Runtime
	# libraries need 12.0 and 14.0); 26.0 with KosmicKrisp, which needs Metal 4. Set before project()
	# and forwarded to every external build. Ignored on the other systems.
	if(phase_apple_vulkan_driver STREQUAL "kosmickrisp")
		set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "Oldest macOS phase_reconstruction runs on" FORCE)
	else()
		set(CMAKE_OSX_DEPLOYMENT_TARGET "15.5" CACHE STRING "Oldest macOS phase_reconstruction runs on" FORCE)
	endif()
endif()

project(phase_reconstruction VERSION 0.1.0 LANGUAGES C CXX)

get_property(kIsMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT kIsMultiConfig)
	message(FATAL_ERROR "phase_reconstruction : use a multi-config generator (Ninja Multi-Config or Visual Studio)")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(APPLE)
	set(CMAKE_BUILD_RPATH "@loader_path")
elseif(UNIX)
	set(CMAKE_BUILD_RPATH "$ORIGIN")
endif()

# Every binary of a configuration lands in build/<Config>/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

# Packages come from the pinned externals only, never from Homebrew or /usr/local.
set(CMAKE_IGNORE_PREFIX_PATH "/opt/homebrew;/usr/local")

if(MSVC)
	add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/W4;/permissive-;/Zc:__cplusplus;/utf-8;/bigobj>")
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS UNICODE _UNICODE NOMINMAX)
else()
	add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Visual Studio: compile every file of a project in parallel (MultiToolTask) with one limit of
# compiler processes for the whole build: the logical cores, at most one compiler per 1.5 GiB of
# physical memory (the Eigen-heavy files take about that much).
if(CMAKE_GENERATOR MATCHES "^Visual Studio")
	set(phase_max_compile_processes "" CACHE STRING "Compiler processes a Visual Studio build runs at once (empty: from cores and memory)")
	if(phase_max_compile_processes)
		set(kMaxCompileProcesses ${phase_max_compile_processes})
	else()
		cmake_host_system_information(RESULT kHostLogicalCores QUERY NUMBER_OF_LOGICAL_CORES)
		cmake_host_system_information(RESULT kHostMemoryMiB QUERY TOTAL_PHYSICAL_MEMORY)
		math(EXPR kMemoryBoundProcesses "${kHostMemoryMiB} / 1536")
		set(kMaxCompileProcesses ${kHostLogicalCores})
		if(kMemoryBoundProcesses LESS kMaxCompileProcesses)
			set(kMaxCompileProcesses ${kMemoryBoundProcesses})
		endif()
		if(kMaxCompileProcesses LESS 1)
			set(kMaxCompileProcesses 1)
		endif()
	endif()
	set(CMAKE_VS_GLOBALS
		"UseMultiToolTask=true"
		"EnforceProcessCountAcrossBuilds=true"
		"MultiProcMaxCount=${kMaxCompileProcesses}"
	)
endif()

# =============================================================================
# Options
# =============================================================================
option(PHASE_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})
option(PHASE_BUILD_CLI "Build the phase_reconstruction command line" ${PROJECT_IS_TOP_LEVEL})
# The macOS Vulkan driver the build fetches and puts beside the binaries; changes no feature.
set(phase_apple_vulkan_driver "moltenvk" CACHE STRING "Vulkan driver of the macOS build: moltenvk (prebuilt release) or kosmickrisp (built from Mesa's source)")
set(phase_external_build_configs "Release" CACHE STRING "Configurations the externals are built for")
set(PHASE_DEPTH_MODEL_DIR "" CACHE PATH "Folder of a packaged depth model phase_package_depth_model copies instead of downloading one")
foreach(kConfig ${phase_external_build_configs})
	if(NOT kConfig IN_LIST CMAKE_CONFIGURATION_TYPES)
		message(FATAL_ERROR "phase_external_build_configs: '${kConfig}' is not one of ${CMAKE_CONFIGURATION_TYPES}")
	endif()
endforeach()

# =============================================================================
# External Dependencies
# =============================================================================
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/external/fetch_content.cmake")

find_package(Threads REQUIRED)
set(project_external_binaries
	${project_external_binaries}
	Threads::Threads
	${CMAKE_DL_LIBS}
)
if(WIN32)
	set(project_external_binaries ${project_external_binaries} shell32)
elseif(UNIX AND NOT APPLE)
	# GNU ld resolves static archives in one pass; the group lets them reference each other.
	set(kStaticExternalBinaries ${project_external_binaries})
	list(FILTER kStaticExternalBinaries INCLUDE REGEX "[.]a$")
	list(FILTER project_external_binaries EXCLUDE REGEX "[.]a$")
	list(JOIN kStaticExternalBinaries "," kStaticExternalBinaryGroup)
	set(project_external_binaries
		"$<LINK_GROUP:RESCAN,${kStaticExternalBinaryGroup}>"
		${project_external_binaries}
	)
endif()

# std::stop_token needs -fexperimental-library with Apple's libc++.
include(CheckCXXSourceCompiles)
set(kStopTokenProbeSource "#include <stop_token>\nint main() { std::stop_source source; return source.get_token().stop_requested() ? 1 : 0; }\n")
check_cxx_source_compiles("${kStopTokenProbeSource}" PHASE_STOP_TOKEN_AVAILABLE)
if(NOT PHASE_STOP_TOKEN_AVAILABLE)
	set(CMAKE_REQUIRED_FLAGS "-fexperimental-library")
	set(CMAKE_REQUIRED_LINK_OPTIONS "-fexperimental-library")
	check_cxx_source_compiles("${kStopTokenProbeSource}" PHASE_STOP_TOKEN_AVAILABLE_WITH_EXPERIMENTAL_LIBRARY)
	unset(CMAKE_REQUIRED_FLAGS)
	unset(CMAKE_REQUIRED_LINK_OPTIONS)
	if(NOT PHASE_STOP_TOKEN_AVAILABLE_WITH_EXPERIMENTAL_LIBRARY)
		message(FATAL_ERROR "The C++ standard library does not provide std::stop_token")
	endif()
	add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-fexperimental-library>")
	add_link_options(-fexperimental-library)
endif()

# =============================================================================
# Compile-time Definitions
#   The operating system alone decides the ONNX Runtime execution provider (CoreML on Apple,
#   DirectML of the Windows ML runtime on Windows, CPU on Linux).
# =============================================================================
set(kFeatureDefinitions ${project_external_definitions})
if(APPLE)
	list(APPEND kFeatureDefinitions PHASE_HAS_COREML_EXECUTION_PROVIDER=1)
elseif(WIN32)
	list(APPEND kFeatureDefinitions PHASE_HAS_DML_EXECUTION_PROVIDER=1)
endif()

set(kGeneratedIncludeDir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(kIncludeDirs
	"${CMAKE_CURRENT_SOURCE_DIR}/src"
	${kGeneratedIncludeDir}
)

# Third-party sources built from source (TinyEXIF, lz4, Spatial-Hash) form their own library with
# only their own include directories and definitions. Their warnings are not this project's.
if(project_external_sources)
	add_library(phase_third_party STATIC ${project_external_sources})
	if("eigen" IN_LIST kPhaseParentKeys)
		target_link_libraries(phase_third_party PRIVATE Eigen3::Eigen)
	endif()
	target_include_directories(phase_third_party SYSTEM PRIVATE ${project_external_source_includes})
	target_compile_definitions(phase_third_party PRIVATE ${project_external_source_definitions})
	set_target_properties(phase_third_party PROPERTIES FOLDER "external")
	if(MSVC)
		set_source_files_properties(${project_external_sources} PROPERTIES COMPILE_OPTIONS "/W0")
	else()
		set_source_files_properties(${project_external_sources} PROPERTIES COMPILE_OPTIONS "-w")
	endif()
endif()

# =============================================================================
# Libraries (one per module; src/ keeps the layer folders, docs/architecture.md)
#   phase_base    data types, geometry, file formats, platform
#   phase_vulkan  the Vulkan base (device, memory, pipelines, render graph, compute)
#   phase_sfm     structure from motion: SIFT, matching, view graph, global positioning, bundle adjustment
#   phase_depth   Depth Anything 3 inference (ONNX Runtime) and the dense surface points
#   phase_splat   Gaussian splatting training
#   phase_video   video decoding (FFmpeg) and keyframe selection
#   phase_point_cloud  photos or a video to a point cloud (apps/library, include/phase)
# =============================================================================
include(${CMAKE_CURRENT_SOURCE_DIR}/src/libraries.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/apps/library/target.cmake)

if(PHASE_BUILD_CLI)
	include(${CMAKE_CURRENT_SOURCE_DIR}/apps/cli/target.cmake)
endif()

# =============================================================================
# Runtime files (Windows and Linux: the external shared libraries next to the binaries; Apple: the
# Vulkan runtime of the chosen driver, libMoltenVK.dylib or the loader and KosmicKrisp, which
# phase_reconstruction opens itself).
# =============================================================================
include(util/runtime_files)
set_property(TARGET phase_base PROPERTY PHASE_RUNTIME_FILES "${project_external_runtime_files}")
if(project_external_runtime_files AND (PROJECT_IS_TOP_LEVEL OR PHASE_BUILD_CLI OR PHASE_BUILD_TESTS))
	add_custom_target(phase_runtime_files ALL
		COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different ${project_external_runtime_files} "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
		VERBATIM)
	add_dependencies(phase_base phase_runtime_files)
endif()

# =============================================================================
# Tests
# =============================================================================
if(PHASE_BUILD_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()
