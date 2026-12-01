from transformers import AutoModelForCausalLM, AutoTokenizer
from peft import PeftModel

base = "../../LLM/Qwen2.5-Coder-7B-Instruct/"
adapter = "../save_model/Qwen2.5-Coder-7B-Instruct_sft_stage1"              # 你的 stage1 输出目录/ckpt
out = "../merged_model/Qwen2.5-Coder-7B-Instruct_SFT_STAGE1_MERGED_MODEL"     # 合并后目录

model = AutoModelForCausalLM.from_pretrained(base, torch_dtype="auto", device_map="cpu")
model = PeftModel.from_pretrained(model, adapter)
merged = model.merge_and_unload()
merged.save_pretrained(out, safe_serialization=True)

tok = AutoTokenizer.from_pretrained(base, use_fast=True, trust_remote_code=True)
tok.save_pretrained(out)
