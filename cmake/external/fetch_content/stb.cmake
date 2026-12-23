include(util/external_project_manager)

# stb has no release tags: pinned to a commit archive (stb_image.h, stb_image_write.h).
PhaseBuildExternalProject(
    external_name    stb
    url              "https://github.com/nothings/stb/archive/2c980bb59875b0d32144a71867fbdebb2f77cd20.tar.gz"
    url_hash         9a955b1b49a4410088a2e0ee2a9c057c3c907d0c1d75454144cb980aca0ba515
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/stb_src"
)
