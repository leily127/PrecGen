#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import argparse
import inspect
import json
import shutil
import warnings
from functools import lru_cache
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

import torch
from datasets import load_dataset
from peft import LoraConfig, PeftModel, get_peft_model
from transformers import (
    AutoModelForCausalLM,
    AutoTokenizer,
    EarlyStoppingCallback,
    Trainer,
    TrainerCallback,
    TrainingArguments,
    set_seed,
)


@lru_cache(maxsize=8192)
def _read_text_cached(path_str: str) -> str:
    return Path(path_str).read_text(encoding="utf-8", errors="ignore")


def read_text(path: Path) -> str:
    return _read_text_cached(str(path))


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


def resolve_split_path(data_dir: Path, split: str) -> Optional[str]:
    p1 = data_dir / f"{split}.jsonl"
    p2 = data_dir / split / f"{split}.jsonl"
    if p1.exists():
        return str(p1)
    if p2.exists():
        return str(p2)
    return None


def resolve_data_files(data_dir: Path) -> Dict[str, str]:
    train = resolve_split_path(data_dir, "train")
    val = resolve_split_path(data_dir, "val")
    test = resolve_split_path(data_dir, "test")
    if not train or not val:
        raise FileNotFoundError(
            "Cannot find train/val dataset files. Expected either:\n"
            f"  {data_dir}/train.jsonl and {data_dir}/val.jsonl\n"
            "or:\n"
            f"  {data_dir}/train/train.jsonl and {data_dir}/val/val.jsonl\n"
        )
    data_files = {"train": train, "validation": val}
    if test:
        data_files["test"] = test
    return data_files


def should_drop_by_source(sample: Dict[str, Any], drop_substrings: List[str]) -> Optional[str]:
    source_path = str(sample.get("source_path", ""))
    for s in drop_substrings:
        s = s.strip()
        if s and s in source_path:
            return s
    return None


