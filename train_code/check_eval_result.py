#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import argparse
import json
import os
import subprocess
import shutil
import time
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

import eval_core
from eval_core import (
    compute_rel_error,
    compute_speedup,
    parse_float,
    transform_single,
)


def threshold_tag(threshold: str) -> str:
    return str(threshold or "").strip().replace("/", "_").replace("\\", "_").replace(" ", "")


def expected_sample_name(index_prefix: str, threshold: str, bench_name: str) -> str:
    tag = threshold_tag(threshold)
    return f"{index_prefix}_{tag}_{bench_name}" if tag else f"{index_prefix}_{bench_name}"


def maybe_rename_sample_dir(sample_dir: Path, threshold: str, bench_name: str) -> Path:
    prefix = sample_dir.name.split("_", 1)[0]
    target_name = expected_sample_name(prefix, threshold, bench_name)
    if sample_dir.name == target_name:
        return sample_dir
    target = sample_dir.with_name(target_name)
    if target.exists():
        return target
    sample_dir.rename(target)
    return target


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


def find_existing_sample_source(sample_dir: Path) -> Path:
    for mode in ("baseline", "tuned"):
        mode_dir = sample_dir / mode
        if not mode_dir.is_dir():
            continue
        candidates = sorted(
            p for p in mode_dir.glob("*.c")
            if p.name != "full_config_from_decision.c" and not p.name.endswith(".cleanup_tmp")
        )
        if candidates:
            return candidates[0].resolve()
    return Path("")


def load_row_map(test_jsonl: Path) -> Dict[str, Dict[str, Any]]:
    rows = [json.loads(x) for x in test_jsonl.read_text(encoding="utf-8").splitlines() if x.strip()]
    out: Dict[str, Dict[str, Any]] = {}
    for i, row in enumerate(rows):
        bench_name = str(row.get("bench_name", "")).strip() or f"sample_{i}"
        threshold = str(row.get("threshold", "")).strip()
        name = f"{i:04d}_{threshold_tag(threshold)}_{bench_name}" if threshold else f"{i:04d}_{bench_name}"
        out[name] = row
    return out


def copy_source_into_dir(source_c: Path, dst_dir: Path, dst_name: Optional[str] = None) -> Path:
    if not source_c.exists() or not source_c.is_file():
        raise FileNotFoundError(f"source is not a file: {source_c}")
    copied = dst_dir / (dst_name or source_c.name)
    if source_c.resolve() == copied.resolve():
        return copied
    shutil.copy2(source_c, copied)
    for header in source_c.parent.glob("*.h"):
        target_header = dst_dir / header.name
        if header.resolve() != target_header.resolve():
            shutil.copy2(header, target_header)
    
    return copied


def compile_source_local(
    source_c: Path,
    bench_dir: Path,
    timeout_compile: int,
    clang_bin: str,
) -> Tuple[Optional[Path], str]:
    exe = bench_dir / f".eval_tmp_{source_c.stem}"
    cmd = [
        clang_bin,
        "-O0",
        "-std=gnu11",
        "-I",
        str(source_c.parent),
        "-I",
        str(bench_dir),
        str(source_c),
        "-lm",
        "-o",
        str(exe),
    ]
    p = subprocess.run(cmd, capture_output=True, text=True, check=False, timeout=timeout_compile)
    if p.returncode != 0:
        msg = (p.stderr or p.stdout or "")[:2000]
        return None, f"compile_failed: {msg}"
    return exe, "ok"


def median_float(xs: List[float]) -> float:
    ys = sorted(xs)
    if not ys:
        return 0.0
    mid = len(ys) // 2
    if len(ys) % 2:
        return ys[mid]
    return (ys[mid - 1] + ys[mid]) / 2.0


def mean_near_median_detail(records: List[Dict[str, Any]], n_near_median: int) -> Tuple[Optional[float], Optional[float], List[int]]:
    valid = [
        (i, float(r["time_s"]), float(r["parsed_result"]))
        for i, r in enumerate(records)
        if isinstance(r.get("time_s"), (int, float)) and isinstance(r.get("parsed_result"), (int, float))
    ]
    if not valid:
        return None, None, []
    med = median_float([t for _i, t, _v in valid])
    k = min(max(1, int(n_near_median)), len(valid))
    chosen = sorted(valid, key=lambda x: (abs(x[1] - med), x[1]))[:k]
    chosen_indices = [i for i, _t, _v in chosen]
    return (
        sum(v for _i, _t, v in chosen) / k,
        sum(t for _i, t, _v in chosen) / k,
        chosen_indices,
    )


