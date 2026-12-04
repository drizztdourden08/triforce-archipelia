#!/usr/bin/env bash
# The "Native F2I immediate lowering" job's fixture (tests/f2i_immediate), built and run on the tree $1 with the SPIR-V
# headers $2, outputs under $3. The workflow runs it on our tree and on upstream's merge-base.
set -euo pipefail
root=$1 headers=$2 out=$3
export CC=clang CXX=clang++
cmake -S "$root/tests/f2i_immediate" -B "$out/f2i" -DREPO_ROOT="$root" -DSPIRV_HEADERS_ROOT="$headers"
cmake --build "$out/f2i" --parallel 2
"$out/f2i/f2i_immediate" "$out/f2i/modules"
for module in "$out"/f2i/modules/*.spv; do
  spirv-val --target-env vulkan1.3 --uniform-buffer-standard-layout "$module"
done
