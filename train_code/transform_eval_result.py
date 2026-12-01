#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import argparse
import json
import os
from pathlib import Path
from typing import Any, Dict, List, Optional

import eval_core
from eval_core import transform_single


def threshold_tag(threshold: str) -> str:
    return str(threshold or "").strip().replace("/", "_").replace("\\", "_").replace(" ", "")


def resolve_sample_path(path_str: str, data_dir: Optional[Path] = None) -> Path:
    raw = str(path_str or "").strip()
    if not raw:
        return Path("")
    p = Path(raw)
    if p.is_absolute() and p.exists():
        return p
    if p.exists():
        return p.resolve()
    if data_dir is not None:
        p2 = data_dir / p
        if p2.exists():
            return p2.resolve()
    return p.resolve()


def load_row_map(test_jsonl: Path) -> Dict[str, Dict[str, Any]]:
    rows = [json.loads(x) for x in test_jsonl.read_text(encoding="utf-8").splitlines() if x.strip()]
    out: Dict[str, Dict[str, Any]] = {}
    for i, row in enumerate(rows):
        bench_name = str(row.get("bench_name", "")).strip() or f"sample_{i}"
        threshold = str(row.get("threshold", "")).strip()
        sample_name = f"{i:04d}_{threshold_tag(threshold)}_{bench_name}" if threshold else f"{i:04d}_{bench_name}"
        out[sample_name] = row
    return out


def setup_local_toolchain(args) -> None:
    a100_llvm_root = Path("/home/lilei/software/llvm-project/build")
    a100_clang = a100_llvm_root / "bin/clang"
    a100_ctb_root = Path("/home/lilei/workspace/Code-Transfer-Bench")
    a100_stub = a100_ctb_root / "plugins/cleanup_stubs.h"
    a100_trans = a100_ctb_root / "plugins/TransformType.so"
    a100_cleanup = a100_ctb_root / "plugins/CleanupUnused.so"
    a100_gsl_include = Path("/home/lilei/software/gsl/include")
    a100_gsl_lib = Path("/home/lilei/software/gsl/lib")

    eval_core.stub_header = str(a100_stub)
    eval_core.trans_plugin = str(a100_trans)
    eval_core.cleanup_plugin = str(a100_cleanup)
    eval_core.gsl_include = str(a100_gsl_include)
    args.clang_bin = str(a100_clang)

    os.environ["CLANG_BIN"] = str(a100_clang)
    os.environ["PLUGIN"] = str(a100_trans)
    os.environ["CLEANUP_PLUGIN"] = str(a100_cleanup)
    os.environ.setdefault("CLEANUP_NO_INPLACE", "0")
    os.environ.setdefault("ENABLE_CHANGE", "0")
    os.environ["STUB_HEADER"] = str(a100_stub)

    current_path = os.environ.get("PATH", "")
    llvm_bin = str(a100_llvm_root / "bin")
    if llvm_bin not in current_path.split(":"):
        os.environ["PATH"] = llvm_bin + (":" + current_path if current_path else "")

    ld_parts = [p for p in os.environ.get("LD_LIBRARY_PATH", "").split(":") if p]
    for lib_dir in (str(a100_llvm_root / "lib"), str(a100_gsl_lib)):
        if lib_dir not in ld_parts:
            ld_parts.insert(0, lib_dir)
    os.environ["LD_LIBRARY_PATH"] = ":".join(ld_parts)


def transform_mode(
    mode_dir: Path,
    source_c: Path,
    bench_dir: Path,
    mode: str,
    args,
) -> Dict[str, Any]:
    prefix = f"{mode}_"
    full_cfg_json = mode_dir / "full_config_from_decision.json"
    full_cfg_c = mode_dir / "full_config_from_decision.c"
    rec: Dict[str, Any] = {
        prefix + "status": "",
        prefix + "full_config_path": str(full_cfg_json),
        prefix + "mixed_code_path": str(full_cfg_c),
        prefix + "error": "",
    }

    if not full_cfg_json.exists():
        rec[prefix + "status"] = "missing_full_config_json"
        rec[prefix + "error"] = str(full_cfg_json)
        return rec

    mix_c, transform_reason = transform_single(
        clang_bin=args.clang_bin,
        source_path=source_c,
        config_path=full_cfg_json,
        bench_dir=bench_dir,
        out_dir=mode_dir,
        enable_change=int(args.enable_change),
        timeout=int(args.timeout_transform),
    )
    if mix_c is None:
        rec[prefix + "status"] = "transform_failed"
        rec[prefix + "error"] = transform_reason
        return rec

    rec[prefix + "status"] = "ok"
    rec[prefix + "mixed_code_path"] = str(mix_c)
    return rec


