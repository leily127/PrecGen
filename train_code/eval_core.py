#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import uuid
from pathlib import Path
from typing import List, Optional, Tuple


code_root = Path("/home/lilei/workspace")
ctb_root = Path(os.environ.get("CTB_ROOT", str(code_root / "Code-Transfer-Bench")))
stub_header = os.environ.get("STUB_HEADER", str(ctb_root / "plugins/cleanup_stubs.h"))
trans_plugin = os.environ.get("PLUGIN", str(ctb_root / "plugins/TransformType.so"))
cleanup_plugin = os.environ.get("CLEANUP_PLUGIN", str(ctb_root / "plugins/CleanupUnused.so"))
cleanup_no_inplace = os.environ.get("CLEANUP_NO_INPLACE", "0")
gsl_include = os.environ.get("GSL_INCLUDE", "/home/lilei/software/gsl/include")
enable_field_change = os.environ.get("ENABLE_FIELD_CHANGE", "1")


def add_eval_runtime_args(ap: argparse.ArgumentParser) -> None:
    ap.add_argument("--clang_bin", default=os.environ.get("CLANG_BIN", "clang"))
    ap.add_argument("--enable_change", type=int, default=int(os.environ.get("ENABLE_CHANGE", "0")))
    ap.add_argument("--invalid_reward", type=float, default=-1.0)
    ap.add_argument("--reward_missing_input", type=float, default=-1.0)
    ap.add_argument("--reward_compile_base_failed", type=float, default=-0.9)
    ap.add_argument("--reward_transform_failed", type=float, default=-0.7)
    ap.add_argument("--reward_compile_mix_failed", type=float, default=-0.5)
    ap.add_argument("--reward_run_failed", type=float, default=-0.35)
    ap.add_argument("--reward_error_exceeds_threshold", type=float, default=-0.2)
    ap.add_argument("--reward_invalid_schema", type=float, default=-0.95)
    ap.add_argument("--reward_speed_floor", type=float, default=-0.05, help="clamp lower bound for valid speedup reward")
    ap.add_argument("--reward_speed_scale", type=float, default=2.0, help="scale factor for valid speedup reward")
    ap.add_argument("--reward_speed_cap", type=float, default=2.0, help="upper bound for scaled valid speedup reward")
    ap.add_argument("--timeout_transform", type=int, default=600)
    ap.add_argument("--timeout_compile", type=int, default=300)
    ap.add_argument("--timeout_run_each", type=int, default=1000)
    ap.add_argument("--n_runs", type=int, default=1)
    ap.add_argument("--n_near_median", type=int, default=1)
    ap.add_argument("--warmup_runs", type=int, default=0)


def parse_float(x: str) -> Optional[float]:
    try:
        v = float(str(x).strip())
        if v != v or v in (float("inf"), float("-inf")):
            return None
        return v
    except Exception:
        return None


def split_env_flags(name: str) -> List[str]:
    raw = os.environ.get(name, "").strip()
    if not raw:
        return []
    return shlex.split(raw)


def get_gsl_flags() -> List[str]:
    return [
        "-I/home/lilei/software/gsl/include",
        "-L/home/lilei/software/gsl/lib",
        "-lgsl",
        "-lgslcblas",
        "-lm",
    ]


def run_cmd(cmd: List[str], timeout: int = 600, cwd: Optional[Path] = None) -> Tuple[int, str, str]:
    try:
        p = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            check=False,
            timeout=timeout,
            cwd=str(cwd) if cwd else None,
        )
        return p.returncode, p.stdout or "", p.stderr or ""
    except subprocess.TimeoutExpired:
        return 124, "", f"timeout after {timeout}s"


