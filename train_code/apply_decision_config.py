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
    Convert 'local.foo[3].type' to ['local', 'foo', 3, 'type'].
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
            idx = int(path_str[i + 1 : j])
            toks.append(idx)
            i = j + 1
            continue
        cur.append(ch)
        i += 1
    if cur:
        toks.append("".join(cur))
    return toks


def set_by_path(obj, path_tokens, value):
    cur = obj
    for t in path_tokens[:-1]:
        cur = cur[t]
    cur[path_tokens[-1]] = value


def main():
    ap = argparse.ArgumentParser(description="Apply minimal decision edits back to full config.")
    ap.add_argument("--template", required=True, help="Path to minimal decision template JSON.")
    ap.add_argument("--base_config", required=True, help="Path to full base config JSON.")
    ap.add_argument("--decision", required=True, help="Path to model decision JSON: {'edits':[{'id','type'}]}.")
    ap.add_argument("--out", required=True, help="Output path for full config JSON.")
    ap.add_argument("--strict", action="store_true", help="Fail on unknown id/type; default is skip invalid edits.")
    args = ap.parse_args()

    tpl = load_json(Path(args.template).resolve())
    cfg = load_json(Path(args.base_config).resolve())
    dec = load_json(Path(args.decision).resolve())

    entities = tpl.get("entities", [])
    id2meta = {e["id"]: e for e in entities if "id" in e and "path" in e}

    edits = dec.get("edits", [])
    if not isinstance(edits, list):
        raise ValueError("decision JSON must contain list field: edits")

    applied = 0
    skipped = 0
    for ed in edits:
        if not isinstance(ed, dict):
            skipped += 1
            continue
        eid = ed.get("id")
        tgt = ed.get("type")
        if eid not in id2meta:
            if args.strict:
                raise ValueError(f"unknown entity id: {eid}")
            skipped += 1
            continue
        meta = id2meta[eid]
        allowed = meta.get("allowed_types") or []
        if tgt not in allowed:
            if args.strict:
                raise ValueError(f"invalid target type for {eid}: {tgt}, allowed={allowed}")
            skipped += 1
            continue
        path_tokens = parse_path(meta["path"])
        set_by_path(cfg, path_tokens, tgt)
        applied += 1

    save_json(Path(args.out).resolve(), cfg)
    print(f"[done] wrote full config: {args.out}")
    print(f"[info] applied_edits={applied}, skipped_edits={skipped}")


if __name__ == "__main__":
    main()