def evaluate_one(sample_dir: Path, meta: Dict[str, Any], args) -> Dict[str, Any]:
    bench_name = str(meta.get("bench_name", "")).strip() or sample_dir.name.split("_", 2)[-1]
    threshold = str(meta.get("threshold", "")).strip()
    source_c = resolve_sample_path(str(meta.get("source_path", "")), args.data_dir)

    row: Dict[str, Any] = {
        "sample_dir": str(sample_dir),
        "bench_name": bench_name,
        "threshold": threshold,
        "source_path": str(source_c),
    }

    if not source_c.exists():
        for mode in ("baseline", "tuned"):
            row[f"{mode}_status"] = "missing_source"
            row[f"{mode}_full_config_path"] = str(sample_dir / mode / "full_config_from_decision.json")
            row[f"{mode}_mixed_code_path"] = str(sample_dir / mode / "full_config_from_decision.c")
            row[f"{mode}_error"] = str(source_c)
        return row

    bench_dir = source_c.parent
    for mode in ("baseline", "tuned"):
        row.update(transform_mode(sample_dir / mode, source_c, bench_dir, mode, args))
    return row


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Step 3 transform-only evaluation: full_config_from_decision.json -> full_config_from_decision.c, without compile/run."
    )
    ap.add_argument(
        "--eval_root",
        default="../EVAL/Qwen2.5-Coder-7B-Instruct_stage1",
    )
    ap.add_argument(
        "--test_jsonl",
        default="../ld_poly_checksum_testset/test/test.jsonl",
    )
    ap.add_argument("--data_dir", default="")
    ap.add_argument("--out_jsonl", default="")
    ap.add_argument("--summary_json", default="")
    ap.add_argument("--clang_bin", default="/home/lilei/software/llvm-project/build/bin/clang")
    ap.add_argument("--enable_change", type=int, default=0)
    ap.add_argument("--timeout_transform", type=int, default=600)
    args = ap.parse_args()

    eval_root = Path(args.eval_root).resolve()
    test_jsonl = Path(args.test_jsonl).resolve()
    args.data_dir = Path(args.data_dir).resolve() if args.data_dir else test_jsonl.parent.parent.resolve()
    out_jsonl = Path(args.out_jsonl).resolve() if args.out_jsonl else eval_root / "transform_only_out.jsonl"
    summary_json = Path(args.summary_json).resolve() if args.summary_json else eval_root / "transform_only_summary.json"
    out_jsonl.parent.mkdir(parents=True, exist_ok=True)
    summary_json.parent.mkdir(parents=True, exist_ok=True)

    setup_local_toolchain(args)

    row_map = load_row_map(test_jsonl)
    sample_dirs = sorted(p for p in eval_root.iterdir() if p.is_dir() and p.name[:4].isdigit())

    rows: List[Dict[str, Any]] = []
    for i, sample_dir in enumerate(sample_dirs, start=1):
        meta = row_map.get(sample_dir.name, {})
        rec = evaluate_one(sample_dir, meta, args)
        rows.append(rec)
        print(
            f"[{i}/{len(sample_dirs)}] {rec.get('bench_name', '')} "
            f"baseline={rec.get('baseline_status', '')} tuned={rec.get('tuned_status', '')}"
        )

    def status_counts(mode: str) -> Dict[str, int]:
        prefix = f"{mode}_"
        out: Dict[str, int] = {}
        for row in rows:
            status = str(row.get(prefix + "status", ""))
            out[status] = out.get(status, 0) + 1
        return out

    summary = {
        "total": len(rows),
        "eval_root": str(eval_root),
        "test_jsonl": str(test_jsonl),
        "baseline": {
            "ok": sum(1 for r in rows if r.get("baseline_status") == "ok"),
            "status_counts": status_counts("baseline"),
        },
        "tuned": {
            "ok": sum(1 for r in rows if r.get("tuned_status") == "ok"),
            "status_counts": status_counts("tuned"),
        },
    }

    out_jsonl.write_text(
        "\n".join(json.dumps(r, ensure_ascii=False) for r in rows) + ("\n" if rows else ""),
        encoding="utf-8",
    )
    summary_json.write_text(json.dumps(summary, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"[done] out_jsonl: {out_jsonl}")
    print(f"[done] summary_json: {summary_json}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
