#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
from pathlib import Path


DEFAULT_ALLOWED_VAR_TYPES = [
    "__fp16",
    "float",
    "double",
    "long double",
    "double-double",
]

MATH_BASE_FUNCS = {
    "sin",
    "cos",
    "tan",
    "asin",
    "acos",
    "atan",
    "sinh",
    "cosh",
    "tanh",
    "exp",
    "log",
    "log10",
    "sqrt",
    "pow",
    "fabs",
    "erf",
    "erfc",
    "floor",
    "ceil",
    "hypot",
    "cbrt",
    "fma",
    "atan2",
    "log2",
    "expm1",
    "log1p",
    "copysign",
    "fmod",
    "remainder",
    "nearbyint",
    "rint",
    "trunc",
    "round",
    "frexp",
    "ldexp",
    "modf",
}

BASE_VAR_TYPES = ["long double", "double-double", "__fp16", "double", "float"]


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def save_json(path: Path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")


def format_path(path_parts):
    out = []
    for p in path_parts:
        if isinstance(p, int):
            out.append(f"[{p}]")
        else:
            if out:
                out.append(".")
            out.append(str(p))
    return "".join(out)


def guess_scope(path_parts):
    if not path_parts:
        return "unknown"
    root = path_parts[0]
    if root in ("local", "global", "calls", "structs"):
        return root
    return "unknown"


def stable_id(path_str: str):
    return "E_" + hashlib.sha1(path_str.encode("utf-8")).hexdigest()[:12]


def is_entity_dict(obj):
    return isinstance(obj, dict) and "type" in obj and isinstance(obj["type"], str)


def guess_entity_mode(path_parts):
    # calls.* entries usually represent function-call rewrite targets.
    if path_parts and path_parts[0] == "calls":
        return "call_type"
    return "var_type"


def _contains_float_token(t: str) -> bool:
    for bt in BASE_VAR_TYPES:
        if re.search(rf"\b{re.escape(bt)}\b", t):
            return True
    # common complex forms
    if re.search(r"\b(float|double|long double)\s+_Complex\b", t):
        return True
    return False


def build_allowed_var_types(cur_type: str):
    """
    Build allowed variable type candidates while preserving array/pointer/function suffix patterns
    when possible (e.g., double[12] -> float[12], long double[12], ...).
    """
    cur = (cur_type or "").strip()
    if not cur:
        return list(DEFAULT_ALLOWED_VAR_TYPES)
    # Non-floating declarations should stay immutable.
    if not _contains_float_token(cur):
        return [cur]

    # Try to replace the first matched base precision token and keep the rest unchanged.
    for bt in BASE_VAR_TYPES:
        pat = re.compile(rf"\b{re.escape(bt)}\b")
        m = pat.search(cur)
        if m:
            pre = cur[: m.start()]
            post = cur[m.end() :]
            out = []
            for t in DEFAULT_ALLOWED_VAR_TYPES:
                out.append(f"{pre}{t}{post}")
            # remove duplicates while preserving order
            seen = set()
            dedup = []
            for x in out:
                if x in seen:
                    continue
                seen.add(x)
                dedup.append(x)
            return dedup

    # Fallback: if we fail to rewrite safely, keep immutable.
    return [cur]


def build_allowed_call_types(cur_type: str):
    cur = (cur_type or "").strip()
    if not cur:
        return []

    # Only known libm-style functions are allowed to switch across
    # default/float/long-double variants. User-defined helpers and other
    # non-library call targets must remain immutable.
    if cur.endswith("f") and cur[:-1] in MATH_BASE_FUNCS:
        stem = cur[:-1]
    elif cur.endswith("l") and cur[:-1] in MATH_BASE_FUNCS:
        stem = cur[:-1]
    elif cur in MATH_BASE_FUNCS:
        stem = cur
    else:
        return [cur]

    return sorted({stem, stem + "f", stem + "l"})


def extract_entities(node, path_parts, out_entities):
    if is_entity_dict(node):
        path_str = format_path(path_parts + ["type"])
        mode = guess_entity_mode(path_parts)
        if mode == "call_type":
            allowed = build_allowed_call_types(node["type"])
        else:
            allowed = build_allowed_var_types(node["type"])
        ent = {
            "id": stable_id(path_str),
            "path": path_str,
            "scope": guess_scope(path_parts),
            "entity_mode": mode,
            "name": node.get("name"),
            "file": node.get("file"),
            "line": node.get("line"),
            "column": node.get("column"),
            "isParam": node.get("isParam"),
            "current_type": node["type"],
            "allowed_types": allowed,
        }
        out_entities.append(ent)

    if isinstance(node, dict):
        for k, v in node.items():
            extract_entities(v, path_parts + [k], out_entities)
    elif isinstance(node, list):
        for i, v in enumerate(node):
            extract_entities(v, path_parts + [i], out_entities)


def main():
    ap = argparse.ArgumentParser(description="Build minimal decision template from full base config.")
    ap.add_argument("--base_config", required=True, help="Path to full base config JSON.")
    ap.add_argument("--out", required=True, help="Output path for decision template JSON.")
    args = ap.parse_args()

    base_path = Path(args.base_config).resolve()
    out_path = Path(args.out).resolve()

    cfg = load_json(base_path)
    entities = []
    extract_entities(cfg, [], entities)

    # deterministic order for stable training labels
    entities.sort(key=lambda x: x["path"])

    template = {
        "version": "minimal-decision-template-v2",
        "base_config_path": str(base_path),
        "entity_count": len(entities),
        "format": {
            "decision_object": {
                "edits": [{"id": "ENTITY_ID", "type": "TARGET_TYPE"}]
            }
        },
        "rules": [
            "Only output edits for entities that need type changes.",
            "Do not output paths/line/column in model decision.",
            "ID must come from entities[].id in this template.",
            "type must be one of allowed_types for that entity.",
            "entity_mode=var_type: precision data types; entity_mode=call_type: callable target variants.",
        ],
        "entities": entities,
    }
    save_json(out_path, template)
    print(f"[done] wrote template: {out_path}")
    print(f"[info] entities: {len(entities)}")


if __name__ == "__main__":
    main()
