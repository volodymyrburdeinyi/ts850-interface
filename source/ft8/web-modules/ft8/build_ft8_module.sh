#!/bin/sh
# Builds the FT8/FT4 codec the page's digital module loads: ftx-for-linux's
# src/ftx, unmodified, over float KissFFT, with ft8_wasm.c as its interface.
# Fetches the pinned sources (tools/wasm/pins.sh). Outputs in
# tools/wasm/.work/out-ftx/ (not committed): ft8.wasm, the licences of what is
# in it and SOURCE.txt, to be published together.
# From the repo root: web-modules/ft8/build_ft8_module.sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
wasm_dir="$here/../../tools/wasm"
# shellcheck source=../../tools/wasm/pins.sh
. "$wasm_dir/pins.sh"
"$wasm_dir/fetch.sh"
ftx="$wasm_dir/.work/ftx/src/ftx"
kiss="$wasm_dir/.work/kissfft"
out="$wasm_dir/.work/out-ftx"
mkdir -p "$out"
rm -f "$out/ft8.wasm"

srcs=""
for f in hash crc14 pack77 ldpc_tables ldpc fft ft8_sync ft8_demod ft8_a7a8 ft8_decode ft4; do
  srcs="$srcs $ftx/ftx_$f.c"
done

# The decoder keeps large arrays on the stack; depth 3 was measured at 42 MiB
# of memory in all.
# shellcheck disable=SC2086 # the source list is a word list
emcc -O3 -flto -w -Dkiss_fft_scalar=float -I"$here" -I"$kiss" -I"$ftx" $srcs \
  "$here/ft8_wasm.c" "$here/fftwf_kiss.c" "$kiss/kiss_fft.c" "$kiss/kiss_fftr.c" \
  -sSTANDALONE_WASM --no-entry -sFILESYSTEM=0 -sSTACK_SIZE=4MB \
  -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=128MB -o "$out/ft8.wasm"

cp "$wasm_dir/.work/ftx/LICENSE" "$out/ft8-LICENSE-ftx-for-linux.txt"
cat "$kiss/COPYING" "$kiss/LICENSES/BSD-3-Clause" > "$out/ft8-LICENSE-kissfft.txt"
cat > "$out/ft8-SOURCE.txt" <<EOF
ft8.wasm is built from:
  ftx-for-linux (GPL-3.0-or-later), src/ftx unmodified
    ${FTX_REPO%.git} commit $FTX_COMMIT
  KissFFT (BSD-3-Clause)
    ${KISSFFT_REPO%.git} commit $KISSFFT_COMMIT
and from these files, with Emscripten, published in source/ft8 of
  https://github.com/volodymyrburdeinyi/ts850-interface
  web-modules/ft8/ft8_wasm.c, fftwf_kiss.c, fftw3.h   the interface
  web-modules/ft8/build_ft8_module.sh                 the build
  tools/wasm/pins.sh, fetch.sh                        the pinned sources
ft8.module.js, which drives it, is web-modules/ft8/ft8-module.js.
As a whole it is GPL-3.0-or-later.
EOF

printf 'ft8.wasm  raw %8s  gzip %8s\n' "$(wc -c < "$out/ft8.wasm" | tr -d ' ')" "$(gzip -9 -c "$out/ft8.wasm" | wc -c | tr -d ' ')"
