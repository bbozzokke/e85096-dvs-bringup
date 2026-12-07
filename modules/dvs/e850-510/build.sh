#!/bin/bash
# LAB04: build dvs.ko (../src/main.c, unchanged source) and dvs-e850-board.ko out of tree against
# the vendor 5.10 build of docs/E85096-LINUX510-BOOT.md (kernel tree K, output O).
#   bash modules/dvs/e850-510/build.sh [K] [O]    -> O/ext-dvs/{dvs.ko,dvs-e850-board.ko}
# The 5.10 kbuild has no MO=, so the sources are copied into the external module directory.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
K=${1:-$HOME/e850-510/kernel}
O=${2:-$HOME/e850-510/out}
EXT=$O/ext-dvs
rm -rf "$EXT" && mkdir -p "$EXT"
cp "$HERE/../src/main.c" "$HERE/dvs-e850-board.c" "$EXT/"
printf 'obj-m := dvs.o dvs-e850-board.o\ndvs-y := main.o\n' > "$EXT/Kbuild"
export PATH=/usr/lib/llvm-14/bin:$PATH
make -C "$K" O="$O" ARCH=arm64 LLVM=1 LLVM_IAS=1 CROSS_COMPILE=aarch64-linux-gnu- \
     TARGET_SOC=s5e3830 KCFLAGS=-D__ANDROID_COMMON_KERNEL__ M="$EXT" W=1 modules
for m in dvs dvs-e850-board; do
    file "$EXT/$m.ko"; modinfo -F vermagic "$EXT/$m.ko"; sha256sum "$EXT/$m.ko"
done