def transform_single(
    clang_bin: str,
    source_path: Path,
    config_path: Path,
    bench_dir: Path,
    out_dir: Path,
    enable_change: int,
    timeout: int,
) -> Tuple[Optional[Path], str]:
    out_dir.mkdir(parents=True, exist_ok=True)
    cfg_stem = config_path.stem
    ext = source_path.suffix if source_path.suffix else ".c"
    out_file = out_dir / f"{cfg_stem}{ext}"
    source_dir = source_path.parent

    cmd = [
        clang_bin,
        "-include",
        stub_header,
        "-D__GSL_MATH_H__",
        "-D__GSL_ERRNO_H__",
        "-DGSL_MODE_H",
        "-D_GSL_MODE_H",
        "-D__GSL_MODE_H__",
        "-DGSL_SF_TRIG_H",
        "-D_GSL_SF_TRIG_H",
        "-D__GSL_SF_TRIG_H__",
        "-DGSL_SF_RESULT_H",
        "-D_GSL_SF_RESULT_H",
        "-D__GSL_SF_RESULT_H__",
        "-DGSL_SF_BESSEL_H",
        "-D_GSL_SF_BESSEL_H",
        "-D__GSL_SF_BESSEL_H__",
        "-Wno-incompatible-pointer-types",
        "-Wno-unused-command-line-argument",
        "-Xclang",
        "-load",
        "-Xclang",
        trans_plugin,
        "-Xclang",
        "-plugin",
        "-Xclang",
        "trans-type",
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        f"--enable-change={enable_change}",
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        f"--enable-field-change={enable_field_change}",
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        "-output-path",
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        str(out_dir),
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        "-input-config",
        "-Xclang",
        "-plugin-arg-trans-type",
        "-Xclang",
        str(config_path),
    ]
    cmd += ["-I", gsl_include, "-I", str(source_dir), "-I", str(bench_dir), str(source_path), "-c"]

    rc, _out, _err = run_cmd(cmd, timeout=timeout)
    if rc != 0:
        reason = "transform_timeout" if rc == 124 else "transform_compile_failed"
        return None, f"{reason}: {_err.strip()[:500]}"

    if not out_file.exists():
        cands = sorted(
            list(out_dir.glob(f"{cfg_stem}*.c")) + list(out_dir.glob(f"mix_{cfg_stem}*.c")),
            key=lambda p: p.stat().st_mtime,
            reverse=True,
        )
        if cands:
            out_file = cands[0]
        elif not out_file.exists():
            return None, "transform_output_missing"

    temp_pre = out_file.with_name(out_file.name + ".pre_cleanup_tmp")
    temp_clean = out_file.with_name(out_file.name + ".clean_input_tmp")
    temp_out = out_file.with_name(out_file.name + ".cleanup_tmp")
    decl_pat = re.compile(
        r"^[ \t]*(?:static[ \t]+|extern[ \t]+|inline[ \t]+)?[_A-Za-z][_A-Za-z0-9 \t\*]*[ \t]+"
        r"gsl_sf_[A-Za-z0-9_]*[ \t]*\([^;]*\)[ \t]*;[ \t]*$"
    )
    try:
        shutil.copy2(out_file, temp_pre)
        with temp_pre.open("r", encoding="utf-8", errors="ignore") as rf, temp_clean.open("w", encoding="utf-8") as wf:
            for line in rf:
                if not decl_pat.match(line):
                    wf.write(line)

        cleanup_cmd = [
            clang_bin,
            "-include",
            stub_header,
            "-D__GSL_MATH_H__",
            "-D__GSL_ERRNO_H__",
            "-D__GSL_SF_EXP_H__",
            "-D__GSL_SF_AIRY_H__",
            "-DGSL_MODE_H",
            "-D_GSL_MODE_H",
            "-D__GSL_MODE_H__",
            "-DGSL_SF_RESULT_H",
            "-D_GSL_SF_RESULT_H",
            "-D__GSL_SF_RESULT_H__",
            "-DGSL_SF_EXPINT_H",
            "-D_GSL_SF_EXPINT_H",
            "-D__GSL_SF_EXPINT_H__",
            "-DGSL_SF_ELLINT_H",
            "-D_GSL_SF_ELLINT_H",
            "-D__GSL_SF_ELLINT_H__",
            "-DGSL_SF_BESSEL_H",
            "-D_GSL_SF_BESSEL_H",
            "-D__GSL_SF_BESSEL_H__",
            "-DGSL_SF_LAGUERRE_H",
            "-D_GSL_SF_LAGUERRE_H",
            "-D__GSL_SF_LAGUERRE_H__",
            "-DGSL_SF_LAMBERT_H",
            "-D_GSL_SF_LAMBERT_H",
            "-D__GSL_SF_LAMBERT_H__",
            "-DGSL_SF_LOG_H",
            "-D_GSL_SF_LOG_H",
            "-D__GSL_SF_LOG_H__",
            "-DGSL_SF_GAMMA_H",
            "-D_GSL_SF_GAMMA_H",
            "-D__GSL_SF_GAMMA_H__",
            "-DGSL_SUM_H",
            "-D_GSL_SUM_H",
            "-D__GSL_SUM_H__",
            "-DGSL_SF_SYNCHROTRON_H",
            "-D_GSL_SF_SYNCHROTRON_H",
            "-D__GSL_SF_SYNCHROTRON_H__",
            "-Wno-incompatible-pointer-types",
            "-Wno-unused-value",
            "-Wno-return-type",
            "-Wno-implicit-function-declaration",
            "-Wno-implicit-int",
            "-Wno-error=implicit-function-declaration",
            "-Wno-error=implicit-int",
            "-std=gnu99",
            "-Wno-unused-command-line-argument",
            "-Xclang",
            "-load",
            "-Xclang",
            cleanup_plugin,
            "-Xclang",
            "-plugin",
            "-Xclang",
            "cleanup-unused",
            "-Xclang",
            "-plugin-arg-cleanup-unused",
            "-Xclang",
            "-output-file",
            "-Xclang",
            "-plugin-arg-cleanup-unused",
            "-Xclang",
            str(temp_out),
            "-I",
            gsl_include,
            "-I",
            str(source_dir),
            "-I",
            str(bench_dir),
            "-x",
            "c",
            str(temp_clean),
            "-fsyntax-only",
        ]
        rc2, _out2, _err2 = run_cmd(cleanup_cmd, timeout=timeout)
        if rc2 != 0:
            if out_file.exists():
                return out_file, "cleanup_failed_keep_raw"
            reason = "cleanup_timeout" if rc2 == 124 else "cleanup_failed"
            return None, f"{reason}: {_err2.strip()[:500]}"

        if temp_out.exists() and cleanup_no_inplace == "0":
            shutil.move(str(temp_out), str(out_file))
    finally:
        for p in (temp_pre, temp_clean):
            try:
                p.unlink(missing_ok=True)
            except Exception:
                pass
        if cleanup_no_inplace != "0":
            try:
                temp_out.unlink(missing_ok=True)
            except Exception:
                pass

    return out_file, "ok"


