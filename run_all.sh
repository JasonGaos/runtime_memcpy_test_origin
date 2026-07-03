#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

tests=(
    "1_h2d_sync_memory_copy"
    "2_h2d_async_memory_copy"
    "3_d2h_sync_memory_copy"
    "4_d2h_async_memory_copy"
)

for test_dir in "${tests[@]}"; do
    echo "[INFO] Running ${test_dir}"
    bash "${SCRIPT_DIR}/${test_dir}/run.sh"
done

echo "[SUCCESS] All original-style full-buffer memory copy tests passed"
