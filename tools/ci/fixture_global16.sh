#!/usr/bin/env bash
# The "SPIR-V global narrow load/store lowering" job's fixtures (tests/global_load_16, tests/native_suatom), built and run
# on the tree $1 with the SPIR-V headers $2, outputs under $3. The workflow runs it on our tree and on upstream's merge-base.
set -euo pipefail
root=$1 headers=$2 out=$3
export CC=clang CXX=clang++
cmake -S "$root/tests/global_load_16" -B "$out/global-load-16" -DREPO_ROOT="$root" -DSPIRV_HEADERS_ROOT="$headers"
cmake --build "$out/global-load-16" --parallel 2
"$out/global-load-16/global_load_16_ir" "$out/global-load-16/modules"
RX_VK_FOLLOW_STORES=1 "$out/global-load-16/global_load_16_ir" --cas-loops "$out/global-load-16/modules"
# (--uniform-buffer-standard-layout: the back end's device has uniformBufferStandardLayout, gpu/vk/vk_main.cpp
# creates it with every feature the GPU reports, so constant buffers are u32 arrays of stride 4)
for module in "$out"/global-load-16/modules/*.spv; do
  spirv-val --target-env vulkan1.3 --uniform-buffer-standard-layout "$module"
done
cmake -S "$root/tests/native_suatom" -B "$out/native-suatom" -DREPO_ROOT="$root" -DSPIRV_HEADERS_ROOT="$headers"
cmake --build "$out/native-suatom" --parallel 2
"$out/native-suatom/native_suatom" "$out/native-suatom/modules"
for module in "$out"/native-suatom/modules/*.spv; do
  spirv-val --target-env vulkan1.3 "$module"
done
