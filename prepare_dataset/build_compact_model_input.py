#!/usr/bin/env python3
import argparse
import json
import re
from pathlib import Path


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def save_json(path: Path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")


def infer_threshold_from_name(name: str, fallback: str = "1e-4"):
    m = re.search(r"(1e(?:_|-)?-?\d+)", name, re.I)
    if not m:
        return fallback
    return m.group(1).replace("_-", "-").replace("_", "")


def infer_func_from_path(path_str: str):
    # examples:
    #   local.foo[3].type
    #   calls.foo[1].type
    m = re.match(r"^(?:local|calls)\.([^\.\[]+)", str(path_str))
    if m:
        return m.group(1)
    return None


def snippet_from_source(source_lines, line_no, col_no, radius=48):
    if not line_no or line_no <= 0 or line_no > len(source_lines):
        return None
    s = source_lines[line_no - 1]
    if not s:
        return ""
    if not col_no or col_no <= 0:
        return s[: min(len(s), radius)].strip()
    c = min(max(col_no - 1, 0), max(len(s) - 1, 0))
    l = max(0, c - radius // 2)
    r = min(len(s), c + radius // 2)
    return s[l:r].strip()


def main():
    ap = argparse.ArgumentParser(description="Build compact model input from source + decision template.")
    ap.add_argument("--bench_dir", required=True, help="Bench directory containing source and decision template.")
    ap.add_argument("--source_name", default="", help="Optional source file name; auto-pick shortest .c if empty.")
    ap.add_argument("--template_name", default="decision_template_v2.json")
    ap.add_argument("--out_name", default="compact_model_input_template.json")
    ap.add_argument("--threshold", default="", help="Optional threshold override (e.g., 1e-8).")
    args = ap.parse_args()

    bench_dir = Path(args.bench_dir).resolve()
    tpl_path = bench_dir / args.template_name
    if not tpl_path.exists():
        raise FileNotFoundError(f"template not found: {tpl_path}")

    if args.source_name:
        src = bench_dir / args.source_name
    else:
        cands = sorted(bench_dir.glob("*.c"), key=lambda p: (len(p.name), p.name))
        if not cands:
            raise FileNotFoundError(f"no .c source found under {bench_dir}")
        src = cands[0]
    if not src.exists():
        raise FileNotFoundError(f"source not found: {src}")

    threshold = args.threshold.strip() if args.threshold.strip() else infer_threshold_from_name(bench_dir.name)
    source = src.read_text(encoding="utf-8", errors="ignore")
    source_lines = source.splitlines()
    tpl = load_json(tpl_path)

    candidates = []
    for e in tpl.get("entities", []):
        mode = e.get("entity_mode")
        kind = "call" if mode == "call_type" else "var"
        func = infer_func_from_path(e.get("path", ""))
        symbol = e.get("name")
        if symbol is None and mode == "call_type":
            symbol = e.get("current_type")
        anchor = snippet_from_source(source_lines, e.get("line"), e.get("column"))
        if not anchor:
            anchor = symbol

        candidates.append(
            {
                "id": e.get("id"),
                "kind": kind,
                "func": func,
                "symbol": symbol,
                "anchor": anchor,
                "current_type": e.get("current_type"),
                "allowed_types": e.get("allowed_types", []),
            }
        )

    data = {
        "task": "Output one JSON object: {\"edits\":[{\"id\":\"...\",\"type\":\"...\"}]}",
        "constraint": {"relative_error_leq": threshold},
        "source_code": source,
        "candidates": candidates,
        "rules": [
            "Only use ids from candidates.",
            "For kind=var, type must be one of: __fp16, float, double, long double, double-double.",
            "For kind=call, type must be a valid callable variant compatible with the source context.",
            "Output only one JSON object with key edits.",
        ],
        "output_format": {"edits": [{"id": "ENTITY_ID", "type": "TARGET_TYPE"}]},
    }

    out = bench_dir / args.out_name
    save_json(out, data)
    print(f"[done] wrote: {out}")
    print(f"[info] candidates={len(candidates)} source={src.name} threshold={threshold}")


if __name__ == "__main__":
    main()
