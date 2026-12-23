# Unit tests (tests/unit mirrors src/; exported from the private engine with the sources).
#   unit      : phase_unit_test   (tests/unit/<folder>/sources.cmake)
#   contract  : layer_contract    (tests/check_layers.py)
# GPU tests skip themselves when no Vulkan device meets the baseline (32-wide compute subgroups
# among others; CPU Vulkan drivers such as lavapipe offer at most 16).
include(GoogleTest)
find_package(Python3 COMPONENTS Interpreter)

set(kUnitDir "${CMAKE_CURRENT_SOURCE_DIR}/unit")

add_executable(phase_unit_test apps/point_cloud_reconstructor_test.cc)
target_include_directories(phase_unit_test PRIVATE ${kIncludeDirs} ${kUnitDir})
target_include_directories(phase_unit_test SYSTEM PRIVATE ${project_external_includes} ${kGtestIncludeDir})
target_compile_definitions(phase_unit_test PRIVATE ${kFeatureDefinitions})
target_link_libraries(phase_unit_test PRIVATE
	phase_point_cloud phase_sfm phase_depth phase_splat phase_video phase_vulkan phase_base
	${kGtestBinaries} Threads::Threads)
target_precompile_headers(phase_unit_test PRIVATE ${kPhasePrecompiledHeaders} <gtest/gtest.h>)
set_target_properties(phase_unit_test PROPERTIES FOLDER "test")

include(${PROJECT_SOURCE_DIR}/cmake/generated/test_folders.cmake)
foreach(kFolder ${kExportedTestFolders})
	if(kFolder MATCHES "^infrastructure/platform/(posix|windows)$" AND NOT kFolder STREQUAL "infrastructure/platform/${kPlatformDir}")
		continue()
	endif()
	include(${kUnitDir}/${kFolder}/sources.cmake)
endforeach()

gtest_discover_tests(phase_unit_test PROPERTIES LABELS "unit" DISCOVERY_TIMEOUT 30)

get_target_property(kUnitTestSrcs phase_unit_test SOURCES)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${kUnitTestSrcs})

if(Python3_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/check_layers.py")
	add_test(NAME layer_contract COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/check_layers.py"
		WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
	set_tests_properties(layer_contract PROPERTIES LABELS "contract")
endif()

foreach(case standalone partial missing unknown)
	add_test(NAME phase_dependencies_${case}
		COMMAND "${CMAKE_COMMAND}" -G "${CMAKE_GENERATOR}"
			-S "${CMAKE_CURRENT_SOURCE_DIR}/cmake/selection"
			-B "${CMAKE_CURRENT_BINARY_DIR}/selection/${case}" "-DCASE=${case}")
	set_tests_properties(phase_dependencies_${case} PROPERTIES LABELS "contract")
endforeach()
set_tests_properties(phase_dependencies_missing PROPERTIES PASS_REGULAR_EXPRESSION "missing required parent target TBB::tbb")
set_tests_properties(phase_dependencies_unknown PROPERTIES PASS_REGULAR_EXPRESSION "unknown PHASE_REQUIRED_PARENT_DEPS")

foreach(case download folder)
	add_test(NAME phase_depth_model_${case}
		COMMAND "${CMAKE_CTEST_COMMAND}" -C Release --build-and-test
			"${CMAKE_CURRENT_SOURCE_DIR}/cmake/depth_model" "${CMAKE_CURRENT_BINARY_DIR}/depth_model/${case}"
			--build-generator "${CMAKE_GENERATOR}" --build-config Release
			--build-options "-DCASE=${case}"
			--test-command "${CMAKE_CTEST_COMMAND}" -C Release --output-on-failure)
	set_tests_properties(phase_depth_model_${case} PROPERTIES LABELS "contract")
endforeach()
add_test(NAME phase_depth_model_empty
	COMMAND "${CMAKE_COMMAND}" -G "${CMAKE_GENERATOR}"
		-S "${CMAKE_CURRENT_SOURCE_DIR}/cmake/depth_model"
		-B "${CMAKE_CURRENT_BINARY_DIR}/depth_model/empty" -DCASE=empty)
set_tests_properties(phase_depth_model_empty PROPERTIES LABELS "contract"
	PASS_REGULAR_EXPRESSION "PHASE_DEPTH_MODEL_DIR has no manifest.json")

if(Python3_FOUND AND TARGET phase_reconstruction)
	set(kVideoTestArgs)
	find_program(kPhaseTestEncoder NAMES ffmpeg)
	if(kPhaseTestEncoder)
		list(APPEND kVideoTestArgs --encoder "${kPhaseTestEncoder}")
	endif()
	add_test(NAME cli_contract COMMAND "${Python3_EXECUTABLE}"
		"${CMAKE_CURRENT_SOURCE_DIR}/check_cli.py" "$<TARGET_FILE:phase_reconstruction>" ${kVideoTestArgs})
	set_tests_properties(cli_contract PROPERTIES LABELS "contract")
endif()
