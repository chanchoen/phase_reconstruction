include(util/external_project_manager)

# LZ4 (BSD-2-Clause, lib/): block decompression of trajectory files. lz4.c is compiled into the
# phase_third_party library (project_external_sources).
PhaseBuildExternalProject(
    external_name    lz4
    git_repository   "https://github.com/lz4/lz4.git"
    git_tag          v1.10.0
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/lz4_src/lib"
)

set(project_external_sources
    ${project_external_sources}
    "${kProjectExternalRoot}/lz4_src/lib/lz4.c"
)

# The include directory the phase_third_party library compiles it with.
set(project_external_source_includes
    ${project_external_source_includes}
    "${kProjectExternalRoot}/lz4_src/lib"
)
