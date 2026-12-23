#ifndef INFRASTRUCTURE_PLATFORM_CURRENT_PLATFORM_H_
#define INFRASTRUCTURE_PLATFORM_CURRENT_PLATFORM_H_

#if defined(_WIN32)
#include "infrastructure/platform/windows/bundled_program_path_reader.h"
#include "infrastructure/platform/windows/command_line_argument_reader.h"
#include "infrastructure/platform/windows/engine_directory_reader.h"
#include "infrastructure/platform/windows/environment_path_reader.h"
#include "infrastructure/platform/windows/executable_path_reader.h"
#include "infrastructure/platform/windows/high_performance_adapter_finder.h"
#include "infrastructure/platform/windows/memory_pressure_monitor.h"
#include "infrastructure/platform/windows/peak_memory_reader.h"
#include "infrastructure/platform/windows/process_output_reader.h"
#include "infrastructure/platform/windows/shared_library.h"
#include "infrastructure/platform/windows/system_memory_reader.h"
#include "infrastructure/platform/windows/user_cache_directory_reader.h"
#else
#include "infrastructure/platform/posix/bundled_program_path_reader.h"
#include "infrastructure/platform/posix/command_line_argument_reader.h"
#include "infrastructure/platform/posix/engine_directory_reader.h"
#include "infrastructure/platform/posix/environment_path_reader.h"
#include "infrastructure/platform/posix/executable_path_reader.h"
#include "infrastructure/platform/posix/high_performance_adapter_finder.h"
#include "infrastructure/platform/posix/memory_pressure_monitor.h"
#include "infrastructure/platform/posix/peak_memory_reader.h"
#include "infrastructure/platform/posix/process_output_reader.h"
#include "infrastructure/platform/posix/shared_library.h"
#include "infrastructure/platform/posix/system_memory_reader.h"
#include "infrastructure/platform/posix/user_cache_directory_reader.h"
#endif

#include "infrastructure/platform/process_error_line_consumer.h"
#include "infrastructure/platform/process_output.h"

namespace phase::infrastructure::platform {

#if defined(_WIN32)
namespace current = windows;
#else
namespace current = posix;
#endif

}  // namespace phase::infrastructure::platform

#endif  // INFRASTRUCTURE_PLATFORM_CURRENT_PLATFORM_H_
