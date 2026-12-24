#!/usr/bin/env bash
# Run from a fresh build directory containing both source archives.
# Linux x86_64, MinGW-w64 GCC 14.2 win32, NASM, make, pkg-config.
set -eu
prefix="$PWD/encoder"
jobs=${JOBS:-6}
tar xf ffmpeg-9.0.2.tar.xz
mkdir -p x264
tar -xzf x264-stable.tar.gz --strip-components=1 -C x264
(
 cd x264
 ./configure --host=x86_64-w64-mingw32 --cross-prefix=x86_64-w64-mingw32- \
    --prefix="$prefix" --enable-static --disable-cli --disable-opencl --bit-depth=8 --chroma-format=420
 make -j"$jobs"
 make install
)
cd ffmpeg-9.0.2
export PKG_CONFIG_LIBDIR="$prefix/lib/pkgconfig"
./configure --enable-cross-compile --arch=x86_64 --target-os=mingw32 --cross-prefix=x86_64-w64-mingw32- \
 --pkg-config=pkg-config --pkg-config-flags=--static --disable-autodetect --disable-network \
 --disable-everything --disable-ffplay --disable-ffprobe --disable-doc --disable-debug \
 --disable-avdevice --enable-ffmpeg --enable-gpl --enable-libx264 --enable-w32threads \
 --enable-protocol=file,pipe --enable-demuxer=avi --enable-muxer=mp4 \
 --enable-decoder=rawvideo,pcm_s16le --enable-encoder=libx264,aac \
 --enable-filter=scale,setsar,format,aformat,aresample,anull,null,trim,atrim,fps \
 --enable-swscale --enable-swresample --enable-static --disable-shared
make -j"$jobs" ffmpeg.exe
cp ffmpeg.exe ../ffmpeg.exe
