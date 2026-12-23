# The structure from motion compute shaders (global positioning and bundle adjustment): the pinned
# glslang compiles each to SPIR-V words at build time; sparse_least_squares_kernels.h includes them
# from ${kGeneratedIncludeDir}. #include "x.glsl" resolves under this shader root.
include(util/vulkan_shader_compiler)
set(kSfmShaderRoot "${CMAKE_CURRENT_LIST_DIR}/shaders")
set(kSfmShaderIncludes
	"${kSfmShaderRoot}/bundle_adjustment/bundle_adjustment_layout.glsl"
	"${kSfmShaderRoot}/bundle_adjustment/bundle_adjustment_observation.glsl"
	"${kSfmShaderRoot}/bundle_adjustment/bundle_adjustment_products.glsl"
	"${kSfmShaderRoot}/bundle_adjustment/linearize_bundle_adjustment.glsl"
	"${kSfmShaderRoot}/common/apply_schur_camera_chunks.glsl"
	"${kSfmShaderRoot}/common/apply_schur_points.glsl"
	"${kSfmShaderRoot}/common/back_substitute_points.glsl"
	"${kSfmShaderRoot}/common/calculate_camera_blocks.glsl"
	"${kSfmShaderRoot}/common/calculate_point_blocks.glsl"
	"${kSfmShaderRoot}/common/image_feature_contract.h"
	"${kSfmShaderRoot}/common/least_squares_layout.glsl"
	"${kSfmShaderRoot}/common/order_linearization_by_camera.glsl"
	"${kSfmShaderRoot}/common/point_blocks.glsl"
	"${kSfmShaderRoot}/common/point_product_sum.glsl"
	"${kSfmShaderRoot}/common/reduced_input.glsl"
	"${kSfmShaderRoot}/common/sparse_least_squares_contract.h"
	"${kSfmShaderRoot}/common/sum_camera_chunks.glsl"
	"${kSfmShaderRoot}/feature_extraction/blur_scale_space_level.glsl"
	"${kSfmShaderRoot}/feature_extraction/scale_space_gradient.glsl"
	"${kSfmShaderRoot}/feature_extraction/scale_space_layout.glsl"
	"${kSfmShaderRoot}/feature_matching/descriptor_match_layout.glsl"
	"${kSfmShaderRoot}/global_positioning/global_positioning_layout.glsl"
	"${kSfmShaderRoot}/global_positioning/global_positioning_observation.glsl"
	"${kSfmShaderRoot}/global_positioning/global_positioning_products.glsl")
set(kSfmShaders
	bundle_adjustment/apply_schur_bundle_adjustment_camera_chunks.comp
	bundle_adjustment/apply_schur_bundle_adjustment_points.comp
	bundle_adjustment/back_substitute_bundle_adjustment_points.comp
	bundle_adjustment/calculate_bundle_adjustment_camera_blocks.comp
	bundle_adjustment/calculate_bundle_adjustment_point_blocks.comp
	bundle_adjustment/linearize_bundle_adjustment.comp
	bundle_adjustment/order_bundle_adjustment_linearization_by_camera.comp
	bundle_adjustment/sum_bundle_adjustment_camera_chunks.comp
	bundle_adjustment/apply_schur_tangential_bundle_adjustment_camera_chunks.comp
	bundle_adjustment/apply_schur_tangential_bundle_adjustment_points.comp
	bundle_adjustment/back_substitute_tangential_bundle_adjustment_points.comp
	bundle_adjustment/calculate_tangential_bundle_adjustment_camera_blocks.comp
	bundle_adjustment/calculate_tangential_bundle_adjustment_point_blocks.comp
	bundle_adjustment/order_tangential_bundle_adjustment_linearization_by_camera.comp
	bundle_adjustment/sum_tangential_bundle_adjustment_camera_chunks.comp
	bundle_adjustment/linearize_tangential_bundle_adjustment.comp
	feature_extraction/blur_scale_space_columns.comp
	feature_extraction/blur_scale_space_rows.comp
	feature_extraction/accumulate_descriptor_cells.comp
	feature_extraction/encode_descriptors.comp
	feature_extraction/orient_scale_space_keypoints.comp
	feature_extraction/detect_scale_space_extrema.comp
	feature_extraction/downsample_scale_space_level.comp
	feature_extraction/upsample_gray_image.comp
	feature_matching/match_descriptors.comp
	feature_matching/match_reverse_descriptors.comp
	global_positioning/apply_schur_global_positioning_camera_chunks.comp
	global_positioning/apply_schur_global_positioning_points.comp
	global_positioning/back_substitute_global_positioning_points.comp
	global_positioning/calculate_global_positioning_camera_blocks.comp
	global_positioning/calculate_global_positioning_point_blocks.comp
	global_positioning/linearize_global_positioning.comp
	global_positioning/order_global_positioning_linearization_by_camera.comp
	global_positioning/sum_global_positioning_camera_chunks.comp)
set(kSfmShaderSpirvIncludes)
foreach(kSfmShader ${kSfmShaders})
	string(REPLACE "." "_" kSfmShaderStem "${kSfmShader}")
	set(kSfmShaderSpirv "${kGeneratedIncludeDir}/infrastructure/sfm/shaders/${kSfmShaderStem}_spirv.inc")
	AddVulkanShader(
		shader              "${kSfmShaderRoot}/${kSfmShader}"
		spirv_include       "${kSfmShaderSpirv}"
		include_directory   "${kSfmShaderRoot}"
		depends             ${kSfmShaderIncludes}
	)
	list(APPEND kSfmShaderSpirvIncludes "${kSfmShaderSpirv}")
endforeach()
add_custom_target(phase_sfm_shaders DEPENDS ${kSfmShaderSpirvIncludes})
add_dependencies(${kLibraryName} phase_sfm_shaders)
