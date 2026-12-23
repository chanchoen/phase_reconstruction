#!/bin/sh
# Runs FFmpeg's own build (configure + make + make install) for the overlay CMakeLists.txt of
# cmake/external/fetch_content/ffmpeg.cmake:
#   build_ffmpeg.sh <source, relative to the work dir> <work dir> <stage dir> <jobs> <configure argument>...
# configure gets no --prefix and make install a DESTDIR, so the configuration string the libraries
# keep (avcodec_configuration()) holds no path of this machine; the source path is relative for the
# same reason. On Windows it runs in the pinned MSYS2 shell inside the Visual Studio environment
# (the work and stage paths arrive in Windows form and are converted). The build fails unless FFmpeg
# reports its license as "LGPL version 2.1 or later": the feature selection must never pull a GPL or
# version-3 part in. The stage gets <stage>/usr/local/{bin,lib,include} and share/ffmpeg/ (license
# files and phase_build.txt, the configure line).
set -eu

posix_path() {
    if command -v cygpath >/dev/null 2>&1; then cygpath -u "$1"; else printf '%s\n' "$1"; fi
}

source_dir=$1
work_dir=$(posix_path "$2")
stage_dir=$(posix_path "$3")
jobs=$4
shift 4
: "${work_dir:?}" "${stage_dir:?}"

rm -rf "$work_dir" "$stage_dir"
mkdir -p "$work_dir" "$stage_dir/share/ffmpeg"
cd "$work_dir"

"$source_dir/configure" "$@"

license=$(sed -n 's/^#define FFMPEG_LICENSE "\(.*\)"$/\1/p' config.h)
if [ "$license" != "LGPL version 2.1 or later" ]; then
    echo "FFmpeg configure reports the license '$license', not 'LGPL version 2.1 or later'" >&2
    exit 1
fi

make -j"$jobs"
make install DESTDIR="$stage_dir"

{
    echo "FFmpeg $(cat "$source_dir/RELEASE" 2>/dev/null || echo unknown), license: $license"
    echo "Built by phase_reconstruction (cmake/external/fetch_content/ffmpeg.cmake) from the unmodified"
    echo "release source, in a directory beside it, with:"
    echo "  <source>/configure $*"
    echo "  make"
    echo "  make install DESTDIR=<stage>"
} > "$stage_dir/share/ffmpeg/phase_build.txt"
cp "$source_dir/COPYING.LGPLv2.1" "$source_dir/LICENSE.md" "$stage_dir/share/ffmpeg/"
