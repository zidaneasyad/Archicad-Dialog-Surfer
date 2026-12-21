"""Census: open every Archicad menu command that opens a dialog, record the dialog, press Cancel.

Writes catalogue/<archicad build>.json: per command its dialogs (title, panels, items, labels, values, rows).
Use it to see which dialogs Dialog Surfer can read and fill, and to write recipes by label instead of item id.

    python census.py --port 19723 --project test            # dry run: lists what it would open
    python census.py --port 19723 --project test --run      # opens and cancels each dialog

Safety:
- Runs only when the open project's name contains --project (default "test"). Never on a production file.
- Every dialog is cancelled, never accepted (Dialog Surfer allows the "any dialog" arm only with Cancel).
- Commands in File, Teamwork and Help, and any whose text says quit, close, new, open, save, merge, publish, delete,
  purge, reset, remove, clean or send, are skipped unless --include names them.
- The element count is checked every 20 commands and at the end; the run stops when it changes or a dialog stays open.
Needs Tapir (GetAppCommands, GetProjectInfo) and Dialog Surfer 0.3 or later loaded in Archicad.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dialog_surfer import Surfer, SurferError  # noqa: E402

SKIP_CATEGORIES = re.compile(r"file|teamwork|help", re.I)
SKIP_TEXT = re.compile(r"quit|exit|close|\bnew\b|open|save|merge|publish|delete|purge|reset|remove|clean|send|receive|"
                       r"reserve|release|sign|log ?in|log ?out|update|install", re.I)
CANCEL_ANY = [{"title": "*", "press": "cancel"}] * 3    # a dialog may open a second or third one


def tapir(s: Surfer, command: str, params: dict | None = None) -> dict:
    cmd = {"addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command}}
    if params:
        cmd["addOnCommandParameters"] = params
    r = s._post({"command": "API.ExecuteAddOnCommand", "parameters": cmd})
    if not r.get("succeeded"):
        raise SurferError(r.get("error", r))
    return r["result"]["addOnCommandResponse"]


def element_count(s: Surfer) -> int:
    r = s._post({"command": "API.GetAllElements"})
    return len(r["result"]["elements"])


def jsonl_size(path: str) -> int:
    return os.path.getsize(path) if os.path.exists(path) else 0


def read_new(path: str, start: int) -> list[dict]:
    if not os.path.exists(path):
        return []
    with open(path, "rb") as f:
        f.seek(start)
        out = []
        for line in f.read().decode("utf-8", "replace").splitlines():
            try:
                d = json.loads(line)
                if isinstance(d.get("items"), str):
                    d["items"] = json.loads(d["items"])
                out.append(d)
            except json.JSONDecodeError:
                pass
        return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=19723)
    ap.add_argument("--project", default="test", help="the open project's name must contain this")
    ap.add_argument("--run", action="store_true", help="open the dialogs (default: dry run)")
    ap.add_argument("--include", default="", help="regex of command texts to open even though skipped")
    ap.add_argument("--limit", type=int, default=0, help="stop after this many commands")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "catalogue"))
    a = ap.parse_args()

    s = Surfer(a.port)
    version = s.version()
    if not version.get("version", "0").startswith(("0.3", "0.4", "0.5", "0.6", "0.7", "1.")):
        print("Dialog Surfer 0.3 or later is needed, found", version)
        return 2
    info = tapir(s, "GetProjectInfo")
    name = info.get("projectName", "")
    if a.project.lower() not in name.lower():
        print(f"refused: the open project is {name!r}, not a {a.project!r} project")
        return 2

    include = re.compile(a.include, re.I) if a.include else None
    commands = tapir(s, "GetAppCommands")["appCommands"]
    todo, skipped = [], []
    for c in commands:
        if not c["opensDialog"]:
            continue
        risky = SKIP_CATEGORIES.search(c["category"]) or SKIP_TEXT.search(c["text"])
        if risky and not (include and include.search(c["text"])):
            skipped.append(c)
        else:
            todo.append(c)
    if a.limit:
        todo = todo[: a.limit]
    print(f"{name}: {len(todo)} dialog commands to open, {len(skipped)} skipped")
    if not a.run:
        for c in todo:
            print(f"  {c['appCommandId']['commandId']:>6}  {c['category']:<28} {c['text']}{'' if c['isEnabled'] else '  (not enabled now)'}")
        print("dry run: add --run to open them")
        return 0

    jsonl = version["dialogsJsonl"]
    before = element_count(s)
    catalogue = {"project": name, "surfer": version["version"], "date": time.strftime("%Y-%m-%d %H:%M"),
                 "elementsBefore": before, "skipped": [c["text"] for c in skipped], "commands": []}
    stopped = None
    for i, c in enumerate(todo, 1):
        cid = c["appCommandId"]
        entry = {"commandId": cid["commandId"], "developerId": cid.get("developerId", 0), "productId": cid.get("productId", 0),
                 "text": c["text"], "category": c["category"]}
        start = jsonl_size(jsonl)
        try:
            r = s.run_dialog_command(cid["commandId"], steps=CANCEL_ANY, developer_id=cid.get("developerId", 0),
                                     product_id=cid.get("productId", 0), timeout=6)
            entry["result"] = r.get("state")
        except SurferError as e:
            entry["result"] = "error"
            entry["error"] = str(e)
            if "still open" in str(e):
                stopped = f"dialog left open by {c['text']!r}"
        s.disarm()
        entry["dialogs"] = read_new(jsonl, start)
        catalogue["commands"].append(entry)
        print(f"[{i}/{len(todo)}] {c['text']}: {entry['result']}, {len(entry['dialogs'])} dialog(s)")
        if stopped:
            break
        if i % 20 == 0 and element_count(s) != before:
            stopped = f"element count changed after {c['text']!r}"
            break

    catalogue["elementsAfter"] = element_count(s)
    if catalogue["elementsAfter"] != before and not stopped:
        stopped = "element count changed"
    catalogue["stopped"] = stopped
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(a.out, f"census-{time.strftime('%Y%m%d-%H%M')}.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(catalogue, f, ensure_ascii=False, indent=1)
    seen = sum(1 for e in catalogue["commands"] if e["dialogs"])
    print(f"catalogue: {path}\n{seen}/{len(catalogue['commands'])} commands showed a dialog; stopped: {stopped}")
    return 1 if stopped else 0


if __name__ == "__main__":
    sys.exit(main())