def build_messages(
    sample: Dict[str, Any],
    data_dir: Optional[Path] = None,
    compact_input_name: str = "compact_model_input_template_v2.json",
    decision_label_name: str = "decision_from_best.json",
) -> Tuple[List[Dict[str, str]], bool]:
    system = "You are a numerical optimization assistant."

    compact_input_raw = str(sample.get("compact_model_input_path", "")).strip()
    decision_label_raw = str(sample.get("decision_label_path", "")).strip()
    compact_input_path = resolve_sample_path(compact_input_raw, data_dir=data_dir) if compact_input_raw else None
    decision_label_path = resolve_sample_path(decision_label_raw, data_dir=data_dir) if decision_label_raw else None

    if compact_input_path is None or decision_label_path is None:
        source_path = resolve_sample_path(sample.get("source_path", ""), data_dir=data_dir)
        bench_dir = source_path.parent if str(source_path) else None
        if compact_input_path is None and bench_dir is not None:
            compact_input_path = bench_dir / compact_input_name
        if decision_label_path is None and bench_dir is not None:
            decision_label_path = bench_dir / decision_label_name

    if not (
        compact_input_path is not None
        and decision_label_path is not None
        and compact_input_path.exists()
        and decision_label_path.exists()
    ):
        raise FileNotFoundError("compact input or decision label not found for benchmark")

    compact_input = read_text(compact_input_path)
    assistant = read_text(decision_label_path)

    user = (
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

    messages = [
        {"role": "system", "content": system},
        {"role": "user", "content": user},
        {"role": "assistant", "content": assistant},
    ]
    return messages, False


def _apply_chat_template_ids(
    tokenizer,
    messages: List[Dict[str, str]],
    truncation: bool,
    max_length: Optional[int],
    add_generation_prompt: bool,
) -> List[int]:
    kwargs = dict(tokenize=True, truncation=truncation, add_generation_prompt=add_generation_prompt)
    if truncation:
        kwargs["max_length"] = max_length
    out = tokenizer.apply_chat_template(messages, **kwargs)
    if isinstance(out, dict) and "input_ids" in out:
        return out["input_ids"]
    return out


def format_and_tokenize(
    sample: Dict[str, Any],
    tokenizer,
    max_length: int,
    drop_if_assistant_truncated: bool,
    min_completion_tokens: int,
    drop_source_substrings: List[str],
    data_dir: Optional[Path],
    compact_input_name: str,
    decision_label_name: str,
) -> Dict[str, Any]:
    meta = {
        "bench_name": sample.get("bench_name", ""),
        "threshold": str(sample.get("threshold", "")),
        "source_path": str(sample.get("source_path", "")),
    }

    matched = should_drop_by_source(sample, drop_source_substrings)
    if matched is not None:
        return {
            "input_ids": [tokenizer.eos_token_id],
            "labels": [-100],
            "dropped": True,
            "drop_reason": f"drop_source_blacklist:{matched}",
            "seq_len": 1,
            "prompt_len": 1,
            "full_len": 0,
            "prompt_len_full": 0,
            "completion_len_full": 0,
            "completion_len_trunc": 0,
            "truncated_code": False,
            **meta,
        }

    try:
        messages, was_truncated_code = build_messages(
            sample,
            data_dir=data_dir,
            compact_input_name=compact_input_name,
            decision_label_name=decision_label_name,
        )
    except Exception:
        return {
            "input_ids": [tokenizer.eos_token_id],
            "labels": [-100],
            "dropped": True,
            "drop_reason": "missing_file",
            "seq_len": 1,
            "prompt_len": 1,
            "full_len": 0,
            "prompt_len_full": 0,
            "completion_len_full": 0,
            "completion_len_trunc": 0,
            "truncated_code": False,
            **meta,
        }

    full_ids = _apply_chat_template_ids(tokenizer, messages, truncation=True, max_length=max_length, add_generation_prompt=False)
    prompt_ids = _apply_chat_template_ids(tokenizer, messages[:-1], truncation=True, max_length=max_length, add_generation_prompt=True)

    if len(prompt_ids) > len(full_ids) or full_ids[: len(prompt_ids)] != prompt_ids:
        return {
            "input_ids": [tokenizer.eos_token_id],
            "labels": [-100],
            "dropped": True,
            "drop_reason": "template_prefix_mismatch",
            "seq_len": 1,
            "prompt_len": 1,
            "full_len": 0,
            "prompt_len_full": 0,
            "completion_len_full": 0,
            "completion_len_trunc": 0,
            "truncated_code": was_truncated_code,
            **meta,
        }

    prompt_len = len(prompt_ids)
    completion_len_trunc = max(len(full_ids) - prompt_len, 0)
    labels = [-100] * prompt_len + full_ids[prompt_len:]

    full_ids_full = _apply_chat_template_ids(tokenizer, messages, truncation=False, max_length=None, add_generation_prompt=False)
    prompt_ids_full = _apply_chat_template_ids(tokenizer, messages[:-1], truncation=False, max_length=None, add_generation_prompt=True)
    full_len = len(full_ids_full)
    prompt_len_full = len(prompt_ids_full)
    completion_len_full = max(full_len - prompt_len_full, 0)

    assistant_missing = completion_len_trunc <= 0
    assistant_truncated = (completion_len_trunc < completion_len_full) and (completion_len_full > 0)
    assistant_too_short = (completion_len_trunc > 0) and (completion_len_trunc < max(1, int(min_completion_tokens)))

    dropped = False
    drop_reason = "ok"
    if assistant_missing:
        dropped = True
        drop_reason = "assistant_missing"
    elif assistant_too_short:
        dropped = True
        drop_reason = "assistant_too_short"
    elif assistant_truncated and drop_if_assistant_truncated:
        dropped = True
        drop_reason = "assistant_truncated"

    return {
        "input_ids": full_ids,
        "labels": labels,
        "dropped": dropped,
        "drop_reason": drop_reason,
        "seq_len": len(full_ids),
        "prompt_len": prompt_len,
        "full_len": full_len,
        "prompt_len_full": prompt_len_full,
        "completion_len_full": completion_len_full,
        "completion_len_trunc": completion_len_trunc,
        "truncated_code": was_truncated_code,
        **meta,
    }


def make_data_collator(tokenizer, pad_to_multiple_of: Optional[int] = None):
    def data_collator(features: List[Dict[str, Any]]):
        labels = [f["labels"] for f in features]
        feats = [{"input_ids": f["input_ids"]} for f in features]

        batch = tokenizer.pad(
            feats,
            padding=True,
            pad_to_multiple_of=pad_to_multiple_of,
            return_tensors="pt",
        )
        max_len = batch["input_ids"].shape[1]

        padded_labels = []
        for seq in labels:
            if len(seq) < max_len:
                seq = seq + [-100] * (max_len - len(seq))
            else:
                seq = seq[:max_len]
            padded_labels.append(seq)

        batch["labels"] = torch.tensor(padded_labels, dtype=torch.long)
        return batch

    return data_collator


def count_lora_modules(model) -> int:
    n = 0
    for name, _ in model.named_parameters():
        if "lora_" in name:
            n += 1
    return n


def print_trainable_params(model):
    trainable = 0
    total = 0
    for _, p in model.named_parameters():
        num = p.numel()
        total += num
        if p.requires_grad:
            trainable += num
    ratio = 0.0 if total == 0 else trainable / total
    print(f"[params] trainable={trainable:,} total={total:,} ratio={ratio:.6f}")


def summarize_drop(split, name: str):
    reason_counts = {}
    for i in range(len(split)):
        r = split[i].get("drop_reason", "unknown")
        reason_counts[r] = reason_counts.get(r, 0) + 1
    reason_str = ", ".join(f"{k}={v}" for k, v in sorted(reason_counts.items(), key=lambda x: (-x[1], x[0])))
    print(f"[drop] {name}: {reason_str}")


class SaveEpochCallback(TrainerCallback):
    def __init__(self, save_every_epoch: int = 1, keep_last_checkpoints_per_epoch: int = 4):
        self.save_every_epoch = save_every_epoch
        self.keep_last_checkpoints_per_epoch = max(0, int(keep_last_checkpoints_per_epoch))

    @staticmethod
    def _checkpoint_step(path: Path) -> int:
        try:
            return int(path.name.split("-", 1)[1])
        except Exception:
            return -1

    def _archive_epoch_checkpoints(self, output_dir: Path, epoch_dir: Path) -> None:
        if self.keep_last_checkpoints_per_epoch <= 0:
            return
        ckpt_dirs = sorted(
            [p for p in output_dir.iterdir() if p.is_dir() and p.name.startswith("checkpoint-")],
            key=self._checkpoint_step,
        )
        if not ckpt_dirs:
            return

        archive_dir = epoch_dir / "checkpoints"
        archive_dir.mkdir(parents=True, exist_ok=True)
        keep = ckpt_dirs[-self.keep_last_checkpoints_per_epoch :]
        for src in keep:
            dst = archive_dir / src.name
            if dst.exists():
                shutil.rmtree(dst)
            shutil.copytree(src, dst)

    def on_epoch_end(self, args, state, control, model=None, tokenizer=None, **kwargs):
        if self.save_every_epoch <= 0:
            return control
        if model is None or state.epoch is None:
            return control

        epoch_id = int(round(state.epoch))
        if epoch_id % self.save_every_epoch != 0:
            return control

        save_dir = Path(args.output_dir) / f"epoch-{epoch_id}"
        save_dir.mkdir(parents=True, exist_ok=True)
        model.save_pretrained(save_dir)
        if tokenizer is not None:
            tokenizer.save_pretrained(save_dir)
        self._archive_epoch_checkpoints(Path(args.output_dir), save_dir)
        return control


def main():
    parser = argparse.ArgumentParser(description="Pure SFT training for decision JSON generation")

    parser.add_argument("--model_path", required=True)
    parser.add_argument("--data_dir", required=True)
    parser.add_argument("--output_dir", required=True)
    parser.add_argument("--adapter_ckpt", default="", help="Optional LoRA adapter checkpoint to continue training from")

    parser.add_argument("--max_length", type=int, default=8192)
    parser.add_argument("--drop_if_assistant_truncated", type=int, default=0)
    parser.add_argument("--min_completion_tokens", type=int, default=2)
    parser.add_argument("--drop_source_substrings", type=str, default="")
    parser.add_argument("--compact_input_name", type=str, default="compact_model_input_template_v2.json")
    parser.add_argument("--decision_label_name", type=str, default="decision_from_best.json")

    parser.add_argument("--per_device_train_batch_size", type=int, default=1)
    parser.add_argument("--per_device_eval_batch_size", type=int, default=1)
    parser.add_argument("--gradient_accumulation_steps", type=int, default=8)
    parser.add_argument("--num_train_epochs", type=int, default=2)
    parser.add_argument("--learning_rate", type=float, default=1e-4)
    parser.add_argument("--weight_decay", type=float, default=0.0)
    parser.add_argument("--warmup_ratio", type=float, default=0.05)
    parser.add_argument("--logging_steps", type=int, default=10)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--max_steps", type=int, default=0)
    parser.add_argument("--max_grad_norm", type=float, default=1.0)

    parser.add_argument("--eval_strategy", default="steps", choices=["no", "epoch", "steps"])
    parser.add_argument("--eval_steps", type=int, default=25)
    parser.add_argument("--save_strategy", default="steps", choices=["epoch", "steps"])
    parser.add_argument("--save_steps", type=int, default=25)
    parser.add_argument("--save_total_limit", type=int, default=10)
    parser.add_argument("--eval_test", action="store_true")

    parser.add_argument("--load_best_model_at_end", type=int, default=1)
    parser.add_argument("--metric_for_best_model", type=str, default="eval_loss")

    parser.add_argument("--dataloader_num_workers", type=int, default=2)
    parser.add_argument("--pad_to_multiple_of", type=int, default=8)
    parser.add_argument("--report_dropped", action="store_true")

    parser.add_argument("--attn_implementation", default="flash_attention_2")

    parser.add_argument("--lora_r", type=int, default=16)
    parser.add_argument("--lora_alpha", type=int, default=32)
    parser.add_argument("--lora_dropout", type=float, default=0.05)
    parser.add_argument(
        "--lora_target_modules",
        type=str,
        default="q_proj,k_proj,v_proj,o_proj,gate_proj,up_proj,down_proj",
        help="comma-separated list",
    )
    parser.add_argument("--save_every_epoch", type=int, default=1)
    parser.add_argument("--keep_last_checkpoints_per_epoch", type=int, default=4)
    parser.add_argument("--early_stopping_patience", type=int, default=2)

    args = parser.parse_args()

    if args.max_length <= 0:
        raise ValueError(f"max_length must be > 0, got {args.max_length}")
    if args.min_completion_tokens < 0:
        raise ValueError(f"min_completion_tokens must be >= 0, got {args.min_completion_tokens}")
    if args.gradient_accumulation_steps <= 0:
        raise ValueError(f"gradient_accumulation_steps must be > 0, got {args.gradient_accumulation_steps}")
    if args.per_device_train_batch_size <= 0 or args.per_device_eval_batch_size <= 0:
        raise ValueError("per_device_train_batch_size and per_device_eval_batch_size must be > 0")

    out_dir = Path(args.output_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    set_seed(args.seed)

    use_cuda = torch.cuda.is_available()
    use_bf16 = use_cuda and torch.cuda.is_bf16_supported()
    use_fp16 = use_cuda and (not use_bf16)
    if use_cuda:
        torch.backends.cuda.matmul.allow_tf32 = True

    data_dir = Path(args.data_dir)
    data_files = resolve_data_files(data_dir)
    dataset = load_dataset("json", data_files=data_files)

    tokenizer = AutoTokenizer.from_pretrained(args.model_path, use_fast=True, trust_remote_code=True)
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token
    if not getattr(tokenizer, "chat_template", None):
        warnings.warn("[warn] tokenizer.chat_template is empty/None. apply_chat_template may not behave as intended.")

    drop_if_assistant_truncated = bool(args.drop_if_assistant_truncated)
    drop_source_substrings = [x.strip() for x in args.drop_source_substrings.split(",") if x.strip()]

    def tokenize_fn(ex):
        return format_and_tokenize(
            ex,
            tokenizer=tokenizer,
            max_length=args.max_length,
            drop_if_assistant_truncated=drop_if_assistant_truncated,
            min_completion_tokens=args.min_completion_tokens,
            drop_source_substrings=drop_source_substrings,
            data_dir=data_dir,
            compact_input_name=args.compact_input_name,
            decision_label_name=args.decision_label_name,
        )

    all_cols = set()
    for k in dataset.keys():
        all_cols.update(dataset[k].column_names)
    tokenized = dataset.map(tokenize_fn, remove_columns=list(all_cols))

    def split_kept_dropped(split):
        dropped = split.filter(lambda x: x["dropped"])
        kept = split.filter(lambda x: not x["dropped"])
        return kept, dropped

    kept_train, dropped_train = split_kept_dropped(tokenized["train"])
    kept_val, dropped_val = split_kept_dropped(tokenized["validation"])
    kept_test, dropped_test = (None, None)
    if "test" in tokenized:
        kept_test, dropped_test = split_kept_dropped(tokenized["test"])

    print(f"[data] train_kept={len(kept_train)} train_dropped={len(dropped_train)}")
    summarize_drop(dropped_train, "train_dropped")
    print(f"[data] val_kept={len(kept_val)} val_dropped={len(dropped_val)}")
    summarize_drop(dropped_val, "val_dropped")
    if kept_test is not None:
        print(f"[data] test_kept={len(kept_test)} test_dropped={len(dropped_test)}")
        summarize_drop(dropped_test, "test_dropped")

    if len(kept_train) == 0:
        raise ValueError("No training samples kept after filtering.")
    if args.eval_strategy != "no" and len(kept_val) == 0:
        raise ValueError("No validation samples kept after filtering while evaluation is enabled.")

    keep_cols = {"input_ids", "labels"}
    kept_train = kept_train.remove_columns([c for c in kept_train.column_names if c not in keep_cols])
    kept_val = kept_val.remove_columns([c for c in kept_val.column_names if c not in keep_cols])
    if kept_test is not None:
        kept_test = kept_test.remove_columns([c for c in kept_test.column_names if c not in keep_cols])

    dtype = torch.bfloat16 if use_bf16 else (torch.float16 if use_fp16 else torch.float32)
    model_kwargs = dict(torch_dtype=dtype, trust_remote_code=True, low_cpu_mem_usage=True)
    if args.attn_implementation:
        model_kwargs["attn_implementation"] = args.attn_implementation

    model = AutoModelForCausalLM.from_pretrained(args.model_path, **model_kwargs)
    if use_cuda:
        model = model.to("cuda")

    model.gradient_checkpointing_enable()
    if hasattr(model.config, "use_cache"):
        model.config.use_cache = False

    if hasattr(model, "enable_input_require_grads"):
        model.enable_input_require_grads()
    adapter_ckpt = str(args.adapter_ckpt or "").strip()
    target_modules = [x.strip() for x in args.lora_target_modules.split(",") if x.strip()]
    if adapter_ckpt:
        model = PeftModel.from_pretrained(model, adapter_ckpt, is_trainable=True)
    else:
        lora_cfg = LoraConfig(
            r=args.lora_r,
            lora_alpha=args.lora_alpha,
            lora_dropout=args.lora_dropout,
            target_modules=target_modules,
            task_type="CAUSAL_LM",
        )
        model = get_peft_model(model, lora_cfg)

    lora_param_count = count_lora_modules(model)
    if lora_param_count == 0:
        raise RuntimeError(
            f"[lora] No LoRA parameters were injected or loaded. Check adapter_ckpt={adapter_ckpt!r} / target_modules={target_modules}."
        )

    print_trainable_params(model)

    training_kwargs = {
        "output_dir": args.output_dir,
        "per_device_train_batch_size": args.per_device_train_batch_size,
        "per_device_eval_batch_size": args.per_device_eval_batch_size,
        "gradient_accumulation_steps": args.gradient_accumulation_steps,
        "num_train_epochs": args.num_train_epochs,
        "learning_rate": args.learning_rate,
        "weight_decay": args.weight_decay,
        "lr_scheduler_type": "cosine",
        "warmup_ratio": args.warmup_ratio,
        "logging_steps": args.logging_steps,
        "logging_strategy": "steps",
        "report_to": "none",
        "seed": args.seed,
        "save_total_limit": args.save_total_limit,
        "remove_unused_columns": False,
        "dataloader_pin_memory": True,
        "dataloader_num_workers": args.dataloader_num_workers,
        "bf16": use_bf16,
        "fp16": use_fp16,
        "max_grad_norm": args.max_grad_norm,
        "group_by_length": False,
    }

    ta_params = set(inspect.signature(TrainingArguments.__init__).parameters)

    if "tf32" in ta_params:
        training_kwargs["tf32"] = bool(use_cuda)
    if use_cuda and "optim" in ta_params:
        training_kwargs["optim"] = "adamw_torch_fused"
    if args.max_steps > 0 and "max_steps" in ta_params:
        training_kwargs["max_steps"] = args.max_steps

    if args.eval_strategy == "no":
        if "evaluation_strategy" in ta_params:
            training_kwargs["evaluation_strategy"] = "no"
        elif "eval_strategy" in ta_params:
            training_kwargs["eval_strategy"] = "no"
    else:
        if "evaluation_strategy" in ta_params:
            training_kwargs["evaluation_strategy"] = args.eval_strategy
        elif "eval_strategy" in ta_params:
            training_kwargs["eval_strategy"] = args.eval_strategy
        if args.eval_strategy == "steps" and "eval_steps" in ta_params:
            training_kwargs["eval_steps"] = args.eval_steps

    if "save_strategy" in ta_params:
        training_kwargs["save_strategy"] = args.save_strategy
    if args.save_strategy == "steps" and "save_steps" in ta_params:
        training_kwargs["save_steps"] = args.save_steps

    if "gradient_checkpointing" in ta_params:
        training_kwargs["gradient_checkpointing"] = True
    if "save_safetensors" in ta_params:
        training_kwargs["save_safetensors"] = True

    if bool(args.load_best_model_at_end):
        if "load_best_model_at_end" in ta_params:
            training_kwargs["load_best_model_at_end"] = True
        if "metric_for_best_model" in ta_params:
            training_kwargs["metric_for_best_model"] = args.metric_for_best_model
        if "greater_is_better" in ta_params:
            training_kwargs["greater_is_better"] = False

    training_args = TrainingArguments(**{k: v for k, v in training_kwargs.items() if k in ta_params})

    pad_to_multiple_of = None if args.pad_to_multiple_of <= 0 else args.pad_to_multiple_of
    callbacks = [
        SaveEpochCallback(
            save_every_epoch=args.save_every_epoch,
            keep_last_checkpoints_per_epoch=args.keep_last_checkpoints_per_epoch,
        )
    ]
    if args.eval_strategy != "no" and args.early_stopping_patience > 0:
        callbacks.append(EarlyStoppingCallback(early_stopping_patience=args.early_stopping_patience))

    trainer = Trainer(
        model=model,
        args=training_args,
        train_dataset=kept_train,
        eval_dataset=(None if args.eval_strategy == "no" else kept_val),
        data_collator=make_data_collator(tokenizer, pad_to_multiple_of=pad_to_multiple_of),
        compute_metrics=None,
        callbacks=callbacks,
    )

    trainer.train()
    trainer.save_model(args.output_dir)
    tokenizer.save_pretrained(args.output_dir)

    log_history_path = out_dir / "trainer_log_history.json"
    log_history_path.write_text(
        json.dumps(trainer.state.log_history, indent=2, ensure_ascii=False),
        encoding="utf-8",
    )

    test_metrics = {}
    if args.eval_test and kept_test is not None:
        test_metrics = trainer.evaluate(kept_test, metric_key_prefix="test")

    meta = {
        "model_path": args.model_path,
        "adapter_ckpt": adapter_ckpt,
        "data_dir": str(data_dir),
        "output_dir": args.output_dir,
        "max_length": args.max_length,
        "drop_if_assistant_truncated": bool(args.drop_if_assistant_truncated),
        "min_completion_tokens": args.min_completion_tokens,
        "drop_source_substrings": drop_source_substrings,
        "compact_input_name": args.compact_input_name,
        "decision_label_name": args.decision_label_name,
        "per_device_train_batch_size": args.per_device_train_batch_size,
        "per_device_eval_batch_size": args.per_device_eval_batch_size,
        "gradient_accumulation_steps": args.gradient_accumulation_steps,
        "num_train_epochs": args.num_train_epochs,
        "learning_rate": args.learning_rate,
        "warmup_ratio": args.warmup_ratio,
        "eval_strategy": args.eval_strategy,
        "save_strategy": args.save_strategy,
        "metric_for_best_model": args.metric_for_best_model,
        "keep_last_checkpoints_per_epoch": args.keep_last_checkpoints_per_epoch,
        "train_kept": len(kept_train),
        "train_dropped": len(dropped_train),
        "val_kept": len(kept_val),
        "val_dropped": len(dropped_val),
        "test_metrics": test_metrics,
        "lora_target_modules": target_modules,
        "lora_param_count": lora_param_count,
    }
    (out_dir / "training_meta.json").write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")

    print(f"[done] saved to: {args.output_dir}")


if __name__ == "__main__":
    main()