def compile_source(
    source_c: Path,
    bench_dir: Path,
    include_stub: bool,
    timeout_compile: int,
    use_compile_cache: bool = False,
) -> Tuple[Optional[Path], str]:
    cc_cmd = os.environ.get("CC", "cc")
    source_dir = source_c.parent

    if use_compile_cache:
        src_stat = source_c.stat()
        cache_key_raw = "|".join(
            [
                str(source_c.resolve()),
                str(src_stat.st_mtime_ns),
                str(src_stat.st_size),
                cc_cmd,
                str(include_stub),
                " ".join(split_env_flags("GSL_CFLAGS")),
                " ".join(get_gsl_flags()),
                stub_header,
            ]
        )
        cache_key = hashlib.sha1(cache_key_raw.encode("utf-8", errors="ignore")).hexdigest()[:16]
        cache_dir = bench_dir / ".eval_cache"
        cache_dir.mkdir(parents=True, exist_ok=True)
        exe = cache_dir / f"base_{cache_key}.exe"
    else:
        exe = bench_dir / f".eval_tmp_{source_c.stem}_{uuid.uuid4().hex[:8]}"
    gsl_flags = get_gsl_flags()

    stub_flags = [
        "-include",
        stub_header,
        "-D__GSL_MATH_H__",
        "-D__GSL_ERRNO_H__",
        "-DGSL_MODE_H",
        "-D_GSL_MODE_H",
        "-D__GSL_MODE_H__",
        "-DGSL_SF_TRIG_H",
        "-D_GSL_SF_TRIG_H",
        "-D__GSL_SF_TRIG_H__",
        "-DGSL_SF_RESULT_H",
        "-D_GSL_SF_RESULT_H",
        "-D__GSL_SF_RESULT_H__",
        "-DGSL_SF_EXP_H",
        "-D_GSL_SF_EXP_H",
        "-D__GSL_SF_EXP_H__",
        "-DGSL_SF_AIRY_H",
        "-D_GSL_SF_AIRY_H",
        "-D__GSL_SF_AIRY_H__",
        "-DGSL_SF_EXPINT_H",
        "-D_GSL_SF_EXPINT_H",
        "-D__GSL_SF_EXPINT_H__",
        "-DGSL_SF_ELLINT_H",
        "-D_GSL_SF_ELLINT_H",
        "-D__GSL_SF_ELLINT_H__",
        "-DGSL_SF_LAGUERRE_H",
        "-D_GSL_SF_LAGUERRE_H",
        "-D__GSL_SF_LAGUERRE_H__",
        "-DGSL_SF_LAMBERT_H",
        "-D_GSL_SF_LAMBERT_H",
        "-D__GSL_SF_LAMBERT_H__",
        "-DGSL_SF_LOG_H",
        "-D_GSL_SF_LOG_H",
        "-D__GSL_SF_LOG_H__",
        "-DGSL_SF_GAMMA_H",
        "-D_GSL_SF_GAMMA_H",
        "-D__GSL_SF_GAMMA_H__",
        "-DGSL_SF_SYNCHROTRON_H",
        "-D_GSL_SF_SYNCHROTRON_H",
        "-D__GSL_SF_SYNCHROTRON_H__",
        "-DGSL_SF_BESSEL_H",
        "-D_GSL_SF_BESSEL_H",
        "-D__GSL_SF_BESSEL_H__",
        "-Wno-incompatible-pointer-types",
        "-Wno-unused-command-line-argument",
        "-Wno-implicit-function-declaration",
        "-Wno-implicit-int",
        "-std=gnu99",
    ]

    cmd: List[str] = [cc_cmd, "-O0", "-I", str(source_dir), "-I", str(bench_dir), "-I", str(bench_dir / "mixed")]
    if include_stub:
        cmd += stub_flags
    cmd += [str(source_c)]
    cmd += gsl_flags
    cmd += ["-o", str(exe)]

    if not (use_compile_cache and exe.exists()):
        rc, _out, _err = run_cmd(cmd, timeout=timeout_compile)
        if rc != 0:
            reason = "compile_timeout" if rc == 124 else "compile_failed"
            return None, f"{reason}: {_err.strip()[:500]}"

    return exe, "ok"


