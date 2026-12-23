#!/bin/sh
# Builds the pinned GNU make that runs FFmpeg's makefiles outside Windows (the counterpart of the
# MSYS2 make on Windows), for the overlay CMakeLists.txt of cmake/external/fetch_content/ffmpeg.cmake:
#   build_make.sh <make source> <work dir>
# CC, AR, CPPFLAGS (autoconf's preprocessor checks see only these), CFLAGS and LDFLAGS arrive in the environment (the toolchain every external gets). GNU
# make's build.sh compiles it without any make; the binary is <work dir>/make. It is a build tool
# only: nothing of it is bundled.
set -eu

source_dir=$1
work_dir=$2
: "${work_dir:?}"

rm -rf "$work_dir"
mkdir -p "$work_dir"
cd "$work_dir"

"$source_dir/configure" --disable-nls --without-guile --disable-dependency-tracking
sh "$source_dir/build.sh"
./make --version
