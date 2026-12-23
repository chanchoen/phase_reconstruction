include(util/external_project_manager)

PhaseBuildExternalProject(
    external_name    tiny_ply
    git_repository   "https://github.com/ddiakopoulos/tinyply.git"
    git_tag          2.3.4
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/tiny_ply_src/source"
)
