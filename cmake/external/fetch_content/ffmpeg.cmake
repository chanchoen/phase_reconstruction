include(util/external_project_manager)

# FFmpeg 8.1.3 (LGPL-2.1-or-later): the demuxers and decoders behind the Video input node
# (src/infrastructure/video, through wrapped_external/ffmpeg_include.h). Built from the release
# source as shared libraries (avformat, avcodec, swscale, avutil) that the engine links: LGPL 2.1
# lets a closed program use the libraries when a user can replace them, which separate shared
# libraries allow and static linking would not. Their complete corresponding source is the release
# tarball plus the configure line in <install>/share/ffmpeg/phase_build.txt; scripts/package.py
# bundles the libraries and license files, and the release uploads the tarball beside the installer
# (scripts/release/).
#
# The feature selection (kFfmpegFeatures, passed as a list argument of the overlay build, so a change
# rebuilds):
#   everything off first (--disable-everything), no programs, no auto-detected system library or
#   hardware acceleration, no network, no libavdevice / libavfilter / libswresample, no external
#   library at all; no --enable-gpl / --enable-version3 / --enable-nonfree (build_ffmpeg.sh fails
#   unless configure reports "LGPL version 2.1 or later");
#   containers  MP4 / MOV / M4V (mov), MKV / WebM (matroska), AVI, MPEG-TS;
#   decoders    H.264, HEVC, VP8, VP9, MPEG-4 Part 2, MPEG-2, Motion JPEG, ProRes (software);
#   scaling and pixel conversion by libswscale. Frame selection, rotation and the JPEG / PNG files
#   are the engine's own (video_frame_extractor_with_ffmpeg.cc, core/geometry, core/io/image).
# AV1 is left out: FFmpeg's own AV1 decoder needs hardware acceleration, and dav1d is one more library.
#
# Windows build tools (nothing of them is bundled): MSYS2 2026-09-27 base with GNU make, diffutils and
# NASM from the MSYS2 repository, pinned by URL and SHA-256 (ffmpeg/CMakeLists.txt runs configure in
# that shell with --toolchain=msvc). macOS / Linux build tools (likewise not bundled): GNU make 4.4.1,
# the same version, from the GNU release source pinned by URL and SHA-256, built with this build's
# compiler and SDK before FFmpeg (ffmpeg/build_make.sh); the shell, diff and cmp are the OS's. x86_64
# also needs NASM: 2.16.03, the same version, from the NASM release source, pinned and built the same
# way (ffmpeg/build_nasm.sh); arm64 needs none. One Release build serves every engine configuration
# (C ABI).
enable_language(C)

