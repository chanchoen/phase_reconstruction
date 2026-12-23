#ifndef WRAPPED_EXTERNAL_SPATIAL_HASH_INCLUDE_H_
#define WRAPPED_EXTERNAL_SPATIAL_HASH_INCLUDE_H_

// Spatial-Hash (MIT-SPARK) only. The private engine reaches these headers through its Hydra
// wrapper; this repository builds Spatial-Hash alone (cmake/external/fetch_content/spatial_hash.cmake).

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wall"
#pragma clang diagnostic ignored "-Wextra"
#pragma clang diagnostic ignored "-Wpedantic"
#pragma clang diagnostic ignored "-Wshadow"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wpedantic"
#pragma GCC diagnostic ignored "-Wshadow"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4100 4127 4244 4267 4456 4457 4458 4702 4819)
#endif

#include <spatial_hash/grid.h>
#include <spatial_hash/hash.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif  // WRAPPED_EXTERNAL_SPATIAL_HASH_INCLUDE_H_
