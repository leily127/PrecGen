#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import argparse
import json
import subprocess
import time
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

import torch
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer


def extract_json_object(text: str) -> Optional[str]:
    if not text:
        return None
    start = text.find("{")
    if start < 0:
        return None

    depth = 0
    in_str = False
    esc = False
    end = -1

    for i in range(start, len(text)):
        ch = text[i]
        if in_str:
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == '"':
                in_str = False
            continue

        if ch == '"':
            in_str = True
            continue
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                end = i
                break

    if end < 0:
        return None

    cand = text[start : end + 1]
    try:
        json.loads(cand)
        return cand
    except Exception:
        return None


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


def build_user_prompt(compact_input: str) -> str:
    return (
        "TASK: Output EXACTLY ONE decision JSON object.\n\n"
        "OUTPUT FORMAT (strict):\n"
        "- Output must be a single valid JSON object.\n"
        "- First non-whitespace char must be '{', last must be '}'.\n"
        "- No markdown, no code fence, no explanation.\n"
        "- Must follow schema: {\"edits\":[{\"id\":\"...\",\"type\":\"...\"}]}.\n"
        "- Do not output any field except \"edits\".\n\n"
        "OPTIMIZATION PRIORITIES:\n"
        "1) Maximize speedup while keeping error <= threshold.\n"
        "2) Prefer lowering precision for numerically stable parts.\n"
        "3) Consider hardware efficiency (throughput/latency).\n"
        "4) Reduce memory pressure where safe.\n"
        "5) Avoid risky precision drops in sensitive computations.\n\n"
        "INPUT:\n"
        "<<<COMPACT_MODEL_INPUT_TEMPLATE_V2_JSON>>>\n"
        f"{compact_input}\n"
        "<<<END INPUT>>>\n\n"
        "OUTPUT ONLY THE JSON OBJECT."
    )


def load_model_and_tokenizer(args):
    if args.dtype == "bf16":
        torch_dtype = torch.bfloat16
    elif args.dtype == "fp16":
        torch_dtype = torch.float16
    else:
        torch_dtype = torch.float32

    tokenizer = AutoTokenizer.from_pretrained(args.base_model, use_fast=True, trust_remote_code=True)
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token

    model = AutoModelForCausalLM.from_pretrained(
        args.base_model,
        torch_dtype=torch_dtype,
        device_map="auto",
        trust_remote_code=True,
    )
    if args.adapter_ckpt:
        model = PeftModel.from_pretrained(model, args.adapter_ckpt)
    model.eval()
    return model, tokenizer


def run_apply_decision(
    apply_script: Path,
    template_path: Path,
    base_config_path: Path,
    decision_path: Path,
    out_config_path: Path,
    strict: bool,
) -> Tuple[bool, str]:
    cmd = [
        "python3",
        str(apply_script),
        "--template",
        str(template_path),
        "--base_config",
        str(base_config_path),
        "--decision",
        str(decision_path),
        "--out",
        str(out_config_path),
    ]
    if strict:
        cmd.append("--strict")
    p = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if p.returncode != 0:
        msg = (p.stderr or p.stdout or "")[:2000]
        return False, msg
    return True, ""


