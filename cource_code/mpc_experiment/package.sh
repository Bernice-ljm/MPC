#!/usr/bin/env bash
set -euo pipefail

# 在这里修改为你的学号和姓名
STUDENT_ID="3240105697"
STUDENT_NAME="李京蔓"

OUTPUT_FILE="${STUDENT_ID}-${STUDENT_NAME}-代码.zip"

FILES=(
  "src/experiment1/calculation.h"
  "src/experiment2/calculation.h"
  "src/experiment3/garbled_circuit.h"
)

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

for file in "${FILES[@]}"; do
  if [[ ! -f "$file" ]]; then
    echo "错误: 文件不存在 -> $file" >&2
    exit 1
  fi
done

rm -f "$OUTPUT_FILE"
zip -q "$OUTPUT_FILE" "${FILES[@]}"

echo "打包完成: $OUTPUT_FILE"
