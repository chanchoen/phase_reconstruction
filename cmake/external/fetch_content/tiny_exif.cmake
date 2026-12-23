include(util/external_project_manager)

# TinyEXIF (BSD-2-Clause): EXIF orientation and camera tags of images. Without XMP, so it needs no
# XML library (TINYEXIF_NO_XMP_SUPPORT). TinyEXIF.cpp is compiled into phase_third_party.
PhaseBuildExternalProject(
    external_name    tiny_exif
    git_repository   "https://github.com/cdcseacave/TinyEXIF.git"
    git_tag          1.0.3
    source_only
)

set(project_external_includes
    ${project_external_includes}
    "${kProjectExternalRoot}/tiny_exif_src"
)

set(project_external_definitions
    ${project_external_definitions}
    TINYEXIF_NO_XMP_SUPPORT
)

set(project_external_sources
    ${project_external_sources}
    "${kProjectExternalRoot}/tiny_exif_src/TinyEXIF.cpp"
)

# The include directory and definition the phase_third_party library compiles it with.
set(project_external_source_includes
    ${project_external_source_includes}
    "${kProjectExternalRoot}/tiny_exif_src"
)
set(project_external_source_definitions
    ${project_external_source_definitions}
    TINYEXIF_NO_XMP_SUPPORT
)
