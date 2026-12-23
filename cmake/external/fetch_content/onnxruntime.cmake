include(util/download_binary_package)

# The pinned prebuilt runtime of each platform; the platform alone picks it, and with it the
# execution provider. Every package comes from NuGet's v3 flat container (api.nuget.org), whose
# package files are immutable once published:
#   macOS arm64  Microsoft.ML.OnnxRuntime: CPU + CoreML execution providers
#   Linux x64    Microsoft.ML.OnnxRuntime: CPU
#   Windows x64  Windows ML runtime, self-contained (Microsoft.Windows.AI.MachineLearning, the
#                C/C++ form; framework-dependent is not offered for C/C++): onnxruntime.dll with the
#                CPU + DirectML execution providers built in, and DirectML.dll. DirectML is in
#                sustained engineering and new Windows work goes to Windows ML (decision 2026-11-09).
#                Microsoft.Windows.AI.MachineLearning.dll (the execution provider catalog API) is not
#                bundled until a vendor execution provider is fetched through the catalog.
# One ONNX Runtime line on every platform: Windows ML 2.5.96 carries ONNX Runtime 1.28.3 (DirectML
# 1.15.4); macOS and Linux take 1.28.0, the newest 1.28 build Microsoft.ML.OnnxRuntime publishes (the
# 1.28.3 GitHub release archives are no longer downloadable, 2026-11-23), the same version the
# Python export installs there (pyproject.toml). The SAM 3 export is one form everywhere (int8
# weights expanded with int8 Add + Cast + Mul); the CPU and CoreML execution providers load it from
# 1.21 on (measured 2026-11-07: 1.20.1 has no int8 Add kernel). Measured 2026-11-09 on an RTX 4070
# Laptop GPU against the 1.22.0 DirectML NuGet: same detections, mask IoU >= 0.999 on four
# ScanNet++ frames, Embed median 195 vs 192-228 ms, Decode ~30 ms both.
set(kWindowsMlVersion "2.5.96")
set(kNuGetPackages "https://api.nuget.org/v3-flatcontainer")

if(kPlatform STREQUAL "macos" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    set(kOrtVersion "1.28.0")
    set(kOrtRuntimeId "osx-arm64")
    set(kOrtPackageFile "libonnxruntime.dylib")
    # The library's install name, which the engine records.
    set(kOrtLibraryName "libonnxruntime.1.dylib")
elseif(kPlatform STREQUAL "linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    set(kOrtVersion "1.28.0")
    set(kOrtRuntimeId "linux-x64")
    set(kOrtPackageFile "libonnxruntime.so")
    # The library's SONAME, which the engine records.
    set(kOrtLibraryName "libonnxruntime.so.1")
elseif(kPlatform STREQUAL "windows" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    set(kOrtVersion "1.28.3")
else()
    message(FATAL_ERROR "ONNX RUNTIME : no pinned package for ${kPlatform} ${CMAKE_SYSTEM_PROCESSOR}")
endif()

if(kPlatform STREQUAL "windows")
    PhaseDownloadBinaryPackage(
        external_name   windowsml
        url             "${kNuGetPackages}/microsoft.windows.ai.machinelearning/${kWindowsMlVersion}/microsoft.windows.ai.machinelearning.${kWindowsMlVersion}.nupkg"
        url_hash        35d6e84feb4142e8cecaf36704fa3ab0fc8251d892850fb80e8341f7d09653a3
    )
    set(kOnnxRuntimeRoot       "${kProjectExternalRoot}/windowsml_src")
    # include/winml holds the ONNX Runtime C/C++ headers (onnxruntime_cxx_api.h,
    # dml_provider_factory.h) of the bundled runtime.
    set(kOnnxRuntimeIncludeDir "${kOnnxRuntimeRoot}/include/winml")
    set(kOnnxRuntimeLibDir     "${kOnnxRuntimeRoot}/lib/native/x64")
    set(kOnnxRuntimeRuntimeFiles
        "${kOnnxRuntimeRoot}/runtimes/win-x64/native/onnxruntime.dll"
        "${kOnnxRuntimeRoot}/runtimes/win-x64/native/DirectML.dll"
    )
    set(kOrtLibraryName "onnxruntime.lib")
    set(kOrtPackageDescription "Windows ML ${kWindowsMlVersion} (NuGet Microsoft.Windows.AI.MachineLearning, DirectML 1.15.4)")
    # A build tree configured before the switch still holds the separate DirectML package's root.
    unset(PHASE_DIRECTML_ROOT CACHE)
else()
    PhaseDownloadBinaryPackage(
        external_name   onnxruntime
        url             "${kNuGetPackages}/microsoft.ml.onnxruntime/${kOrtVersion}/microsoft.ml.onnxruntime.${kOrtVersion}.nupkg"
        url_hash        769d1d3ea8ab6cd69f737c9dd4d4462aa4ad0ccfa106eaf506efc40d7bead5db
    )
    set(kOnnxRuntimeRoot       "${kProjectExternalRoot}/onnxruntime_src")
    set(kOnnxRuntimeIncludeDir "${kOnnxRuntimeRoot}/build/native/include")
    set(kOnnxRuntimeLibDir     "${kOnnxRuntimeRoot}/runtimes/${kOrtRuntimeId}/native")
    set(kOnnxRuntimeRuntimeFiles)
    # The package names the library plainly; the engine and the loader look for the name the
    # library records, so a link of that name sits beside it.
    if(NOT EXISTS "${kOnnxRuntimeLibDir}/${kOrtLibraryName}")
        file(CREATE_LINK "${kOrtPackageFile}" "${kOnnxRuntimeLibDir}/${kOrtLibraryName}" SYMBOLIC)
    endif()
    if(kPlatform STREQUAL "linux")
        set(kOnnxRuntimeRuntimeFiles "${kOnnxRuntimeLibDir}/${kOrtLibraryName}")
    endif()
    set(kOrtPackageDescription "NuGet Microsoft.ML.OnnxRuntime ${kOrtVersion} (${kOrtRuntimeId})")
endif()
set(kOnnxRuntimeLib "${kOnnxRuntimeLibDir}/${kOrtLibraryName}")

# package.py bundles the runtime and its notices from here.
set(PHASE_ONNXRUNTIME_ROOT "${kOnnxRuntimeRoot}" CACHE INTERNAL "Extracted ONNX Runtime package")
message(STATUS "ONNX RUNTIME : ${kOrtVersion} (${kOrtPackageDescription})")

set(project_external_definitions
    ${project_external_definitions}
    "PHASE_ONNXRUNTIME_VERSION=\"${kOrtVersion}\""
)

set(project_external_includes
    ${project_external_includes}
    "${kOnnxRuntimeIncludeDir}"
)

set(project_external_binaries
    ${project_external_binaries}
    "${kOnnxRuntimeLib}"
)

set(project_external_runtime_files
    ${project_external_runtime_files}
    ${kOnnxRuntimeRuntimeFiles}
)
