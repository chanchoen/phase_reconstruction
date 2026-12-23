include(util/external_project_manager)

PhaseBuildExternalProject(
    external_name    json
    git_repository   "https://github.com/nlohmann/json.git"
    git_tag          v3.12.0
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/json_src/single_include"
)
