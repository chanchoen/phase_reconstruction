# phase::point_cloud: photos or a video to a point cloud behind include/phase/. Only that folder is
# passed on; src/ and the third-party headers stay private.
add_library(phase_point_cloud STATIC
	${CMAKE_CURRENT_LIST_DIR}/point_cloud_reconstructor.cc
	${CMAKE_CURRENT_LIST_DIR}/pose_solver.cc
	${CMAKE_CURRENT_LIST_DIR}/video_frame_reader.cc
)
add_library(phase::point_cloud ALIAS phase_point_cloud)
ConfigurePhaseTarget(phase_point_cloud)
target_include_directories(phase_point_cloud
	PUBLIC "${PROJECT_SOURCE_DIR}/include"
	PRIVATE "${PROJECT_SOURCE_DIR}"
)
target_compile_features(phase_point_cloud PUBLIC cxx_std_20)
target_link_libraries(phase_point_cloud PRIVATE phase_sfm phase_depth phase_video phase_vulkan phase_base)
set_target_properties(phase_point_cloud PROPERTIES FOLDER "apps")
