# Only the CLI is built by default. The measurement and rendering tools use
# the same adapters and are available as explicit build targets.
set(kPhaseCliAdapters
	${CMAKE_CURRENT_LIST_DIR}/capture_files.cc
	${CMAKE_CURRENT_LIST_DIR}/cli_options.cc
	${CMAKE_CURRENT_LIST_DIR}/cli_options_reader.cc
	${CMAKE_CURRENT_LIST_DIR}/dense_point_ply_file.cc
	${CMAKE_CURRENT_LIST_DIR}/reconstruction_steps.cc
	${CMAKE_CURRENT_LIST_DIR}/sparse_mapper_with_track_recording.cc
	${CMAKE_CURRENT_LIST_DIR}/video_frame_reader.cc
)
add_executable(phase_reconstruction
	${CMAKE_CURRENT_LIST_DIR}/cli_app.cc
	${CMAKE_CURRENT_LIST_DIR}/main.cc
)
add_executable(phase_measure EXCLUDE_FROM_ALL ${PROJECT_SOURCE_DIR}/benchmarks/measure.cc)
add_executable(phase_render EXCLUDE_FROM_ALL ${PROJECT_SOURCE_DIR}/benchmarks/render.cc)
foreach(kApp IN ITEMS phase_reconstruction phase_measure phase_render)
	target_sources(${kApp} PRIVATE ${kPhaseCliAdapters})
	ConfigurePhaseTarget(${kApp})
	target_include_directories(${kApp} PRIVATE "${PROJECT_SOURCE_DIR}")
	target_link_libraries(${kApp} PRIVATE
		phase_point_cloud phase_sfm phase_depth phase_splat phase_video phase_vulkan phase_base)
	set_target_properties(${kApp} PROPERTIES FOLDER "apps")
endforeach()