def _median(xs: List[float]) -> float:
    ys = sorted(xs)
    n = len(ys)
    if n == 0:
        return 0.0
    mid = n // 2
    if n % 2 == 1:
        return ys[mid]
    return (ys[mid - 1] + ys[mid]) / 2.0


def _mean_near_median(vals: List[float], ts: List[float], n_near_median: int) -> Tuple[Optional[float], Optional[float]]:
    if not ts:
        return None, None
    med = _median(ts)
    k = min(max(1, n_near_median), len(ts))
    idx = sorted(range(len(ts)), key=lambda i: (abs(ts[i] - med), ts[i]))[:k]
    return (sum(vals[i] for i in idx) / k, sum(ts[i] for i in idx) / k)


def _is_slow_base_runtime(base_time: float) -> bool:
    return base_time > 2.0


def run_interleaved_pair(
    base_exe: Path,
    mix_exe: Path,
    n_runs: int,
    n_near_median: int,
    warmup_runs: int,
    timeout_run_each: int,
) -> Tuple[Optional[float], Optional[float], Optional[float], Optional[float], str]:
    probe_runs = 1
    probe_near_median = 1

    probe_vals: List[float] = []
    probe_ts: List[float] = []
    for _ in range(max(1, probe_runs)):
        t0 = time.perf_counter()
        try:
            pb = subprocess.run([str(base_exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
        except subprocess.TimeoutExpired:
            return None, None, None, None, "run_timeout_base_probe"
        tb = time.perf_counter() - t0
        if pb.returncode != 0:
            return None, None, None, None, "run_nonzero_base_probe"
        vb = parse_float(pb.stdout.strip())
        if vb is None:
            return None, None, None, None, "run_stdout_not_float_base_probe"
        probe_vals.append(vb)
        probe_ts.append(tb)

    _probe_out, probe_time = _mean_near_median(probe_vals, probe_ts, probe_near_median)
    if probe_time is None:
        return None, None, None, None, "run_base_probe_missing"

    effective_n_runs = n_runs
    effective_n_near_median = n_near_median
    effective_warmup_runs = warmup_runs
    if _is_slow_base_runtime(probe_time):
        effective_n_runs = 4
        effective_n_near_median = 2
        effective_warmup_runs = 1

    for _ in range(max(0, effective_warmup_runs)):
        try:
            pb = subprocess.run([str(base_exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
            pm = subprocess.run([str(mix_exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
        except subprocess.TimeoutExpired:
            return None, None, None, None, "run_timeout_warmup"
        if pb.returncode != 0 or pm.returncode != 0:
            return None, None, None, None, "run_nonzero_warmup"

    base_vals: List[float] = []
    base_ts: List[float] = []
    mix_vals: List[float] = []
    mix_ts: List[float] = []

    for _ in range(max(1, effective_n_runs)):
        t0 = time.perf_counter()
        try:
            pb = subprocess.run([str(base_exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
        except subprocess.TimeoutExpired:
            return None, None, None, None, "run_timeout_base"
        tb = time.perf_counter() - t0
        if pb.returncode != 0:
            return None, None, None, None, "run_nonzero_base"
        vb = parse_float(pb.stdout.strip())
        if vb is None:
            return None, None, None, None, "run_stdout_not_float_base"
        base_vals.append(vb)
        base_ts.append(tb)

        t1 = time.perf_counter()
        try:
            pm = subprocess.run([str(mix_exe)], capture_output=True, text=True, check=False, timeout=timeout_run_each)
        except subprocess.TimeoutExpired:
            return None, None, None, None, "run_timeout_mix"
        tm = time.perf_counter() - t1
        if pm.returncode != 0:
            return None, None, None, None, "run_nonzero_mix"
        vm = parse_float(pm.stdout.strip())
        if vm is None:
            return None, None, None, None, "run_stdout_not_float_mix"
        mix_vals.append(vm)
        mix_ts.append(tm)

    base_out, base_time = _mean_near_median(base_vals, base_ts, effective_n_near_median)
    mix_out, mix_time = _mean_near_median(mix_vals, mix_ts, effective_n_near_median)
    return base_out, base_time, mix_out, mix_time, "ok"


def compute_speedup(base_time: float, cur_time: float) -> float:
    if base_time == 0.0:
        return 0.0
    return (base_time - cur_time) / base_time


def compute_rel_error(base_out: float, cur_out: float) -> float:
    den = abs(base_out) if base_out != 0.0 else 1.0
    return abs(cur_out - base_out) / den


def _build_repro_cmd(script_name: str, cfg_path: Path, source_path: Path, base_config_path: str, bench_name: str, threshold: str) -> str:
    parts = [
        "python3",
        script_name,
        "--config_path",
        str(cfg_path),
        "--source_path",
        str(source_path),
    ]
    if base_config_path:
        parts += ["--base_config_path", str(base_config_path)]
    if bench_name:
        parts += ["--bench_name", str(bench_name)]
    if threshold:
        parts += ["--threshold", str(threshold)]
    return " ".join(shlex.quote(x) for x in parts)


def _emit_fail(reason: str, detail: str, repro_cmd: str) -> None:
    print(f"[EVAL_FAIL] reason={reason} detail={detail}", file=sys.stderr)
    print(f"[EVAL_TMP_CMD] {repro_cmd}", file=sys.stderr)


def _fail_reward(args, reason: str) -> float:
    mapping = {
        "missing_input": args.reward_missing_input,
        "compile_base_failed": args.reward_compile_base_failed,
        "transform_failed": args.reward_transform_failed,
        "compile_mix_failed": args.reward_compile_mix_failed,
        "run_failed": args.reward_run_failed,
        "error_exceeds_threshold": args.reward_error_exceeds_threshold,
        "invalid_schema": args.reward_invalid_schema,
    }
    return float(mapping.get(reason, args.invalid_reward))


def _load_json_safe(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8")), ""
    except Exception as e:
        return None, f"json_parse_error: {e}"


def _non_type_fields_match(pred, ref) -> bool:
    if type(pred) is not type(ref):
        return False
    if isinstance(ref, dict):
        if set(pred.keys()) != set(ref.keys()):
            return False
        for k in ref:
            if k == "type":
                continue
            if not _non_type_fields_match(pred[k], ref[k]):
                return False
        return True
    if isinstance(ref, list):
        if len(pred) != len(ref):
            return False
        return all(_non_type_fields_match(p, r) for p, r in zip(pred, ref))
    return pred == ref


def _validate_config_schema_only_type_changes(gen_cfg_path: Path, base_cfg_path: Path) -> Tuple[bool, str]:
    gen_cfg, err1 = _load_json_safe(gen_cfg_path)
    if gen_cfg is None:
        return False, err1
    base_cfg, err2 = _load_json_safe(base_cfg_path)
    if base_cfg is None:
        return False, f"base_{err2}"
    ok = _non_type_fields_match(gen_cfg, base_cfg)
    if not ok:
        return False, "non_type_or_structure_changed"
    return True, "ok"


def evaluate_and_print(
    args,
    config_path: Path,
    source_path: Path,
    script_name: str = "eval_config.py",
) -> int:
    config_path = config_path.resolve()
    source_path = source_path.resolve()
    bench_name_for_log = args.bench_name.strip() if getattr(args, "bench_name", "") else source_path.parent.name

    def _emit_metrics(
        status: str,
        reward_val: float,
        relative_error: Optional[float] = None,
        threshold_val: Optional[float] = None,
        speedup_vs_base: Optional[float] = None,
        base_time_s: Optional[float] = None,
        mix_time_s: Optional[float] = None,
        base_output: Optional[float] = None,
        mix_output: Optional[float] = None,
    ) -> None:
        payload = {
            "status": status,
            "bench_name": bench_name_for_log,
            "reward": float(reward_val),
            "relative_error": relative_error,
            "threshold": threshold_val,
            "speedup_vs_base": speedup_vs_base,
            "base_time_s": base_time_s,
            "mix_time_s": mix_time_s,
            "base_output": base_output,
            "mix_output": mix_output,
        }
        print(f"[EVAL_METRICS] {json.dumps(payload, ensure_ascii=False)}", file=sys.stderr)

    if not config_path.exists() or not source_path.exists():
        r = _fail_reward(args, "missing_input")
        _emit_metrics("missing_input", r)
        print(r)
        return 0

    base_cfg_for_validation = Path(args.base_config_path).resolve() if args.base_config_path else None
    if base_cfg_for_validation and base_cfg_for_validation.exists():
        valid_schema, schema_reason = _validate_config_schema_only_type_changes(config_path, base_cfg_for_validation)
        if not valid_schema:
            repro_cmd = _build_repro_cmd(
                script_name=script_name,
                cfg_path=config_path,
                source_path=source_path,
                base_config_path=args.base_config_path,
                bench_name=args.bench_name.strip() if args.bench_name else "",
                threshold=str(args.threshold),
            )
            _emit_fail("invalid_schema", schema_reason, repro_cmd)
            r = _fail_reward(args, "invalid_schema")
            _emit_metrics("invalid_schema", r)
            print(r)
            return 0

    bench_dir = source_path.parent
    bench_name = args.bench_name.strip() if args.bench_name else bench_dir.name
    reward = args.invalid_reward
    mix_exe: Optional[Path] = None

    try:
        repro_cmd = _build_repro_cmd(
            script_name=script_name,
            cfg_path=config_path,
            source_path=source_path,
            base_config_path=args.base_config_path,
            bench_name=bench_name,
            threshold=str(args.threshold),
        )

        base_exe, base_reason = compile_source(
            source_c=source_path,
            bench_dir=bench_dir,
            include_stub=False,
            timeout_compile=args.timeout_compile,
            use_compile_cache=True,
        )
        if base_exe is None:
            _emit_fail("compile_base_failed", base_reason, repro_cmd)
            r = _fail_reward(args, "compile_base_failed")
            _emit_metrics("compile_base_failed", r)
            print(r)
            return 0

        with tempfile.TemporaryDirectory(prefix="eval_mix_") as td:
            tmp_root = Path(td)
            cfg_tag = f"reward_{uuid.uuid4().hex[:8]}"
            cfg_dst = tmp_root / f"{cfg_tag}.json"
            shutil.copy2(config_path, cfg_dst)
            tmp_mixed_dir = tmp_root / "mixed"
            mix_c, transform_reason = transform_single(
                clang_bin=args.clang_bin,
                source_path=source_path,
                config_path=cfg_dst,
                bench_dir=bench_dir,
                out_dir=tmp_mixed_dir,
                enable_change=args.enable_change,
                timeout=args.timeout_transform,
            )
            if mix_c is None:
                _emit_fail("transform_failed", transform_reason, repro_cmd)
                r = _fail_reward(args, "transform_failed")
                _emit_metrics("transform_failed", r)
                print(r)
                return 0

            mix_exe, mix_compile_reason = compile_source(
                source_c=mix_c,
                bench_dir=bench_dir,
                include_stub=True,
                timeout_compile=args.timeout_compile,
                use_compile_cache=False,
            )
            if mix_exe is None:
                _emit_fail("compile_mix_failed", mix_compile_reason, repro_cmd)
                r = _fail_reward(args, "compile_mix_failed")
                _emit_metrics("compile_mix_failed", r)
                print(r)
                return 0

            base_out, base_time, out_val, out_t, run_reason = run_interleaved_pair(
                base_exe=base_exe,
                mix_exe=mix_exe,
                n_runs=args.n_runs,
                n_near_median=args.n_near_median,
                warmup_runs=args.warmup_runs,
                timeout_run_each=args.timeout_run_each,
            )
            if base_out is None or base_time is None or out_val is None or out_t is None:
                _emit_fail("run_failed", run_reason, repro_cmd)
                r = _fail_reward(args, "run_failed")
                _emit_metrics("run_failed", r)
                print(r)
                return 0

            rel_err = compute_rel_error(base_out, out_val)
            thr = parse_float(args.threshold)
            if thr is None:
                thr = 0.0
            raw_speedup = compute_speedup(base_time, out_t)

            if rel_err <= thr:
                reward = float(raw_speedup) * float(args.reward_speed_scale)
                reward = min(float(args.reward_speed_cap), reward)
                reward = max(float(args.reward_speed_floor), reward)
                _emit_metrics(
                    "ok",
                    reward,
                    relative_error=float(rel_err),
                    threshold_val=float(thr),
                    speedup_vs_base=float(raw_speedup),
                    base_time_s=float(base_time),
                    mix_time_s=float(out_t),
                    base_output=float(base_out),
                    mix_output=float(out_val),
                )
            else:
                detail = f"relative_error={rel_err:.6e} threshold={thr:.6e}"
                _emit_fail("error_exceeds_threshold", detail, repro_cmd)
                reward = _fail_reward(args, "error_exceeds_threshold")
                _emit_metrics(
                    "error_exceeds_threshold",
                    reward,
                    relative_error=float(rel_err),
                    threshold_val=float(thr),
                    speedup_vs_base=float(raw_speedup),
                    base_time_s=float(base_time),
                    mix_time_s=float(out_t),
                    base_output=float(base_out),
                    mix_output=float(out_val),
                )

    finally:
        if mix_exe is not None and mix_exe.exists():
            mix_exe.unlink(missing_ok=True)

    print(float(reward))
    return 0
