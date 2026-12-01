#!/usr/bin/env python3
import argparse
import json
from pathlib import Path


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def save_json(path: Path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")


def parse_path(path_str: str):
    """
    Convert path string like:
      local.foo[3].type
    to tokens:
      ["local", "foo", 3, "type"]
    """
    toks = []
    cur = []
    i = 0
    while i < len(path_str):
        ch = path_str[i]
        if ch == ".":
            if cur:
                toks.append("".join(cur))
                cur = []
            i += 1
            continue
        if ch == "[":
            if cur:
                toks.append("".join(cur))
                cur = []
            j = path_str.find("]", i + 1)
            if j < 0:
                raise ValueError(f"invalid path: {path_str}")
            toks.append(int(path_str[i + 1 : j]))
            i = j + 1
            continue
        cur.append(ch)
        i += 1
    if cur:
        toks.append("".join(cur))
    return toks


def get_by_path(obj, path_tokens):
    cur = obj
    for t in path_tokens:
        cur = cur[t]
    return cur


def maybe_build_template(bench_dir: Path, base_name: str, template_name: str, build_template_py: Path):
    import subprocess

    base_cfg = bench_dir / base_name
    template = bench_dir / template_name
    if template.exists():
        return True
    if not build_template_py.exists():
        return False
    cmd = [
        "python3",
        str(build_template_py),
        "--base_config",
        str(base_cfg),
        "--out",
        str(template),
    ]
    p = subprocess.run(cmd, capture_output=True, text=True, check=False)
    return p.returncode == 0 and template.exists()


def convert_one(bench_dir: Path, base_name: str, best_name: str, template_name: str, out_name: str):
    base_path = bench_dir / base_name
    best_path = bench_dir / best_name
    tpl_path = bench_dir / template_name
    out_path = bench_dir / out_name

    if not (base_path.exists() and best_path.exists() and tpl_path.exists()):
        return False, "missing_required_file"

    base = load_json(base_path)
    best = load_json(best_path)
    tpl = load_json(tpl_path)

    edits = []
    for ent in tpl.get("entities", []):
        eid = ent.get("id")
        p = ent.get("path")
        if not eid or not p:
            continue
        toks = parse_path(p)
        try:
            b = get_by_path(base, toks)
            t = get_by_path(best, toks)
        except Exception:
            return False, f"path_resolve_failed:{p}"
        if b != t:
            edits.append({"id": eid, "type": t})

    # deterministic order
    edits.sort(key=lambda x: x["id"])
    save_json(out_path, {"edits": edits})
    return True, f"edits={len(edits)}"


def main():
    ap = argparse.ArgumentParser(description="Batch convert best_config.json to decision_from_best.json")
    ap.add_argument(
        "--dataset_root",
        default="/Users/aleilei/Documents/PerciLLM/20260306/dataset_serialized",
        help="Dataset root to scan recursively.",
    )
    ap.add_argument("--base_name", default="base_config.json")
    ap.add_argument("--best_name", default="best_config.json")
    ap.add_argument("--template_name", default="decision_template_v2.json")
    ap.add_argument("--out_name", default="decision_from_best.json")
    ap.add_argument(
        "--auto_build_template",
        action="store_true",
        help="Auto build template if missing via train_code/build_decision_template.py",
    )
    args = ap.parse_args()

    dataset_root = Path(args.dataset_root).resolve()
    if not dataset_root.exists():
        raise FileNotFoundError(f"dataset_root not found: {dataset_root}")

    build_template_py = Path(__file__).resolve().parent / "build_decision_template.py"

    total = 0
    ok = 0
    fail = 0

    for base_cfg in sorted(dataset_root.rglob(args.base_name)):
        bench_dir = base_cfg.parent
        total += 1

        if args.auto_build_template and not (bench_dir / args.template_name).exists():
            maybe_build_template(
                bench_dir=bench_dir,
                base_name=args.base_name,
                template_name=args.template_name,
                build_template_py=build_template_py,
            )

        succ, msg = convert_one(
            bench_dir=bench_dir,
            base_name=args.base_name,
            best_name=args.best_name,
            template_name=args.template_name,
            out_name=args.out_name,
        )
        if succ:
            ok += 1
        else:
            fail += 1
            print(f"[fail] {bench_dir}: {msg}")

    print(f"[done] total={total} ok={ok} fail={fail}")
    if fail > 0:
        raise SystemExit(2)


if __name__ == "__main__":
    main()