def generate_decision(model, tokenizer, row: Dict[str, Any], args) -> Tuple[str, Optional[str], str, float]:
    compact_input_path = resolve_sample_path(str(row.get("compact_model_input_path", "")), args.data_dir)
    if not compact_input_path.exists():
        source_path = resolve_sample_path(str(row.get("source_path", "")), args.data_dir)
        compact_input_path = source_path.parent / args.compact_input_name

    if not compact_input_path.exists():
        return "", None, f"missing compact input: {compact_input_path}", 0.0

    compact_input = compact_input_path.read_text(encoding="utf-8", errors="ignore")
    prompt = tokenizer.apply_chat_template(
        [
            {"role": "system", "content": "You are a numerical optimization assistant."},
            {"role": "user", "content": build_user_prompt(compact_input)},
        ],
        tokenize=False,
        add_generation_prompt=True,
    )
    enc = tokenizer(prompt, return_tensors="pt").to(model.device)

    t0 = time.perf_counter()
    with torch.no_grad():
        out = model.generate(
            **enc,
            do_sample=bool(args.do_sample),
            temperature=float(args.temperature),
            top_p=float(args.top_p),
            max_new_tokens=int(args.max_new_tokens),
            pad_token_id=tokenizer.pad_token_id,
            eos_token_id=tokenizer.eos_token_id,
        )
    elapsed = time.perf_counter() - t0

    gen_ids = out[0, enc["input_ids"].shape[1] :]
    raw_text = tokenizer.decode(gen_ids, skip_special_tokens=True)
    decision_json = extract_json_object(raw_text)
    return raw_text, decision_json, "", elapsed


def generate_decision_with_mode(
    model,
    tokenizer,
    row: Dict[str, Any],
    args,
    use_adapter: bool,
) -> Tuple[str, Optional[str], str, float]:
    if use_adapter:
        return generate_decision(model, tokenizer, row, args)
    if hasattr(model, "disable_adapter"):
        try:
            with model.disable_adapter():
                return generate_decision(model, tokenizer, row, args)
        except Exception:
            pass
    return generate_decision(model, tokenizer, row, args)


