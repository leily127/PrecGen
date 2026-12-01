import json
from pathlib import Path
from transformers import AutoTokenizer
from importlib.util import spec_from_file_location, module_from_spec

script_path = "/home/lilei/workspace/20260318/train_code/train_SFT_compact.py"
spec = spec_from_file_location("train_sft_mod", script_path)
mod = module_from_spec(spec)
spec.loader.exec_module(mod)

data_dir = Path("/home/lilei/workspace/20260318/dataset_round1")
jsonl_path = data_dir / "train" / "train.jsonl"
out_path = data_dir / "train" / "assistant_missing_8192.jsonl"

rows = [json.loads(x) for x in jsonl_path.read_text(encoding="utf-8").splitlines() if x.strip()]

tokenizer = AutoTokenizer.from_pretrained("/home/lilei/workspace/LLM/Qwen2.5-Coder-7B-Instruct", use_fast=True, trust_remote_code=True)
if tokenizer.pad_token is None:
    tokenizer.pad_token = tokenizer.eos_token

bad = []
for row in rows:
    out = mod.format_and_tokenize(
        sample=row,
        tokenizer=tokenizer,
        max_length=8192,
        drop_if_assistant_truncated=True,
        min_completion_tokens=64,
        drop_source_substrings=[],
        data_dir=data_dir,
        compact_input_name="compact_model_input_template_v2.json",
        decision_label_name="decision_from_best.json",
    )
    if out.get("drop_reason") == "assistant_missing":
        bad.append({
            "bench_name": row.get("bench_name", ""),
            "threshold": row.get("threshold", ""),
            "source_path": row.get("source_path", ""),
            "compact_model_input_path": row.get("compact_model_input_path", ""),
            "decision_label_path": row.get("decision_label_path", ""),
        })

with out_path.open("w", encoding="utf-8") as f:
    for x in bad:
        f.write(json.dumps(x, ensure_ascii=False) + "\n")

print(f"saved {len(bad)} rows to {out_path}")
