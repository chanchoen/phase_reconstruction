#ifndef WRAPPED_EXTERNAL_TINY_EXIF_INCLUDE_H_
#define WRAPPED_EXTERNAL_TINY_EXIF_INCLUDE_H_

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4127 4244 4251 4267 4996)
#endif

#include <TinyEXIF.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif  // WRAPPED_EXTERNAL_TINY_EXIF_INCLUDE_H_
