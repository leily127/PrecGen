#!/usr/bin/env python3
import argparse
import json
import math
import random
import shutil
import subprocess
from pathlib import Path
from typing import Optional


def pick_source_c(files):
    seed_files = [f for f in files if f.suffix == ".c"]
    if seed_files:
        seed_files.sort(key=lambda p: (len(p.name), p.name))
        return seed_files[0]
    c_files = [f for f in files if f.suffix == ".c"]
    c_files.sort(key=lambda p: (len(p.name), p.name))
    return c_files[0] if c_files else None


def pick_best_json(files):
    json_files = [f for f in files if f.suffix == ".json"]
    json_files = [f for f in json_files if f.stem != "1"]
    if not json_files:
        return None
    c_stems = {f.stem for f in files if f.suffix == ".c"}
    paired = [f for f in json_files if f.stem in c_stems]
    candidates = paired if paired else json_files

    numeric = []
    for f in candidates:
        try:
            numeric.append((int(f.stem), f))
        except ValueError:
            pass
    if numeric:
        numeric.sort(key=lambda x: x[0], reverse=True)
        return numeric[0][1]
    candidates.sort(key=lambda p: p.name)
    return candidates[0]


def parse_speedup_from_result_md(md_path: Path) -> dict:
    speedup_map = {}
    if not md_path.exists():
        return speedup_map
    for line in md_path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = line.strip()
        if not line.startswith("|"):
            continue
        parts = [p.strip() for p in line.strip("|").split("|")]
        if len(parts) < 5:
            continue
        if parts[0] in ("binary", "---"):
            continue
        if all(p == "---" for p in parts):
            continue
        binary = parts[0]
        try:
            speedup = float(parts[3])
        except ValueError:
            continue
        if not math.isfinite(speedup):
            continue
        speedup_map[binary] = speedup
        speedup_map[Path(binary).stem] = speedup
    return speedup_map


def get_best_json_speedup(bench_dir: Path, best_json: Path) -> Optional[float]:
    speedup_map = parse_speedup_from_result_md(bench_dir / "result.md")
    if not speedup_map:
        return None
    stem = best_json.stem
    if stem in speedup_map:
        return speedup_map[stem]
    if best_json.name in speedup_map:
        return speedup_map[best_json.name]
    return None


def split_samples(samples, train_ratio, val_ratio, rng):
    rng.shuffle(samples)
    n_total = len(samples)
    n_train = int(n_total * train_ratio)
    n_val = int(n_total * val_ratio)
    train_samples = samples[:n_train]
    val_samples = samples[n_train:n_train + n_val]
    test_samples = samples[n_train + n_val:]
    return train_samples, val_samples, test_samples


