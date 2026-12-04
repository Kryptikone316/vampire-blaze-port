#!/bin/bash
# ./build.sh                  PC build (build-host/)
# ./build.sh sf3500           handheld build with the development aids (build-sf3500/): log trace, hit log, state dump
# ./build.sh sf3500 release   handheld build for giving out (build-sf3500-release/): without them
# ./build.sh release          PC build without them (build-host-release/)
# The toolchain is the one of the HCL port (Buildroot, Codescape MIPS).
set -e
cd "$(dirname "$0")"
TARGET=host; REL=OFF; SUFFIX=
for a in "$@"; do
	case $a in
		sf3500) TARGET=sf3500 ;;
		release) REL=ON; SUFFIX=-release ;;
		*) echo "usage: ./build.sh [sf3500] [release]" >&2; exit 2 ;;
	esac
done
if [ "$TARGET" = sf3500 ]; then
	# SF3500_TC = the "host" folder of the Buildroot (Codescape MIPS) toolchain
	export SF3500_TC=${SF3500_TC:-$HOME/handhelds/sf3000-work/buildroot/output/host}
	TF=$PWD/cmake/sf3500-toolchain.cmake
	B=build-sf3500$SUFFIX
	cmake -S . -B $B -DSF3500=ON -DVB_RELEASE=$REL -DCMAKE_TOOLCHAIN_FILE="$TF" >/dev/null
	cmake --build $B -j"$(nproc)"
	for p in vampireblaze; do "$SF3500_TC/bin/mips-mti-linux-gnu-strip" -o $B/$p.mipsel $B/$p; done
else
	B=build-host$SUFFIX
	cmake -S . -B $B -DVB_RELEASE=$REL >/dev/null
	cmake --build $B -j"$(nproc)"
fi
