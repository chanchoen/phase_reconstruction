# The module libraries. The folders under src/ and their sources.cmake files are exported from the
# private engine (tools/oss_export/export.py there): each sources.cmake adds its files to the
# library of their module. The module of a file is decided by the export from the include
# closures, and the allowed directions are:
#
#   phase_base <- phase_vulkan <- phase_sfm, phase_splat
#   phase_base <- phase_depth, phase_video
#
# Inside the libraries the layer rules of docs/architecture.md hold (domain <- core <-
# infrastructure).

set(kPhaseModules base vulkan sfm depth splat video)

# Precompiled headers: standard headers most files include, and Eigen. Only third-party and
# standard headers belong here.
set(kPhasePrecompiledHeaders
	<algorithm>
	<cmath>
	<cstddef>
	<cstdint>
	<filesystem>
	<map>
	<memory>
	<optional>
	<stdexcept>
	<string>
	<string_view>
	<utility>
	<vector>
	"${CMAKE_CURRENT_LIST_DIR}/wrapped_external/eigen_dense_include.h"
)

function(ConfigurePhaseTarget target)
	target_include_directories(${target} PRIVATE ${kIncludeDirs})
	target_include_directories(${target} SYSTEM PRIVATE ${project_external_includes})
	target_compile_definitions(${target} PRIVATE ${kFeatureDefinitions})
endfunction()

foreach(kModule ${kPhaseModules})
	add_library(phase_${kModule} STATIC)
	ConfigurePhaseTarget(phase_${kModule})
	set_target_properties(phase_${kModule} PROPERTIES FOLDER "phase")
endforeach()
target_precompile_headers(phase_base PRIVATE ${kPhasePrecompiledHeaders})
foreach(kModule vulkan sfm depth splat video)
	target_precompile_headers(phase_${kModule} REUSE_FROM phase_base)
endforeach()

# A project that adds this repository (FetchContent or add_subdirectory, README "Use as a library")
# links phase::<module> and gets the include directories, definitions and language level through
# phase_base, which every module links.
target_include_directories(phase_base PUBLIC ${kIncludeDirs})
target_include_directories(phase_base SYSTEM PUBLIC ${project_external_includes})
target_compile_definitions(phase_base PUBLIC ${kFeatureDefinitions})
target_compile_features(phase_base PUBLIC cxx_std_20)
foreach(kModule ${kPhaseModules})
	add_library(phase::${kModule} ALIAS phase_${kModule})
endforeach()

target_link_libraries(phase_base PUBLIC ${project_external_binaries} ${kPhaseParentTargets})
if(TARGET phase_third_party)
	target_link_libraries(phase_base PUBLIC phase_third_party)
endif()
target_link_libraries(phase_vulkan PUBLIC phase_base)
target_link_libraries(phase_sfm PUBLIC phase_vulkan phase_base)
target_link_libraries(phase_splat PUBLIC phase_vulkan phase_base)
target_link_libraries(phase_depth PUBLIC phase_base)
target_link_libraries(phase_video PUBLIC phase_base)

# Every exported folder; the platform folder of the other operating system is skipped.
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/generated/source_folders.cmake)
foreach(kFolder ${kExportedSourceFolders})
	if(kFolder MATCHES "^infrastructure/platform/(posix|windows)$" AND NOT kFolder STREQUAL "infrastructure/platform/${kPlatformDir}")
		continue()
	endif()
	if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/${kFolder}/sources.cmake")
		include(${CMAKE_CURRENT_LIST_DIR}/${kFolder}/sources.cmake)
	endif()
endforeach()

include(util/stb_symbol_prefix)

if("tiny_ply" IN_LIST kPhaseParentKeys)
	# The parent target owns TINYPLY_IMPLEMENTATION, including for static links.
	set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/core/io/ply/tinyply_implementation.cc"
		PROPERTIES HEADER_FILE_ONLY TRUE)
endif()

# Shader builds of the two GPU modules (their link.cmake files are exported unchanged and name
# the library they build for in kLibraryName).
set(kLibraryName phase_sfm)
include(${CMAKE_CURRENT_LIST_DIR}/infrastructure/sfm/link.cmake)
set(kLibraryName phase_splat)
include(${CMAKE_CURRENT_LIST_DIR}/infrastructure/splat/link.cmake)
unset(kLibraryName)

foreach(kModule ${kPhaseModules})
	get_target_property(kModuleSources phase_${kModule} SOURCES)
	if(kModuleSources)
		source_group(TREE ${CMAKE_CURRENT_LIST_DIR} FILES ${kModuleSources})
	endif()
endforeach()