def collect_samples(data_root: Path, prefix: str) -> list:
    samples = []
    for thresh_dir in sorted(p for p in data_root.iterdir() if p.is_dir() and p.name.startswith(prefix)):
        threshold = thresh_dir.name.replace(prefix, "", 1)
        for bench_dir in sorted(thresh_dir.iterdir()):
            print(f"Processing bench_dir: {bench_dir}")
            if not bench_dir.is_dir():
                continue
            files = list(bench_dir.iterdir())
            src_c = pick_source_c(files)
            base_json = bench_dir / "config.json"
            best_json = pick_best_json(files)
            if not src_c or not best_json:
                continue
            samples.append(
                {
                    "src_c": src_c,
                    "base_json": base_json,
                    "best_json": best_json,
                    "threshold": threshold,
                    "bench_name": bench_dir.name,
                    "group": prefix.rstrip("/"),
                    "bench_dir": bench_dir,
                    "best_speedup": get_best_json_speedup(bench_dir, best_json),
                }
            )
    return samples


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--data_root", required=True, help="Path to best_result")
    parser.add_argument("--out_dir", required=True, help="Output directory for JSONL")
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument(
        "--serialize",
        action="store_true",
        help="If set, write JSONL rows sorted by best_json speedup_vs_base from result.md (ascending).",
    )
    parser.add_argument(
        "--build_script",
        default=str((Path(__file__).resolve().parent / "build_all_compact_data.sh")),
        help="Path to build_all_compact_data.sh",
    )
    parser.add_argument(
        "--skip_compact_build",
        action="store_true",
        help="If set, skip calling build_all_compact_data.sh on out_dir.",
    )
    args = parser.parse_args()

    data_root = Path(args.data_root)
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    rng = random.Random(args.seed)
    fpbench_samples = collect_samples(data_root, "fpbench")
    qwen_samples = collect_samples(data_root, "qwen")
    variants_samples = collect_samples(data_root, "variants")
    polybench_variants_samples = collect_samples(data_root, "polybench_variants")


    fpbench_train, fpbench_val, fpbench_test = split_samples(fpbench_samples, 0.8, 0.2, rng)
    qwen_train, qwen_val, qwen_test = split_samples(qwen_samples, 0.8, 0.2, rng)
    variants_train, variants_val, variants_test = split_samples(variants_samples, 0.8, 0.2, rng)
    polybench_variants_train, polybench_variants_val, polybench_variants_test = split_samples(polybench_variants_samples, 0.8, 0.2, rng)

    train_samples = fpbench_train + qwen_train +variants_train + polybench_variants_train
    val_samples = fpbench_val + qwen_val + variants_val + polybench_variants_val
    test_samples = fpbench_test + qwen_test + variants_test + polybench_variants_test

    copied_by_split = {"train": [], "val": [], "test": []}
    for name, subset in [("train", train_samples), ("val", val_samples), ("test", test_samples)]:
        subset_to_copy = list(subset)
        if args.serialize:
            subset_to_copy.sort(
                key=lambda x: (
                    x["best_speedup"] is None,
                    x["best_speedup"] if x["best_speedup"] is not None else float("inf"),
                    x["group"],
                    x["threshold"],
                    x["bench_name"],
                )
            )
        subset_dir = out_dir / name
        subset_dir.mkdir(parents=True, exist_ok=True)
        for item in subset_to_copy:
            name_parts = [item["group"], item["threshold"], item["bench_name"]]
            if item["src_c"].stem != item["bench_name"]:
                name_parts.append(item["src_c"].stem)
            sample_dir = subset_dir / "_".join(name_parts)
            sample_dir.mkdir(parents=True, exist_ok=True)
            new_src = sample_dir / item["src_c"].name
            new_best = sample_dir / "best_config.json"
            new_base = sample_dir / "base_config.json"
            for path in item["bench_dir"].glob("*.c"):
                shutil.copy2(path, sample_dir / path.name)
            for path in item["bench_dir"].glob("*.h"):
                shutil.copy2(path, sample_dir / path.name)
            shutil.copy2(item["src_c"], new_src)
            shutil.copy2(item["best_json"], new_best)
            shutil.copy2(item["base_json"], new_base)
            copied_by_split[name].append(
                {
                    "threshold": item["threshold"],
                    "bench_name": item["bench_name"],
                    "group": item["group"],
                    "best_speedup": item["best_speedup"],
                    "sample_dir": sample_dir,
                    "source_path": new_src,
                    "base_config_path": new_base,
                    "best_config_path": new_best,
                }
            )

    if not args.skip_compact_build:
        build_script = Path(args.build_script).resolve()
        if not build_script.exists():
            raise FileNotFoundError(f"build script not found: {build_script}")
        cmd = ["bash", str(build_script), str(out_dir)]
        p = subprocess.run(cmd, capture_output=True, text=True, check=False)
        if p.returncode != 0:
            raise RuntimeError(
                "build_all_compact_data.sh failed\n"
                f"CMD: {' '.join(cmd)}\n"
                f"STDOUT:\n{p.stdout}\nSTDERR:\n{p.stderr}"
            )

    for name in ["train", "val", "test"]:
        subset_to_write = list(copied_by_split[name])
        if args.serialize:
            subset_to_write.sort(
                key=lambda x: (
                    x["best_speedup"] is None,
                    x["best_speedup"] if x["best_speedup"] is not None else float("inf"),
                    x["group"],
                    x["threshold"],
                    x["bench_name"],
                )
            )
        subset_dir = out_dir / name
        out_path = subset_dir / f"{name}.jsonl"
        with out_path.open("w", encoding="utf-8") as f:
            for item in subset_to_write:
                sample_dir = item["sample_dir"]
                compact_input_path = sample_dir / "compact_model_input_template_v2.json"
                decision_label_path = sample_dir / "decision_from_best.json"
                decision_template_path = sample_dir / "decision_template_v2.json"
                row = {
                    "threshold": item["threshold"],
                    "bench_name": item["bench_name"],
                    "source_path": str(item["source_path"]),
                    "base_config_path": str(item["base_config_path"]),
                    "best_config_path": str(item["best_config_path"]),
                    "compact_model_input_path": str(compact_input_path),
                    "decision_label_path": str(decision_label_path),
                    "decision_template_path": str(decision_template_path),
                }
                f.write(json.dumps(row, ensure_ascii=False) + "\n")

    n_total = len(train_samples) + len(val_samples) + len(test_samples)
    meta = {
        "total": n_total,
        "train": len(train_samples),
        "val": len(val_samples),
        "test": len(test_samples),
        "fpbench_total": len(fpbench_samples),
        "qwen_total": len(qwen_samples),
        "variants_total": len(variants_samples),
        "polybench_variants_total": len(polybench_variants_samples),
        
    }
    (out_dir / "meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(json.dumps(meta, indent=2))


if __name__ == "__main__":
    main()