def is_slow_base_runtime(base_time: float) -> bool:
    return base_time > 2.0


def run_exe_record(exe: Path, role: str, phase: str, run_index: int, timeout_run_each: int) -> Tuple[Dict[str, Any], str]:
    rec: Dict[str, Any] = {
        "role": role,
        "phase": phase,
        "run_index": run_index,
        "time_s": None,
        "stdout": "",
        "parsed_result": None,
        "returncode": None,
        "error": "",
    }
    t0 = time.perf_counter()
    try:
        p = subprocess.run([str(exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
    except subprocess.TimeoutExpired:
        rec["error"] = "timeout"
        return rec, f"run_timeout_{role}_{phase}"
    rec["time_s"] = time.perf_counter() - t0
    rec["stdout"] = (p.stdout or "").strip()
    rec["returncode"] = p.returncode
    if p.returncode != 0:
        rec["error"] = (p.stderr or p.stdout or "")[:500]
        return rec, f"run_nonzero_{role}_{phase}"
    parsed = parse_float(rec["stdout"])
    if parsed is None:
        rec["error"] = "stdout_not_float"
        return rec, f"run_stdout_not_float_{role}_{phase}"
    rec["parsed_result"] = float(parsed)
    return rec, "ok"


def run_interleaved_pair_detailed(
    base_exe: Path,
    mix_exe: Path,
    n_runs: int,
    n_near_median: int,
    warmup_runs: int,
    timeout_run_each: int,
) -> Tuple[Optional[float], Optional[float], Optional[float], Optional[float], str, Dict[str, Any]]:
    detail: Dict[str, Any] = {
        "requested_n_runs": int(n_runs),
        "requested_n_near_median": int(n_near_median),
        "requested_warmup_runs": int(warmup_runs),
        "effective_n_runs": int(n_runs),
        "effective_n_near_median": int(n_near_median),
        "effective_warmup_runs": int(warmup_runs),
        "probe_records": [],
        "warmup_records": [],
        "source_run_records": [],
        "mix_run_records": [],
        "source_near_median_indices": [],
        "mix_near_median_indices": [],
    }

    probe_rec, reason = run_exe_record(base_exe, "source", "probe", 0, timeout_run_each)
    detail["probe_records"].append(probe_rec)
    if reason != "ok":
        return None, None, None, None, reason, detail

    _probe_out, probe_time, _probe_idx = mean_near_median_detail(detail["probe_records"], 1)
    if probe_time is None:
        return None, None, None, None, "run_base_probe_missing", detail

    if is_slow_base_runtime(probe_time):
        detail["effective_n_runs"] = 4
        detail["effective_n_near_median"] = 2
        detail["effective_warmup_runs"] = 1

    for i in range(max(0, int(detail["effective_warmup_runs"]))):
        source_rec, source_reason = run_exe_record(base_exe, "source", "warmup", i, timeout_run_each)
        detail["warmup_records"].append(source_rec)
        if source_reason != "ok":
            return None, None, None, None, source_reason, detail
        mix_rec, mix_reason = run_exe_record(mix_exe, "mix", "warmup", i, timeout_run_each)
        detail["warmup_records"].append(mix_rec)
        if mix_reason != "ok":
            return None, None, None, None, mix_reason, detail

    for i in range(max(1, int(detail["effective_n_runs"]))):
        source_rec, source_reason = run_exe_record(base_exe, "source", "measure", i, timeout_run_each)
        detail["source_run_records"].append(source_rec)
        if source_reason != "ok":
            return None, None, None, None, source_reason, detail
        mix_rec, mix_reason = run_exe_record(mix_exe, "mix", "measure", i, timeout_run_each)
        detail["mix_run_records"].append(mix_rec)
        if mix_reason != "ok":
            return None, None, None, None, mix_reason, detail

    base_out, base_time, base_indices = mean_near_median_detail(
        detail["source_run_records"],
        int(detail["effective_n_near_median"]),
    )
    mix_out, mix_time, mix_indices = mean_near_median_detail(
        detail["mix_run_records"],
        int(detail["effective_n_near_median"]),
    )
    detail["source_near_median_indices"] = base_indices
    detail["mix_near_median_indices"] = mix_indices
    return base_out, base_time, mix_out, mix_time, "ok", detail


def render_run_records_md(title: str, records: List[Dict[str, Any]], selected_indices: Optional[List[int]] = None) -> List[str]:
    selected = set(selected_indices or [])
    lines = [
        f"## {title}",
        "",
        "| index | role | phase | selected_near_median | time_s | parsed_result | stdout | returncode | error |",
        "| ---: | --- | --- | --- | ---: | ---: | --- | ---: | --- |",
    ]
    if not records:
        lines.append("|  |  |  |  |  |  |  |  |  |")
        lines.append("")
        return lines
    for i, rec in enumerate(records):
        stdout = str(rec.get("stdout", "")).replace("\n", "\\n").replace("|", "\\|")
        error = str(rec.get("error", "")).replace("\n", "\\n").replace("|", "\\|")
        lines.append(
            "| "
            + f"{i} | "
            + f"{rec.get('role', '')} | "
            + f"{rec.get('phase', '')} | "
            + f"{i in selected} | "
            + f"{'' if rec.get('time_s') is None else rec.get('time_s')} | "
            + f"{'' if rec.get('parsed_result') is None else rec.get('parsed_result')} | "
            + f"{stdout} | "
            + f"{'' if rec.get('returncode') is None else rec.get('returncode')} | "
            + f"{error} |"
        )
    lines.append("")
    return lines


def render_mode_result_md(rows: List[Dict[str, Any]], mode: str) -> str:
    prefix = f"{mode}_"
    lines = [
        "| threshold_bench_name | status | source_result | source_time_s | mix_result | mix_time_s | speedup_vs_source | relative_error | meets_threshold |",
        "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |",
    ]
    for row in rows:
        threshold = str(row.get("threshold", "")).strip()
        bench_name = str(row.get("bench_name", "")).strip()
        threshold_bench_name = f"{threshold}_{bench_name}" if threshold else bench_name
        lines.append(
            "| "
            + f"{threshold_bench_name} | "
            + f"{row.get(prefix + 'status', '')} | "
            + f"{'' if row.get(prefix + 'source_result') is None else row.get(prefix + 'source_result')} | "
            + f"{'' if row.get(prefix + 'source_time_s') is None else row.get(prefix + 'source_time_s')} | "
            + f"{'' if row.get(prefix + 'mix_result') is None else row.get(prefix + 'mix_result')} | "
            + f"{'' if row.get(prefix + 'mix_time_s') is None else row.get(prefix + 'mix_time_s')} | "
            + f"{'' if row.get(prefix + 'speedup_vs_source') is None else row.get(prefix + 'speedup_vs_source')} | "
            + f"{'' if row.get(prefix + 'relative_error') is None else row.get(prefix + 'relative_error')} | "
            + f"{'' if row.get(prefix + 'meets_threshold') is None else row.get(prefix + 'meets_threshold')} |"
        )
    lines.append("")
    return "\n".join(lines)


def render_sample_result_md(row: Dict[str, Any], mode: str) -> str:
    prefix = f"{mode}_"
    run_detail = row.get(prefix + "run_detail") or {}
    lines = [
        f"# {mode}",
        "",
        f"- bench_name: {row.get('bench_name', '')}",
        f"- threshold: {row.get('threshold', '')}",
        f"- status: {row.get(prefix + 'status', '')}",
        f"- source_path: {row.get('source_path', '')}",
        f"- source_copy_path: {row.get(prefix + 'source_copy_path', '')}",
        f"- full_config_path: {row.get(prefix + 'full_config_path', '')}",
        f"- mixed_code_path: {row.get(prefix + 'mixed_code_path', '')}",
        f"- source_result: {row.get(prefix + 'source_result', None)}",
        f"- source_time_s: {row.get(prefix + 'source_time_s', None)}",
        f"- mix_result: {row.get(prefix + 'mix_result', None)}",
        f"- mix_time_s: {row.get(prefix + 'mix_time_s', None)}",
        f"- speedup_vs_source: {row.get(prefix + 'speedup_vs_source', None)}",
        f"- relative_error: {row.get(prefix + 'relative_error', None)}",
        f"- meets_threshold: {row.get(prefix + 'meets_threshold', None)}",
        f"- error: {row.get(prefix + 'error', '')}",
        "",
        "## Run settings",
        "",
        f"- requested_n_runs: {run_detail.get('requested_n_runs', '')}",
        f"- effective_n_runs: {run_detail.get('effective_n_runs', '')}",
        f"- requested_n_near_median: {run_detail.get('requested_n_near_median', '')}",
        f"- effective_n_near_median: {run_detail.get('effective_n_near_median', '')}",
        f"- requested_warmup_runs: {run_detail.get('requested_warmup_runs', '')}",
        f"- effective_warmup_runs: {run_detail.get('effective_warmup_runs', '')}",
        f"- source_near_median_indices: {run_detail.get('source_near_median_indices', [])}",
        f"- mix_near_median_indices: {run_detail.get('mix_near_median_indices', [])}",
        "",
    ]
    lines.extend(render_run_records_md("Probe runs", run_detail.get("probe_records", [])))
    lines.extend(render_run_records_md("Warmup runs", run_detail.get("warmup_records", [])))
    lines.extend(render_run_records_md(
        "Source n_runs records",
        run_detail.get("source_run_records", []),
        run_detail.get("source_near_median_indices", []),
    ))
    lines.extend(render_run_records_md(
        "Mix n_runs records",
        run_detail.get("mix_run_records", []),
        run_detail.get("mix_near_median_indices", []),
    ))
    return "\n".join(lines)


def evaluate_mode(
    mode_dir: Path,
    source_c: Path,
    bench_dir: Path,
    mode: str,
    args,
    threshold_value: Optional[float],
) -> Dict[str, Any]:
    prefix = f"{mode}_"
    full_cfg_json = mode_dir / "full_config_from_decision.json"
    full_cfg_c = mode_dir / "full_config_from_decision.c"
    rec: Dict[str, Any] = {
        prefix + "status": "",
        prefix + "full_config_path": str(full_cfg_json),
        prefix + "mixed_code_path": str(full_cfg_c),
        prefix + "source_copy_path": "",
        prefix + "source_result": None,
        prefix + "source_time_s": None,
        prefix + "mix_result": None,
        prefix + "mix_time_s": None,
        prefix + "speedup_vs_source": None,
        prefix + "relative_error": None,
        prefix + "meets_threshold": None,
        prefix + "error": "",
        prefix + "run_detail": {},
    }

    if not full_cfg_json.exists():
        rec[prefix + "status"] = "missing_full_config_json"
        rec[prefix + "error"] = str(full_cfg_json)
        return rec

    mode_dir.mkdir(parents=True, exist_ok=True)
    source_copy = copy_source_into_dir(source_c, mode_dir, source_c.name)
    rec[prefix + "source_copy_path"] = str(source_copy)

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
    rec[prefix + "mixed_code_path"] = str(mix_c)

    source_exe, source_reason = compile_source_local(
        source_c=source_copy,
        bench_dir=mode_dir,
        timeout_compile=args.timeout_compile,
        clang_bin=args.clang_bin,
    )
    if source_exe is None:
        rec[prefix + "status"] = "compile_source_failed"
        rec[prefix + "error"] = source_reason
        return rec

    mix_exe, mix_reason = compile_source_local(
        source_c=mix_c,
        bench_dir=mode_dir,
        timeout_compile=args.timeout_compile,
        clang_bin=args.clang_bin,
    )
    if mix_exe is None:
        rec[prefix + "status"] = "compile_mix_failed"
        rec[prefix + "error"] = mix_reason
        return rec

    source_out, source_time, mix_out, mix_time, run_reason, run_detail = run_interleaved_pair_detailed(
        base_exe=source_exe,
        mix_exe=mix_exe,
        n_runs=args.n_runs,
        n_near_median=args.n_near_median,
        warmup_runs=args.warmup_runs,
        timeout_run_each=args.timeout_run_each,
    )
    rec[prefix + "run_detail"] = run_detail
    if run_reason != "ok" or None in (source_out, source_time, mix_out, mix_time):
        rec[prefix + "status"] = "run_failed"
        rec[prefix + "error"] = run_reason
        return rec

    rel_err = float(compute_rel_error(source_out, mix_out))
    meets = (rel_err <= threshold_value) if threshold_value is not None else None

    rec[prefix + "status"] = "ok"
    rec[prefix + "source_result"] = float(source_out)
    rec[prefix + "source_time_s"] = float(source_time)
    rec[prefix + "mix_result"] = float(mix_out)
    rec[prefix + "mix_time_s"] = float(mix_time)
    rec[prefix + "speedup_vs_source"] = float(compute_speedup(source_time, mix_time))
    rec[prefix + "relative_error"] = rel_err
    rec[prefix + "meets_threshold"] = meets
    return rec


def evaluate_one(sample_dir: Path, meta: Dict[str, Any], args) -> Dict[str, Any]:
    bench_name = str(meta.get("bench_name") or sample_dir.name.split("_", 2)[-1])
    threshold = str(meta.get("threshold", "")).strip()
    sample_dir = maybe_rename_sample_dir(sample_dir, threshold, bench_name)
    source_path_raw = str(meta.get("source_path", "")).strip()
    source_c = resolve_sample_path(source_path_raw, args.data_dir)
    if (not source_path_raw or not source_c.is_file()) and sample_dir.exists():
        fallback_source = find_existing_sample_source(sample_dir)
        if fallback_source.is_file():
            source_c = fallback_source
    threshold_value = parse_float(threshold)

    row: Dict[str, Any] = {
        "sample_dir": str(sample_dir),
        "bench_name": bench_name,
        "threshold": threshold,
        "threshold_value": threshold_value,
        "source_path": str(source_c),
    }

    if not source_c.exists() or not source_c.is_file():
        modes = ["tuned"]
        if args.evaluate_baseline:
            modes.insert(0, "baseline")
        status = "missing_source" if not source_c.exists() else "invalid_source"
        error = (
            f"source_path is empty and no existing sample source was found under {sample_dir}"
            if not source_path_raw and not source_c.exists()
            else str(source_c)
        )
        for mode in modes:
            row[f"{mode}_status"] = status
            row[f"{mode}_error"] = error
            row[f"{mode}_full_config_path"] = str(sample_dir / mode / "full_config_from_decision.json")
            row[f"{mode}_mixed_code_path"] = str(sample_dir / mode / "full_config_from_decision.c")
            row[f"{mode}_source_copy_path"] = ""
            row[f"{mode}_source_result"] = None
            row[f"{mode}_source_time_s"] = None
            row[f"{mode}_mix_result"] = None
            row[f"{mode}_mix_time_s"] = None
            row[f"{mode}_speedup_vs_source"] = None
            row[f"{mode}_relative_error"] = None
            row[f"{mode}_meets_threshold"] = None
        if not args.evaluate_baseline:
            row["baseline_status"] = "skipped"
            row["baseline_error"] = "evaluate_baseline=false"
        return row

    bench_dir = source_c.parent
    modes = ["tuned"]
    if args.evaluate_baseline:
        modes.insert(0, "baseline")
    for mode in modes:
        mode_dir = sample_dir / mode
        row.update(evaluate_mode(mode_dir, source_c, bench_dir, mode, args, threshold_value))
        result_md = mode_dir / "result.md"
        result_md.write_text(render_sample_result_md(row, mode), encoding="utf-8")
    if not args.evaluate_baseline:
        row["baseline_status"] = "skipped"
        row["baseline_error"] = "evaluate_baseline=false"
    return row


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Step 2 evaluation: full_config_from_decision.json -> full_config_from_decision.c -> compile/run against checksum testset source."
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
    ap.add_argument("--result_md_dir", default="")
    ap.add_argument("--clang_bin", default="/home/lilei/software/llvm-project/build/bin/clang")
    ap.add_argument("--enable_change", type=int, default=0)
    ap.add_argument("--timeout_transform", type=int, default=600)
    ap.add_argument("--timeout_compile", type=int, default=300)
    ap.add_argument("--timeout_run_each", type=int, default=300)
    ap.add_argument("--n_runs", type=int, default=1)
    ap.add_argument("--n_near_median", type=int, default=1)
    ap.add_argument("--warmup_runs", type=int, default=0)
    ap.add_argument(
        "--evaluate_baseline",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="Whether to evaluate baseline/ directory in addition to tuned/.",
    )
    args = ap.parse_args()

    eval_root = Path(args.eval_root).resolve()
    test_jsonl = Path(args.test_jsonl).resolve()
    args.data_dir = Path(args.data_dir).resolve() if args.data_dir else test_jsonl.parent.parent.resolve()
    out_jsonl = Path(args.out_jsonl).resolve() if args.out_jsonl else eval_root / "eval_step2_out.jsonl"
    summary_json = Path(args.summary_json).resolve() if args.summary_json else eval_root / "eval_step2_summary.json"
    result_md_dir = Path(args.result_md_dir).resolve() if args.result_md_dir else eval_root
    out_jsonl.parent.mkdir(parents=True, exist_ok=True)
    summary_json.parent.mkdir(parents=True, exist_ok=True)
    result_md_dir.mkdir(parents=True, exist_ok=True)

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

    row_map = load_row_map(test_jsonl)
    sample_dirs = sorted(p for p in eval_root.iterdir() if p.is_dir() and p.name[:4].isdigit())

    rows: List[Dict[str, Any]] = []
    for i, sample_dir in enumerate(sample_dirs, start=1):
        meta = row_map.get(sample_dir.name, {})
        rec = evaluate_one(sample_dir, meta, args)
        rows.append(rec)
        b_status = rec.get("baseline_status", "")
        t_status = rec.get("tuned_status", "")
        print(
            f"[{i}/{len(sample_dirs)}] {rec.get('bench_name', '')} "
            f"baseline={b_status} tuned={t_status}"
        )

    def mode_stats(mode: str) -> Dict[str, Any]:
        prefix = f"{mode}_"
        ok_rows = [r for r in rows if r.get(prefix + "status") == "ok"]
        speedups = [float(r[prefix + "speedup_vs_source"]) for r in ok_rows if isinstance(r.get(prefix + "speedup_vs_source"), (int, float))]
        relerrs = [float(r[prefix + "relative_error"]) for r in ok_rows if isinstance(r.get(prefix + "relative_error"), (int, float))]
        times = [float(r[prefix + "mix_time_s"]) for r in ok_rows if isinstance(r.get(prefix + "mix_time_s"), (int, float))]
        meets_cnt = sum(1 for r in ok_rows if r.get(prefix + "meets_threshold") is True)
        status_counts: Dict[str, int] = {}
        for r in rows:
            status = str(r.get(prefix + "status", ""))
            status_counts[status] = status_counts.get(status, 0) + 1
        return {
            "ok": len(ok_rows),
            "status_counts": status_counts,
            "meets_threshold": meets_cnt,
            "meets_threshold_rate_among_ok": (meets_cnt / len(ok_rows)) if ok_rows else 0.0,
            "speedup_mean": (sum(speedups) / len(speedups)) if speedups else None,
            "speedup_max": max(speedups) if speedups else None,
            "speedup_min": min(speedups) if speedups else None,
            "relative_error_mean": (sum(relerrs) / len(relerrs)) if relerrs else None,
            "relative_error_max": max(relerrs) if relerrs else None,
            "relative_error_min": min(relerrs) if relerrs else None,
            "mix_time_s_mean": (sum(times) / len(times)) if times else None,
            "mix_time_s_max": max(times) if times else None,
            "mix_time_s_min": min(times) if times else None,
        }

    summary = {
        "total": len(rows),
        "eval_root": str(eval_root),
        "test_jsonl": str(test_jsonl),
        "baseline": mode_stats("baseline"),
        "tuned": mode_stats("tuned"),
    }

    out_jsonl.write_text(
        "\n".join(json.dumps(r, ensure_ascii=False) for r in rows) + ("\n" if rows else ""),
        encoding="utf-8",
    )
    summary_json.write_text(json.dumps(summary, indent=2, ensure_ascii=False), encoding="utf-8")

    tuned_result_md = result_md_dir / "tuned_result.md"
    baseline_result_md = result_md_dir / "baseline_result.md"
    if args.evaluate_baseline:
        baseline_result_md.write_text(render_mode_result_md(rows, "baseline"), encoding="utf-8")
    elif baseline_result_md.exists():
        baseline_result_md.unlink()
    tuned_result_md.write_text(render_mode_result_md(rows, "tuned"), encoding="utf-8")

    print(f"[done] out_jsonl: {out_jsonl}")
    print(f"[done] summary_json: {summary_json}")
    if args.evaluate_baseline:
        print(f"[done] baseline_result_md: {baseline_result_md}")
    print(f"[done] tuned_result_md: {tuned_result_md}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
