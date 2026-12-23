#!/bin/sh
# Builds the pinned NASM that assembles FFmpeg's x86_64 kernels outside Windows (the counterpart of
# the MSYS2 nasm on Windows), for the overlay CMakeLists.txt of
# cmake/external/fetch_content/ffmpeg.cmake:
#   build_nasm.sh <NASM source> <work dir> <make> <jobs>
# CC, AR, RANLIB, CFLAGS and LDFLAGS arrive in the environment (the toolchain every external gets).
# The binary is <work dir>/nasm. It is a build tool only: nothing of it is bundled.
set -eu

source_dir=$1
work_dir=$2
make=$3
jobs=$4
: "${work_dir:?}"

rm -rf "$work_dir"
mkdir -p "$work_dir"
cd "$work_dir"

# NASM's makefile does not create the object folders of a build outside its source. -p keeps the file
# times: a makefile input newer than configure would run autoconf.
cp -Rp "$source_dir/." .
./configure
"$make" -j"$jobs" nasm
./nasm -v
