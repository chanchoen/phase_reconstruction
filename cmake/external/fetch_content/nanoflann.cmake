include(util/external_project_manager)

PhaseBuildExternalProject(
    external_name    nanoflann
    git_repository   "https://github.com/jlblancoc/nanoflann.git"
    git_tag          v1.7.1
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/nanoflann_src/include"
)
