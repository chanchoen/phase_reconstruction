include(util/external_project_manager)

# Header-only; the engine includes it directly (no CMake package).
PhaseBuildExternalProject(
    external_name    eigen
    git_repository   "https://gitlab.com/libeigen/eigen.git"
    git_tag          3.4.0
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/eigen_src"
)

list(APPEND project_external_source_includes "${kProjectExternalRoot}/eigen_src")
