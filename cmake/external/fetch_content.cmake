include(util/parent_dependencies)
PhaseSelectParentDependencies(
    required     ${PHASE_REQUIRED_PARENT_DEPS}
    out_keys     kPhaseParentKeys
    out_targets  kPhaseParentTargets
)

# Checked before the first download, because the externals fail on these with unrelated messages.
if("${CMAKE_SOURCE_DIR};${CMAKE_CURRENT_BINARY_DIR}" MATCHES " ")
    message(FATAL_ERROR "phase_reconstruction : the source and build paths must not contain spaces (FFmpeg and GNU make refuse them): ${CMAKE_SOURCE_DIR}, ${CMAKE_CURRENT_BINARY_DIR}")
endif()
foreach(kLanguage C CXX)
    if(CMAKE_${kLanguage}_COMPILER_ARG1 MATCHES "^ *[^ -]")
        message(FATAL_ERROR "phase_reconstruction : set CMAKE_${kLanguage}_COMPILER_LAUNCHER for a launcher such as ccache instead of a two-word compiler")
    endif()
endforeach()

include(util/operating_system_manager)
set(kProjectExternalRoot "${CMAKE_CURRENT_BINARY_DIR}/_deps")
set(project_external_includes "")
set(project_external_binaries "")
# Keep Eigen's MPL-only policy for both Phase and Spatial-Hash with either provider.
set(project_external_definitions EIGEN_MPL2_ONLY)
set(project_external_runtime_files "")
set(project_external_sources "")
set(project_external_source_includes "")
set(project_external_source_definitions EIGEN_MPL2_ONLY)

if("onnxruntime" IN_LIST kPhaseParentKeys AND PHASE_BUILD_TESTS)
    if(NOT PHASE_PARENT_ONNXRUNTIME_VERSION)
        message(FATAL_ERROR "Set PHASE_PARENT_ONNXRUNTIME_VERSION to the version reported by the parent ONNX Runtime for Phase unit tests.")
    endif()
    list(APPEND project_external_definitions "PHASE_ONNXRUNTIME_VERSION=\"${PHASE_PARENT_ONNXRUNTIME_VERSION}\"")
endif()

# Recipes append to the directory's lists, so include them in this scope.
foreach(kRecipe eigen zlib stb json tiny_ply nanoflann glog spatial_hash lz4 tiny_exif blake3 tbb onnxruntime)
    if(NOT kRecipe IN_LIST kPhaseParentKeys)
        include("${CMAKE_CURRENT_LIST_DIR}/fetch_content/${kRecipe}.cmake")
    endif()
endforeach()
if(PHASE_BUILD_TESTS)
    if(TARGET GTest::gtest_main)
        set(kGtestIncludeDir "")
        set(kGtestBinaries GTest::gtest_main)
    else()
        include(external/fetch_content/gtest)
    endif()
endif()
include(external/fetch_content/glslang)               # GLSL -> SPIR-V at build time
include(external/fetch_content/vulkan_headers)
include(external/fetch_content/vma)
if(APPLE)
	if(NOT phase_apple_vulkan_driver MATCHES "^(moltenvk|kosmickrisp)$")
		message(FATAL_ERROR "phase_apple_vulkan_driver is '${phase_apple_vulkan_driver}': moltenvk or kosmickrisp")
	endif()
	include(external/fetch_content/${phase_apple_vulkan_driver})   # the macOS Vulkan runtime
endif()
if(NOT "ffmpeg" IN_LIST kPhaseParentKeys)
    include(external/fetch_content/ffmpeg)            # video decoding (LGPL 2.1 shared libraries)
endif()
