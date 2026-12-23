include(util/external_project_manager)

# Spatial-Hash (BSD-3-Clause, MIT-SPARK): the voxel index grid and hash containers of the depth
# point selection (src/core/geometry/sampling/*_with_voxel_hash.cc). Its headers check arguments
# through glog (glog.cmake). Its few sources are compiled into the phase_third_party library.
PhaseBuildExternalProject(
    external_name    spatial_hash
    git_repository   "https://github.com/MIT-SPARK/Spatial-Hash.git"
    git_tag          8045892f34978d78870d806a50f8e5aefdbe52fc
    source_only
)

set(kSpatialHashRoot "${kProjectExternalRoot}/spatial_hash_src")
set(kSpatialHashSources)
foreach(kName block grid neighbor_utils)
    set(kSource "${kSpatialHashRoot}/src/${kName}.cpp")
    if(NOT EXISTS "${kSource}")
        message(FATAL_ERROR "spatial_hash: expected source ${kSource} is missing; update the pin or "
                            "the source list in cmake/external/fetch_content/spatial_hash.cmake.")
    endif()
    list(APPEND kSpatialHashSources "${kSource}")
endforeach()

set(project_external_includes
    ${project_external_includes}
    "${kSpatialHashRoot}/include"
)

set(project_external_sources
    ${project_external_sources}
    ${kSpatialHashSources}
)

set(project_external_source_includes
    ${project_external_source_includes}
    "${kSpatialHashRoot}/include"
)
