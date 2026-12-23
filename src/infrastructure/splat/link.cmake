# The Gaussian compute shaders (preparation and training): the pinned glslang compiles each to
# SPIR-V words at build time; the *_kernels.h headers include them from ${kGeneratedIncludeDir}.
# #include "x.glsl" resolves under this shader root. The viewport shaders
# (infrastructure/rendering/vulkan/link.cmake) include the common/ contract from here too.
include(util/vulkan_shader_compiler)
set(kSplatShaderRoot "${CMAKE_CURRENT_LIST_DIR}/shaders")
set(kSplatShaderIncludes
	"${kSplatShaderRoot}/common/correctly_rounded.glsl"
	"${kSplatShaderRoot}/common/gpu_splat.glsl"
	"${kSplatShaderRoot}/common/sh_basis.glsl"
	"${kSplatShaderRoot}/common/splat_contract.glsl"
	"${kSplatShaderRoot}/common/splat_contribution_layout.h"
	"${kSplatShaderRoot}/common/splat_tile_batch.glsl"
	"${kSplatShaderRoot}/preparation/cooperative_tiles.glsl"
	"${kSplatShaderRoot}/preparation/device_counts.glsl"
	"${kSplatShaderRoot}/preparation/preparation_types.glsl"
	"${kSplatShaderRoot}/preparation/tile_culling.glsl"
	"${kSplatShaderRoot}/preparation/workgroup_exclusive_sum.glsl"
	"${kSplatShaderRoot}/training/densify/densify_columns.glsl"
	"${kSplatShaderRoot}/training/densify/densify_common.glsl"
	"${kSplatShaderRoot}/training/optimization/gaussian_parameter_update.glsl"
	"${kSplatShaderRoot}/training/optimization/photometric_loss.glsl"
	"${kSplatShaderRoot}/training/raster/backward_chunk.glsl"
	"${kSplatShaderRoot}/training/raster/splat_backward_contract.glsl"
	"${kSplatShaderRoot}/training/raster/splat_compositing_output.glsl"
	"${kSplatShaderRoot}/training/raster/splat_parameter_gradient_parameters.glsl"
	"${kSplatShaderRoot}/training/raster/splat_screen_gradient.glsl"
	"${kSplatShaderRoot}/training/raster/splat_tile_entry_gradients_per_chunk_subgroup.glsl")
set(kSplatShaders
	preparation/calculate_tile_offsets.comp
	preparation/compact_visible_splats.comp
	preparation/count_band_tile_entries.comp
	preparation/count_projected_splats.comp
	preparation/count_tile_row_entries.comp
	preparation/gather_sorted_splats.comp
	preparation/gather_tile_entry_splats.comp
	preparation/generate_tile_entries.comp
	preparation/project_gaussians.comp
	preparation/radix_histogram.comp
	preparation/radix_scatter.comp
	preparation/scan_blocks.comp
	preparation/scan_reduce_blocks.comp
	training/densify/accumulate_densify_gradients.comp
	training/densify/accumulate_removal_costs.comp
	training/densify/calculate_smoothing_variances.comp
	training/densify/densify_decide.comp
	training/densify/densify_opacity_reset.comp
	training/densify/densify_scan.comp
	training/densify/densify_write.comp
	training/densify/score_structure.comp
	training/densify/structure_field.comp
	training/optimization/gaussian_adam_step.comp
	training/optimization/photometric_loss_moments_and_ssim_terms.comp
	training/optimization/photometric_loss_smoothed_gradient.comp
	training/optimization/photometric_loss_weight_from_codes.comp
	training/optimization/photometric_loss_weighted_gradient.comp
	training/optimization/photometric_target_from_codes.comp
	training/raster/accumulate_splat_screen_gradients_in_band.comp
	training/raster/calculate_splat_backward_checkpoints.comp
	training/raster/calculate_splat_parameter_gradients.comp
	training/raster/composite_splat_contributions.comp
	training/raster/composite_splats_per_tile_rows.comp
	training/raster/composite_splats_with_backward_checkpoints.comp
	training/raster/compute_splat_tile_entry_gradients_and_removal_costs_per_chunk_subgroup.comp
	training/raster/compute_splat_tile_entry_gradients_per_chunk_subgroup.comp
	training/raster/count_backward_chunks.comp
	training/raster/scatter_sorted_slots.comp)
set(kSplatShaderSpirvIncludes)
foreach(kSplatShader ${kSplatShaders})
	string(REPLACE "." "_" kSplatShaderStem "${kSplatShader}")
	set(kSplatShaderSpirv "${kGeneratedIncludeDir}/infrastructure/splat/shaders/${kSplatShaderStem}_spirv.inc")
	AddVulkanShader(
		shader              "${kSplatShaderRoot}/${kSplatShader}"
		spirv_include       "${kSplatShaderSpirv}"
		include_directory   "${kSplatShaderRoot}"
		depends             ${kSplatShaderIncludes}
	)
	list(APPEND kSplatShaderSpirvIncludes "${kSplatShaderSpirv}")
endforeach()
add_custom_target(phase_splat_shaders DEPENDS ${kSplatShaderSpirvIncludes})
add_dependencies(${kLibraryName} phase_splat_shaders)
