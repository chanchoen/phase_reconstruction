# Overlay build of KosmicKrisp (copied into the Mesa release source by kosmickrisp/patch.cmake; Mesa
# builds with Meson). The build step runs Meson in a work directory beside this build with the
# options PHASE_MESA_OPTIONS of cmake/external/fetch_content/kosmickrisp.cmake and a native file
# that fixes every tool: this build's C, C++ and Objective-C compiler (Mesa's Metal bridge), ar and
# strip, CMAKE_OSX_SYSROOT and CMAKE_OSX_DEPLOYMENT_TARGET, the uv environment's Python (Meson,
# Mako, PyYAML, packaging, pkgconf), the LLVM release's llvm-config and the pkg-config path of the
# static SPIRV-Tools and SPIRV-LLVM-Translator, so nothing comes from the shell's PATH or a package
# manager. llvm-config runs through a wrapper written here that replaces the zstd library the LLVM
# archive names by its build machine's path with PHASE_MESA_ZSTD_LIBRARY. The link arguments search
# the SDK's usr/lib and usr/lib/system first: the archive's lib/ holds a libc++ and a libunwind of
# its own (the LLVM libraries ask for libunwind), which would otherwise stand in for the system's. File names compiled into the driver are relative to PHASE_MESA_TRIM_PREFIX. The install
# step copies libvulkan_kosmickrisp.dylib (install name @rpath/libvulkan_kosmickrisp.dylib) and
# Mesa's license files (share/mesa/).
cmake_minimum_required(VERSION 3.25)
project(PhaseKosmicKrisp LANGUAGES C CXX)

set(PHASE_MESA_PYTHON "" CACHE FILEPATH "Python with Meson, Mako, PyYAML, packaging and pkgconf")
set(PHASE_MESA_LLVM_CONFIG "" CACHE FILEPATH "llvm-config of the LLVM release")
set(PHASE_MESA_ZSTD_LIBRARY "" CACHE FILEPATH "static zstd the LLVM libraries link")
set(PHASE_MESA_PKG_CONFIG_PATH "" CACHE STRING "pkg-config path of SPIRV-Tools and SPIRV-LLVM-Translator")
set(PHASE_MESA_TRIM_PREFIX "" CACHE PATH "path prefix removed from the compiled file names")
set(PHASE_MESA_OPTIONS "" CACHE STRING "Meson options (the driver selection)")

foreach(kRequired "${PHASE_MESA_PYTHON}" "${PHASE_MESA_LLVM_CONFIG}" "${PHASE_MESA_ZSTD_LIBRARY}")
    if(NOT EXISTS "${kRequired}")
        message(FATAL_ERROR "KosmicKrisp : ${kRequired} not found")
    endif()
endforeach()

set(kWork "${CMAKE_CURRENT_BINARY_DIR}/mesa_work")
set(kNativeFile "${CMAKE_CURRENT_BINARY_DIR}/phase_native.ini")
set(kDriver "${kWork}/src/kosmickrisp/vulkan/libvulkan_kosmickrisp.dylib")
set(kLlvmConfig "${CMAKE_CURRENT_BINARY_DIR}/llvm-config")

file(WRITE "${kLlvmConfig}"
    "#!/bin/sh\n"
    "set -o pipefail\n"
    "\"${PHASE_MESA_LLVM_CONFIG}\" \"$@\" | sed -e 's|[^ ]*/libzstd[.]a|${PHASE_MESA_ZSTD_LIBRARY}|g'\n")
file(CHMOD "${kLlvmConfig}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
     WORLD_READ WORLD_EXECUTE)

function(MesonList out_text)
    set(kText "")
    foreach(kItem ${ARGN})
        if(kText)
            string(APPEND kText ", ")
        endif()
        string(APPEND kText "'${kItem}'")
    endforeach()
    set(${out_text} "[${kText}]" PARENT_SCOPE)
endfunction()

set(kTargetFlags -isysroot "${CMAKE_OSX_SYSROOT}")
if(CMAKE_OSX_DEPLOYMENT_TARGET)
    list(APPEND kTargetFlags "-mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()
foreach(kArchitecture ${CMAKE_OSX_ARCHITECTURES})
    list(APPEND kTargetFlags -arch ${kArchitecture})
endforeach()
set(kCompileFlags ${kTargetFlags})
if(PHASE_MESA_TRIM_PREFIX)
    list(APPEND kCompileFlags "-ffile-prefix-map=${PHASE_MESA_TRIM_PREFIX}/=")
endif()
MesonList(kCompileList ${kCompileFlags})
MesonList(kLinkList ${kTargetFlags} "-L${CMAKE_OSX_SYSROOT}/usr/lib" "-L${CMAKE_OSX_SYSROOT}/usr/lib/system")
string(REPLACE ":" ";" kPkgConfigPath "${PHASE_MESA_PKG_CONFIG_PATH}")
MesonList(kPkgConfigList ${kPkgConfigPath})
MesonList(kPkgConfigCommand "${PHASE_MESA_PYTHON}" -m pkgconf)

file(WRITE "${kNativeFile}"
    "[binaries]\n"
    "c = '${CMAKE_C_COMPILER}'\n"
    "cpp = '${CMAKE_CXX_COMPILER}'\n"
    "objc = '${CMAKE_C_COMPILER}'\n"
    "ar = '${CMAKE_AR}'\n"
    "strip = '${CMAKE_STRIP}'\n"
    "python = '${PHASE_MESA_PYTHON}'\n"
    "python3 = '${PHASE_MESA_PYTHON}'\n"
    "llvm-config = '${kLlvmConfig}'\n"
    "pkg-config = ${kPkgConfigCommand}\n"
    "\n"
    "[built-in options]\n"
    "c_args = ${kCompileList}\n"
    "cpp_args = ${kCompileList}\n"
    "objc_args = ${kCompileList}\n"
    "c_link_args = ${kLinkList}\n"
    "cpp_link_args = ${kLinkList}\n"
    "objc_link_args = ${kLinkList}\n"
    "pkg_config_path = ${kPkgConfigList}\n")

set(kMeson "${PHASE_MESA_PYTHON}" -m mesonbuild.mesonmain)
add_custom_command(
    OUTPUT  "${kDriver}"
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${kWork}"
    COMMAND ${CMAKE_COMMAND} -E env "NINJA=${CMAKE_MAKE_PROGRAM}"
            ${kMeson} setup "${kWork}" "${CMAKE_CURRENT_SOURCE_DIR}" --native-file "${kNativeFile}"
            ${PHASE_MESA_OPTIONS}
    COMMAND ${CMAKE_COMMAND} -E env "NINJA=${CMAKE_MAKE_PROGRAM}"
            ${kMeson} compile -C "${kWork}"
    DEPENDS "${kNativeFile}"
    COMMENT "KosmicKrisp : meson setup and compile"
    VERBATIM
)
add_custom_target(phase_kosmickrisp ALL DEPENDS "${kDriver}")

install(FILES "${kDriver}" DESTINATION lib)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/license.rst" DESTINATION share/mesa)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/licenses/" DESTINATION share/mesa/licenses)
