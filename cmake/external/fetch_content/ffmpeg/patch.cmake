# Patch step of ffmpeg.cmake (cmake -DkFfmpegRecipeDir=<dir> -DkFfmpegPatchHash=<hash> -P patch.cmake),
# run once in the fresh release source: adds the overlay CMakeLists.txt, build_ffmpeg.sh,
# build_make.sh and build_nasm.sh. FFmpeg's own files are not changed. kFfmpegPatchHash (of the five
# recipe files) is only part of the pin.
foreach(kFile CMakeLists.txt build_ffmpeg.sh build_make.sh build_nasm.sh)
    if(EXISTS "${kFile}" AND kFile STREQUAL "CMakeLists.txt")
        message(FATAL_ERROR "FFmpeg patch : the source has a CMakeLists.txt of its own now; review the overlay")
    endif()
    configure_file("${kFfmpegRecipeDir}/${kFile}" "${kFile}" COPYONLY)
endforeach()
