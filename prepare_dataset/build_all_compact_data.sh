#!/usr/bin/env bash
set -euo pipefail

# Batch-generate:
# 1) decision_template_v2.json
# 2) compact_model_input_template_v2.json
# 3) decision_from_best.json
# for every benchmark directory containing base_config.json.
#
# Usage:
#   bash train_code/build_all_compact_data.sh
#   bash train_code/build_all_compact_data.sh /abs/path/to/dataset_serialized

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
DATASET_ROOT="${1:-${ROOT_DIR}/dataset_serialized}"

BUILD_TEMPLATE_PY="${SCRIPT_DIR}/build_decision_template.py"
BUILD_COMPACT_PY="${SCRIPT_DIR}/build_compact_model_input.py"
BUILD_DECISION_FROM_BEST_PY="${SCRIPT_DIR}/build_all_decision_from_best.py"

if [[ ! -d "${DATASET_ROOT}" ]]; then
  echo "[error] dataset root not found: ${DATASET_ROOT}" >&2
  exit 1
fi

if [[ ! -f "${BUILD_TEMPLATE_PY}" || ! -f "${BUILD_COMPACT_PY}" || ! -f "${BUILD_DECISION_FROM_BEST_PY}" ]]; then
  echo "[error] required python scripts not found under ${SCRIPT_DIR}" >&2
  exit 1
fi

echo "[info] dataset_root=${DATASET_ROOT}"

count_total=0
count_ok=0
count_fail=0

while IFS= read -r base_cfg; do
  ((count_total+=1))
  bench_dir="$(dirname "${base_cfg}")"
  echo "[${count_total}] ${bench_dir}"

  step_ok=1

  if ! tmpl_out="$(python3 "${BUILD_TEMPLATE_PY}" \
      --base_config "${bench_dir}/base_config.json" \
      --out "${bench_dir}/decision_template_v2.json" 2>&1)"; then
    step_ok=0
    echo "[warn] failed(template): ${bench_dir}" >&2
    echo "${tmpl_out}" >&2
  fi

  if [[ "${step_ok}" -eq 1 ]] && ! compact_out="$(python3 "${BUILD_COMPACT_PY}" \
      --bench_dir "${bench_dir}" \
      --template_name "decision_template_v2.json" \
      --out_name "compact_model_input_template_v2.json" 2>&1)"; then
    step_ok=0
    echo "[warn] failed(compact_input): ${bench_dir}" >&2
    echo "${compact_out}" >&2
  fi

  if [[ "${step_ok}" -eq 1 ]] && ! decision_out="$(python3 "${BUILD_DECISION_FROM_BEST_PY}" \
      --dataset_root "${bench_dir}" 2>&1)"; then
    step_ok=0
    echo "[warn] failed(decision_from_best): ${bench_dir}" >&2
    echo "${decision_out}" >&2
  fi

  if [[ "${step_ok}" -eq 1 ]]; then
    ((count_ok+=1))
  else
    ((count_fail+=1))
  fi
done < <(find "${DATASET_ROOT}" -type f -name "base_config.json" | sort)

echo "[done] total=${count_total} ok=${count_ok} fail=${count_fail}"

if [[ "${count_fail}" -gt 0 ]]; then
  exit 2
fi
