
# phase::point_cloud: decoded images to a point cloud or to Gaussian splats, and the keyframes of
# decoded video frames, behind include/phase/. Only that folder is passed on; src/ and the third-party headers stay
# private. Files and videos are read by the caller (apps/cli does it for the command line).
add_library(phase_point_cloud STATIC
	${CMAKE_CURRENT_LIST_DIR}/decode_images_use_case.cc
	${CMAKE_CURRENT_LIST_DIR}/decoded_image.cc
	${CMAKE_CURRENT_LIST_DIR}/depth_estimator_factory_composer.cc
	${CMAKE_CURRENT_LIST_DIR}/estimate_depth_use_case.cc
	${CMAKE_CURRENT_LIST_DIR}/gaussian_splat_reconstruction_orchestrator.cc
	${CMAKE_CURRENT_LIST_DIR}/gaussian_splat_reconstructor.cc
	${CMAKE_CURRENT_LIST_DIR}/image_sequence_source_frame_converter.cc
	${CMAKE_CURRENT_LIST_DIR}/initialize_splats_use_case.cc
	${CMAKE_CURRENT_LIST_DIR}/optimize_gaussians_use_case.cc
	${CMAKE_CURRENT_LIST_DIR}/point_cloud_reconstructor.cc
	${CMAKE_CURRENT_LIST_DIR}/progress_reporter_with_observer.cc
	${CMAKE_CURRENT_LIST_DIR}/reconstructed_gaussian_splats.cc
	${CMAKE_CURRENT_LIST_DIR}/reconstructed_gaussian_splats_converter.cc
	${CMAKE_CURRENT_LIST_DIR}/reconstructed_point_cloud.cc
	${CMAKE_CURRENT_LIST_DIR}/reconstructed_point_cloud_converter.cc
	${CMAKE_CURRENT_LIST_DIR}/sfm_matcher_choice_calculator.cc
	${CMAKE_CURRENT_LIST_DIR}/solve_poses_use_case.cc
	${CMAKE_CURRENT_LIST_DIR}/structure_from_motion_composer.cc
	${CMAKE_CURRENT_LIST_DIR}/surface_reconstruction_orchestrator.cc
	${CMAKE_CURRENT_LIST_DIR}/video_frame_stream_with_image_sequence.cc
	${CMAKE_CURRENT_LIST_DIR}/video_keyframe_selector.cc
)
add_library(phase::point_cloud ALIAS phase_point_cloud)
ConfigurePhaseTarget(phase_point_cloud)
target_include_directories(phase_point_cloud
	PUBLIC "${PROJECT_SOURCE_DIR}/include"
	PRIVATE "${PROJECT_SOURCE_DIR}"
)
target_compile_features(phase_point_cloud PUBLIC cxx_std_20)
target_link_libraries(phase_point_cloud PRIVATE phase_sfm phase_depth phase_splat phase_video phase_vulkan phase_base)
set_target_properties(phase_point_cloud PROPERTIES FOLDER "apps")
