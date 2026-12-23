# Overlay build of FFmpeg (copied into the release source by ffmpeg/patch.cmake; FFmpeg has no CMake
# build of its own). The build step runs FFmpeg's configure with PHASE_FFMPEG_CONFIGURE_ARGS - the
# feature selection of cmake/external/fetch_content/ffmpeg.cmake - then make and make install
# into a stage (build_ffmpeg.sh); the install step copies the shared libraries, their import
# libraries and headers, FFmpeg's license files and the record of the configure line
# (share/ffmpeg/phase_build.txt).
#
# Windows: FFmpeg's configure and makefiles need a POSIX shell and GNU make. They run in the MSYS2
# system PHASE_FFMPEG_MSYS2 (the pinned base archive plus make, diffutils and nasm, downloaded by
# ffmpeg.cmake) with --toolchain=msvc, inside the environment of vcvars64.bat of the very compiler
# this build uses (same toolset version). CL carries /d1trimfile so the file names compiled into the
# libraries (__FILE__) are relative to PHASE_FFMPEG_TRIM_PREFIX. Elsewhere: the system shell and the
# pinned GNU make PHASE_FFMPEG_MAKE_SOURCE (downloaded by ffmpeg.cmake, built first by build_make.sh
# and put first on PATH) and, on x86_64, the pinned NASM PHASE_FFMPEG_NASM_SOURCE (build_nasm.sh, on
# PATH likewise), with the toolchain every external gets (external_project_manager.cmake):
# this build's C compiler (also the host compiler), ar, ranlib and strip, and on macOS CMAKE_OSX_SYSROOT,
# CMAKE_OSX_DEPLOYMENT_TARGET and CMAKE_OSX_ARCHITECTURES, so nothing comes from the shell's PATH
# or SDK lookup. CFLAGS (CMAKE_C_FLAGS, with the forwarded -ffile-prefix-map trim) and LDFLAGS go
# through the environment, which keeps the repository path out of FFmpeg's configuration string;
# the libraries' install names are @rpath/<name> on macOS.
cmake_minimum_required(VERSION 3.25)
project(PhaseFfmpeg LANGUAGES C)

set(PHASE_FFMPEG_CONFIGURE_ARGS "" CACHE STRING "FFmpeg configure arguments (the feature selection)")
set(PHASE_FFMPEG_MSYS2 "" CACHE PATH "MSYS2 root (Windows)")
set(PHASE_FFMPEG_MAKE_SOURCE "" CACHE PATH "GNU make source (not Windows)")
set(PHASE_FFMPEG_NASM_SOURCE "" CACHE PATH "NASM source (x86_64, not Windows)")
set(PHASE_FFMPEG_TRIM_PREFIX "" CACHE PATH "path prefix removed from the compiled file names")

set(kWork  "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg_work")
set(kStage "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg_stage")
set(kStagePrefix "${kStage}/usr/local")
set(kScript "${CMAKE_CURRENT_SOURCE_DIR}/build_ffmpeg.sh")
cmake_host_system_information(RESULT kJobs QUERY NUMBER_OF_LOGICAL_CORES)
set(kArguments ${PHASE_FFMPEG_CONFIGURE_ARGS})
file(RELATIVE_PATH kSourceRelative "${kWork}" "${CMAKE_CURRENT_SOURCE_DIR}")

if(WIN32)
    list(APPEND kArguments --toolchain=msvc --arch=x86_64 --target-os=win64)
    string(REGEX MATCH "^(.*)/VC/Tools/MSVC/([0-9.]+)/" kMatched "${CMAKE_C_COMPILER}")
    if(NOT kMatched)
        message(FATAL_ERROR "FFmpeg : cannot locate vcvars64.bat from the compiler ${CMAKE_C_COMPILER}")
    endif()
    set(kVcvars "${CMAKE_MATCH_1}/VC/Auxiliary/Build/vcvars64.bat")
    set(kToolset "${CMAKE_MATCH_2}")
    set(kBash "${PHASE_FFMPEG_MSYS2}/usr/bin/bash.exe")
    foreach(kRequired "${kVcvars}" "${kBash}" "${PHASE_FFMPEG_MSYS2}/usr/bin/make.exe")
        if(NOT EXISTS "${kRequired}")
            message(FATAL_ERROR "FFmpeg : ${kRequired} not found")
        endif()
    endforeach()
    set(kQuoted "")
    foreach(kArgument ${kArguments})
        string(APPEND kQuoted " \"${kArgument}\"")
    endforeach()
    file(TO_NATIVE_PATH "${kVcvars}" kVcvarsNative)
    file(TO_NATIVE_PATH "${PHASE_FFMPEG_MSYS2}/usr/bin" kMsysBinNative)
    file(TO_NATIVE_PATH "${kBash}" kBashNative)
    set(kTrim "")
    if(PHASE_FFMPEG_TRIM_PREFIX)
        set(kTrim "set \"CL=/d1trimfile:${PHASE_FFMPEG_TRIM_PREFIX}/\"\r\n")
    endif()
    set(kRunner "${CMAKE_CURRENT_BINARY_DIR}/build_ffmpeg.bat")
    file(WRITE "${kRunner}"
        "@echo off\r\n"
        "call \"${kVcvarsNative}\" -vcvars_ver=${kToolset} >nul || exit /b 1\r\n"
        "set MSYSTEM=MSYS\r\n"
        "set MSYS2_PATH_TYPE=inherit\r\n"
        "set CHERE_INVOKING=1\r\n"
        "${kTrim}"
        "set \"PATH=${kMsysBinNative};%PATH%\"\r\n"
        "\"${kBashNative}\" \"${kScript}\" \"${kSourceRelative}\" \"${kWork}\" \"${kStage}\" ${kJobs}${kQuoted}\r\n")
    set(kCommand cmd /c "${kRunner}")
