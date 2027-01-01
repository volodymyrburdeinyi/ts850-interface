# shellcheck shell=sh disable=SC2034 # every variable is read by the sourcing script
# Sourced by fetch.sh, build_wdsp.sh, build_nr_wasm.sh, ft8/build_ft8.sh and
# web-modules/ft8/build_ft8_module.sh.
# Upstream sources are not vendored;
# these commits are the corresponding source of any .wasm built from here.
WDSP_REPO=https://github.com/TAPR/OpenHPSDR-wdsp.git
WDSP_COMMIT=92e842f90aa903f56f48a5df9a9375cdb1db7c38
WDSP_SUBDIR="wdsp 1.29/Source"
KISSFFT_REPO=https://github.com/mborgerding/kissfft.git
KISSFFT_COMMIT=de93ec32a1bed6360d6c37a71bea4d984394bb42
FT8_REPO=https://github.com/kgoba/ft8_lib.git
FT8_COMMIT=9fec6ca39886edbf96f4f5e71edc76da5074e871
# Only for the libspecbleach 0.1.7 copy Thetis bundles (NR4); the rest of the repository is not fetched.
THETIS_REPO=https://github.com/ramdor/Thetis.git
THETIS_COMMIT=852bf0ef0b4f3886a13fc2846489aee16f361872
THETIS_SPECBLEACH_SUBDIR="Project Files/lib/NR_Algorithms_x64/src/libspecbleach"
# RNNoise v0.1.1 (NR3); its weights are in src/rnn_data.c, so nothing else is downloaded.
RNNOISE_REPO=https://github.com/xiph/rnnoise.git
RNNOISE_COMMIT=6cbfd53eb348a8d394e0757b4025c6ded34eb2b6
# FT8/FT4 page module; only src/ftx and LICENSE are fetched.
FTX_REPO=https://github.com/OK1BR/ftx-for-linux.git
FTX_COMMIT=90e0c67f000776c3b79497f840a4c965b0c350a8