def generate_one(
    row: Dict[str, Any],
    args,
    sample_dir: Path,
    model,
    tokenizer,
    use_adapter: bool,
) -> Dict[str, Any]:
    bench_name = str(row.get("bench_name", "")).strip()
    source_path = resolve_sample_path(str(row.get("source_path", "")), args.data_dir)
    bench_dir = source_path.parent
    raw_output_path = sample_dir / "raw_output.txt"
    decision_path = sample_dir / "model_decision.json"
    full_cfg_path = sample_dir / "full_config_from_decision.json"

    rec: Dict[str, Any] = {
        "bench_name": bench_name,
        "threshold": str(row.get("threshold", "")),
        "source_path": str(source_path),
        "status": "",
        "raw_output_path": str(raw_output_path),
        "model_decision_path": str(decision_path),
        "full_config_path": str(full_cfg_path),
        "error": "",
        "model_generate_elapsed_s": None,
        "generate_time_s": None,
    }

    if not source_path.exists():
        rec["status"] = "missing_source"
        rec["error"] = "source_path not found"
        return rec

    t0 = time.perf_counter()
    raw_text, decision_json, gen_err, model_generate_elapsed = generate_decision_with_mode(
        model=model,
        tokenizer=tokenizer,
        row=row,
        args=args,
        use_adapter=use_adapter,
    )
    raw_output_path.write_text(raw_text, encoding="utf-8")
    rec["model_generate_elapsed_s"] = model_generate_elapsed

    if gen_err:
        rec["status"] = "generate_error"
        rec["error"] = gen_err
        rec["generate_time_s"] = time.perf_counter() - t0
        return rec

    if decision_json is None:
        rec["status"] = "invalid_json"
        rec["error"] = "cannot extract valid decision json"
        rec["generate_time_s"] = time.perf_counter() - t0
        return rec

    decision_path.write_text(decision_json, encoding="utf-8")

    template_path = resolve_sample_path(str(row.get("decision_template_path", "")), args.data_dir)
    if not template_path.exists():
        template_path = (bench_dir / args.decision_template_name).resolve()

    base_config_path = resolve_sample_path(str(row.get("base_config_path", "")), args.data_dir)
    if not base_config_path.exists():
        base_config_path = (bench_dir / args.default_base_config_name).resolve()

    if not template_path.exists() or not base_config_path.exists():
        rec["status"] = "missing_template_or_base"
        rec["error"] = f"template={template_path} base={base_config_path}"
        rec["generate_time_s"] = time.perf_counter() - t0
        return rec

    ok_apply, apply_err = run_apply_decision(
        apply_script=args.apply_decision_py,
        template_path=template_path,
        base_config_path=base_config_path,
        decision_path=decision_path,
        out_config_path=full_cfg_path,
        strict=bool(args.apply_strict),
    )
    rec["generate_time_s"] = time.perf_counter() - t0
    if not ok_apply:
        rec["status"] = "apply_failed"
        rec["error"] = apply_err
        return rec

    rec["status"] = "ok"
    return rec


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Generate model decisions and materialize full_config_from_decision.json without transform/compile/run."
    )
    ap.add_argument("--test_jsonl", required=True)
    ap.add_argument("--base_model", required=True)
    ap.add_argument("--adapter_ckpt", default="")
    ap.add_argument("--data_dir", default="")

    ap.add_argument("--out_jsonl", required=True)
    ap.add_argument("--summary_json", required=True)
    ap.add_argument("--save_dir", required=True)

    ap.add_argument("--dtype", choices=["bf16", "fp16", "fp32"], default="bf16")
    ap.add_argument("--max_new_tokens", type=int, default=8192)
    ap.add_argument("--do_sample", type=int, default=0)
    ap.add_argument("--temperature", type=float, default=1.0)
    ap.add_argument("--top_p", type=float, default=1.0)

    ap.add_argument("--compact_input_name", default="compact_model_input_template_v2.json")
    ap.add_argument("--decision_template_name", default="decision_template_v2.json")
    ap.add_argument("--default_base_config_name", default="base_config.json")
    ap.add_argument("--apply_decision_py", default="")
    ap.add_argument("--apply_strict", type=int, default=0)
    ap.add_argument(
        "--generate_base_model_baseline",
        type=int,
        default=1,
        help="1=also generate baseline outputs with adapter disabled",
    )
    args = ap.parse_args()

    this_dir = Path(__file__).resolve().parent
    args.apply_decision_py = Path(args.apply_decision_py).resolve() if args.apply_decision_py else (this_dir / "apply_decision_config.py")
    if not args.apply_decision_py.exists():
        raise FileNotFoundError(f"apply_decision_config.py not found: {args.apply_decision_py}")

    test_jsonl = Path(args.test_jsonl).resolve()
    args.data_dir = Path(args.data_dir).resolve() if args.data_dir else test_jsonl.parent.resolve()

    out_jsonl = Path(args.out_jsonl).resolve()
    out_jsonl.parent.mkdir(parents=True, exist_ok=True)
    summary_json = Path(args.summary_json).resolve()
    summary_json.parent.mkdir(parents=True, exist_ok=True)
    save_dir = Path(args.save_dir).resolve()
    save_dir.mkdir(parents=True, exist_ok=True)

    rows = [json.loads(x) for x in test_jsonl.read_text(encoding="utf-8").splitlines() if x.strip()]
    model, tokenizer = load_model_and_tokenizer(args)
    out_rows: List[Dict[str, Any]] = []

    for i, row in enumerate(rows):
        bench_name = str(row.get("bench_name", "")).strip() or f"sample_{i}"
        threshold = str(row.get("threshold", "")).strip()
        threshold_tag = threshold.replace("/", "_").replace("\\", "_").replace(" ", "")
        sample_name = f"{i:04d}_{threshold_tag}_{bench_name}" if threshold_tag else f"{i:04d}_{bench_name}"
        sample_dir = save_dir / sample_name
        sample_dir.mkdir(parents=True, exist_ok=True)
        tuned_dir = sample_dir / "tuned"
        tuned_dir.mkdir(parents=True, exist_ok=True)

        rec = generate_one(
            row=row,
            args=args,
            sample_dir=tuned_dir,
            model=model,
            tokenizer=tokenizer,
            use_adapter=True,
        )

        rec["baseline_status"] = None
        rec["baseline_error"] = None
        rec["baseline_raw_output_path"] = None
        rec["baseline_model_decision_path"] = None
        rec["baseline_full_config_path"] = None
        rec["baseline_model_generate_elapsed_s"] = None
        rec["baseline_generate_time_s"] = None

        if bool(args.generate_base_model_baseline):
            baseline_dir = sample_dir / "baseline"
            baseline_dir.mkdir(parents=True, exist_ok=True)
            base_rec = generate_one(
                row=row,
                args=args,
                sample_dir=baseline_dir,
                model=model,
                tokenizer=tokenizer,
                use_adapter=False,
            )
            rec["baseline_status"] = base_rec.get("status")
            rec["baseline_error"] = base_rec.get("error")
            rec["baseline_raw_output_path"] = base_rec.get("raw_output_path")
            rec["baseline_model_decision_path"] = base_rec.get("model_decision_path")
            rec["baseline_full_config_path"] = base_rec.get("full_config_path")
            rec["baseline_model_generate_elapsed_s"] = base_rec.get("model_generate_elapsed_s")
            rec["baseline_generate_time_s"] = base_rec.get("generate_time_s")

        out_rows.append(rec)
        status = rec.get("status", "")
        gen_s = rec.get("generate_time_s")
        if isinstance(gen_s, (float, int)):
            print(f"[{i+1}/{len(rows)}] {bench_name} status={status} gen_s={float(gen_s):.3f}")
        else:
            print(f"[{i+1}/{len(rows)}] {bench_name} status={status}")

    def _vals(key: str) -> List[float]:
        vals: List[float] = []
        for r in out_rows:
            v = r.get(key)
            if isinstance(v, (int, float)):
                vals.append(float(v))
        return vals

    gen_times = _vals("generate_time_s")
    model_gen_times = _vals("model_generate_elapsed_s")
    base_gen_times = _vals("baseline_generate_time_s")
    base_model_gen_times = _vals("baseline_model_generate_elapsed_s")

    summary = {
        "num_total": len(out_rows),
        "num_ok": sum(1 for r in out_rows if r.get("status") == "ok"),
        "num_generate_error": sum(1 for r in out_rows if r.get("status") == "generate_error"),
        "num_invalid_json": sum(1 for r in out_rows if r.get("status") == "invalid_json"),
        "num_apply_failed": sum(1 for r in out_rows if r.get("status") == "apply_failed"),
        "num_missing_source": sum(1 for r in out_rows if r.get("status") == "missing_source"),
        "num_missing_template_or_base": sum(1 for r in out_rows if r.get("status") == "missing_template_or_base"),
        "generate_time_mean_s": (sum(gen_times) / len(gen_times)) if gen_times else None,
        "generate_time_max_s": max(gen_times) if gen_times else None,
        "generate_time_min_s": min(gen_times) if gen_times else None,
        "model_generate_elapsed_mean_s": (sum(model_gen_times) / len(model_gen_times)) if model_gen_times else None,
        "model_generate_elapsed_max_s": max(model_gen_times) if model_gen_times else None,
        "model_generate_elapsed_min_s": min(model_gen_times) if model_gen_times else None,
        "baseline_generate_time_mean_s": (sum(base_gen_times) / len(base_gen_times)) if base_gen_times else None,
        "baseline_generate_time_max_s": max(base_gen_times) if base_gen_times else None,
        "baseline_generate_time_min_s": min(base_gen_times) if base_gen_times else None,
        "baseline_model_generate_elapsed_mean_s": (sum(base_model_gen_times) / len(base_model_gen_times)) if base_model_gen_times else None,
        "baseline_model_generate_elapsed_max_s": max(base_model_gen_times) if base_model_gen_times else None,
        "baseline_model_generate_elapsed_min_s": min(base_model_gen_times) if base_model_gen_times else None,
    }

    with out_jsonl.open("w", encoding="utf-8") as f:
        for r in out_rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    summary_json.write_text(json.dumps(summary, indent=2, ensure_ascii=False), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