else()
    set(kTargetFlags "")
    if(APPLE)
        if(CMAKE_OSX_SYSROOT)
            string(APPEND kTargetFlags " -isysroot ${CMAKE_OSX_SYSROOT}")
        endif()
        if(CMAKE_OSX_DEPLOYMENT_TARGET)
            string(APPEND kTargetFlags " ${CMAKE_C_OSX_DEPLOYMENT_TARGET_FLAG}${CMAKE_OSX_DEPLOYMENT_TARGET}")
        endif()
        foreach(kArchitecture ${CMAKE_OSX_ARCHITECTURES})
            string(APPEND kTargetFlags " -arch ${kArchitecture}")
        endforeach()
    endif()
    string(STRIP "${kTargetFlags}" kTargetFlags)
    string(STRIP "${CMAKE_C_FLAGS} ${kTargetFlags}" kCompileFlags)
    list(APPEND kArguments
        "--cc=${CMAKE_C_COMPILER}"
        "--host-cc=${CMAKE_C_COMPILER}"
        "--ar=${CMAKE_AR}"
        "--ranlib=${CMAKE_RANLIB}"
        "--strip=${CMAKE_STRIP}")
    if(kTargetFlags)
        list(APPEND kArguments "--host-cflags=${kTargetFlags}" "--host-ldflags=${kTargetFlags}")
    endif()
    if(APPLE)
        list(APPEND kArguments "--install-name-dir=@rpath")
    endif()
    if(NOT EXISTS "${PHASE_FFMPEG_MAKE_SOURCE}/configure")
        message(FATAL_ERROR "FFmpeg : the GNU make source ${PHASE_FFMPEG_MAKE_SOURCE} not found")
    endif()
    set(kMakeWork "${CMAKE_CURRENT_BINARY_DIR}/make_work")
    set(kMake "${kMakeWork}/make")
    set(kMakeScript "${CMAKE_CURRENT_SOURCE_DIR}/build_make.sh")
    add_custom_command(
        OUTPUT  "${kMake}"
        COMMAND ${CMAKE_COMMAND} -E env "CC=${CMAKE_C_COMPILER}" "AR=${CMAKE_AR}"
                "CPPFLAGS=${kTargetFlags}" "CFLAGS=${kCompileFlags}" "LDFLAGS=${kTargetFlags}"
                sh "${kMakeScript}" "${PHASE_FFMPEG_MAKE_SOURCE}" "${kMakeWork}"
        DEPENDS "${kMakeScript}"
        COMMENT "FFmpeg : GNU make"
        VERBATIM
    )
    set(kToolPath "${kMakeWork}")
    set(kNasm)
    if(PHASE_FFMPEG_NASM_SOURCE)
        set(kNasmWork "${CMAKE_CURRENT_BINARY_DIR}/nasm_work")
        set(kNasm "${kNasmWork}/nasm")
        set(kNasmScript "${CMAKE_CURRENT_SOURCE_DIR}/build_nasm.sh")
        add_custom_command(
            OUTPUT  "${kNasm}"
            COMMAND ${CMAKE_COMMAND} -E env "CC=${CMAKE_C_COMPILER}" "AR=${CMAKE_AR}"
                    "RANLIB=${CMAKE_RANLIB}" "CFLAGS=${kCompileFlags}" "LDFLAGS=${kTargetFlags}"
                    sh "${kNasmScript}" "${PHASE_FFMPEG_NASM_SOURCE}" "${kNasmWork}" "${kMake}" ${kJobs}
            DEPENDS "${kNasmScript}" "${kMake}"
            COMMENT "FFmpeg : NASM"
            VERBATIM
        )
        string(APPEND kToolPath ":${kNasmWork}")
    endif()
    set(kCommand ${CMAKE_COMMAND} -E env "PATH=${kToolPath}:$ENV{PATH}"
        "CFLAGS=${kCompileFlags}" "LDFLAGS=${kTargetFlags}"
        sh "${kScript}" "${kSourceRelative}" "${kWork}" "${kStage}" ${kJobs} ${kArguments})
endif()

set(kBuilt "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg_built.stamp")
add_custom_command(
    OUTPUT  "${kBuilt}"
    COMMAND ${kCommand}
    COMMAND ${CMAKE_COMMAND} -E touch "${kBuilt}"
    DEPENDS "${kScript}" ${kMake} ${kNasm}
    COMMENT "FFmpeg : configure, make and make install"
    VERBATIM
)
add_custom_target(phase_ffmpeg ALL DEPENDS "${kBuilt}")

install(DIRECTORY "${kStagePrefix}/include/" DESTINATION include)
install(DIRECTORY "${kStagePrefix}/lib/" DESTINATION lib FILES_MATCHING
        PATTERN "*.lib" PATTERN "*.dylib" PATTERN "*.so*" PATTERN "pkgconfig" EXCLUDE)
if(WIN32)
    install(DIRECTORY "${kStagePrefix}/bin/" DESTINATION bin FILES_MATCHING PATTERN "*.dll")
    install(DIRECTORY "${kStagePrefix}/bin/" DESTINATION lib FILES_MATCHING PATTERN "*.lib")
endif()
install(FILES "${kStage}/share/ffmpeg/COPYING.LGPLv2.1" "${kStage}/share/ffmpeg/LICENSE.md"
              "${kStage}/share/ffmpeg/phase_build.txt"
        DESTINATION share/ffmpeg)