set(PHASE_FFMPEG_VERSION 8.1.3)
set(kFfmpegUrl  "https://ffmpeg.org/releases/ffmpeg-${PHASE_FFMPEG_VERSION}.tar.xz")
set(kFfmpegHash 7138d28c96d9d3e3af4ee3d8cad72741f8ffb40da90c1112235dea3ecd3178a3)
set(kFfmpegRecipeDir "${CMAKE_CURRENT_LIST_DIR}/ffmpeg")
set(kFfmpegRoot "${kProjectExternalRoot}/ffmpeg_install/Release")
get_filename_component(kFfmpegTrimPrefix "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)

set(kFfmpegFeatures
    --disable-everything --disable-autodetect --disable-network --disable-doc --disable-debug
    --disable-programs --disable-avdevice --disable-avfilter --disable-swresample
    --enable-shared --disable-static
    --enable-protocol=file
    --enable-demuxer=mov,matroska,avi,mpegts
    --enable-decoder=h264,hevc,vp8,vp9,mpeg4,mpeg2video,mjpeg,prores
    --enable-parser=h264,hevc,vp8,vp9,mpeg4video,mpegvideo,mjpeg
)
list(JOIN kFfmpegFeatures "|" kFfmpegFeatureList)

set(kFfmpegToolArgs)
if(kPlatform STREQUAL "windows")
    set(kFfmpegMsys2 "${kProjectExternalRoot}/ffmpeg_msys2_src")
    PhaseDownloadBinaryPackage(
        external_name   ffmpeg_msys2
        url             "https://repo.msys2.org/distrib/x86_64/msys2-base-x86_64-20260927.tar.zst"
        url_hash        8a2095647afbf799d113d0cae35f7544589d059819042635504e75bd2179bd02
    )
    set(kFfmpegMsys2Packages
        "make-4.4.1-3|af0bdba17f06fe037f0194069adaa31a8fe45f1a11381501896aea1fae37bd5d"
        "diffutils-3.12-1|7902c8ce3d4dd69a0f5e98dc9d5c83c17b23314ba486169db57ef6e2835ce3b6"
        "nasm-2.16.03-1|e5f54d79b94c0290579c20d092603dc97289887ba1c281ac0af88626bfbf1cab")
    foreach(kPackage ${kFfmpegMsys2Packages})
        string(REPLACE "|" ";" kPackage "${kPackage}")
        list(GET kPackage 0 kPackageName)
        list(GET kPackage 1 kPackageHash)
        string(REGEX REPLACE "-[0-9].*$" "" kPackageId "${kPackageName}")
        PhaseDownloadBinaryPackage(
            external_name   ffmpeg_msys2_${kPackageId}
            url             "https://repo.msys2.org/msys/x86_64/${kPackageName}-x86_64.pkg.tar.zst"
            url_hash        ${kPackageHash}
        )
        set(kPackageStamp "${kFfmpegMsys2}/.phase_${kPackageName}")
        if(NOT EXISTS "${kPackageStamp}")
            file(COPY "${kProjectExternalRoot}/ffmpeg_msys2_${kPackageId}_src/usr" DESTINATION "${kFfmpegMsys2}")
            file(WRITE "${kPackageStamp}" "${kPackageName}")
        endif()
    endforeach()
    set(kFfmpegToolArgs "-DPHASE_FFMPEG_MSYS2=${kFfmpegMsys2}")
else()
    PhaseDownloadBinaryPackage(
        external_name   ffmpeg_make
        url             "https://ftp.gnu.org/gnu/make/make-4.4.1.tar.gz"
        url_hash        dd16fb1d67bfab79a72f5e8390735c49e3e8e70b4945a15ab1f81ddb78658fb3
    )
    set(kFfmpegToolArgs "-DPHASE_FFMPEG_MAKE_SOURCE=${kProjectExternalRoot}/ffmpeg_make_src")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
        PhaseDownloadBinaryPackage(
            external_name   ffmpeg_nasm
            url             "https://www.nasm.us/pub/nasm/releasebuilds/2.16.03/nasm-2.16.03.tar.xz"
            url_hash        1412a1c760bbd05db026b6c0d1657affd6631cd0a63cddb6f73cc6d4aa616148
        )
        list(APPEND kFfmpegToolArgs "-DPHASE_FFMPEG_NASM_SOURCE=${kProjectExternalRoot}/ffmpeg_nasm_src")
    endif()
endif()

file(SHA256 "${kFfmpegRecipeDir}/patch.cmake" kFfmpegPatchHash)
foreach(kFile CMakeLists.txt build_ffmpeg.sh build_make.sh build_nasm.sh)
    file(SHA256 "${kFfmpegRecipeDir}/${kFile}" kFileHash)
    string(APPEND kFfmpegPatchHash "-${kFileHash}")
endforeach()

PhaseBuildExternalProject(
    external_name          ffmpeg
    url                    "${kFfmpegUrl}"
    url_hash               ${kFfmpegHash}
    patch_command          "${CMAKE_COMMAND}" "-DkFfmpegRecipeDir=${kFfmpegRecipeDir}"
                           "-DkFfmpegPatchHash=${kFfmpegPatchHash}" -P "${kFfmpegRecipeDir}/patch.cmake"
    configs                Release
    cmake_configure_args   "-DPHASE_FFMPEG_TRIM_PREFIX=${kFfmpegTrimPrefix}"
                           ${kFfmpegToolArgs}
    list_cmake_args        "PHASE_FFMPEG_CONFIGURE_ARGS=${kFfmpegFeatureList}"
)

file(WRITE "${kFfmpegRoot}/share/ffmpeg/phase_source.json"
     "{\"version\": \"${PHASE_FFMPEG_VERSION}\", \"url\": \"${kFfmpegUrl}\", \"sha256\": \"${kFfmpegHash}\"}\n")
set(PHASE_FFMPEG_INSTALL_DIR "${kFfmpegRoot}" CACHE INTERNAL "FFmpeg libraries built by ffmpeg.cmake")
message(STATUS "FFmpeg : ${PHASE_FFMPEG_VERSION} (LGPL 2.1 shared libraries, ${kFfmpegRoot})")

set(kFfmpegLibraries avformat avcodec swscale avutil)
set(kFfmpegLinkLibraries)
set(kFfmpegRuntimeFiles)
foreach(kLibrary ${kFfmpegLibraries})
    if(kPlatform STREQUAL "windows")
        list(APPEND kFfmpegLinkLibraries "${kFfmpegRoot}/lib/${kLibrary}.lib")
    else()
        list(APPEND kFfmpegLinkLibraries "${kFfmpegRoot}/lib/lib${kLibrary}${CMAKE_SHARED_LIBRARY_SUFFIX}")
    endif()
endforeach()
if(kPlatform STREQUAL "windows")
    file(GLOB kFfmpegRuntimeFiles "${kFfmpegRoot}/bin/*.dll")
elseif(APPLE)
    file(GLOB kFfmpegRuntimeFiles "${kFfmpegRoot}/lib/lib*.dylib")
else()
    # Only the names the programs record (libavutil.so.60), not their full versions.
    file(GLOB kFfmpegRuntimeFiles "${kFfmpegRoot}/lib/lib*.so.*")
    list(FILTER kFfmpegRuntimeFiles INCLUDE REGEX "[.]so[.][0-9]+$")
endif()

set(project_external_includes
    ${project_external_includes}
    "${kFfmpegRoot}/include"
)

set(project_external_binaries
    ${project_external_binaries}
    ${kFfmpegLinkLibraries}
)

set(project_external_runtime_files
    ${project_external_runtime_files}
    ${kFfmpegRuntimeFiles}
)
