"""Census: open every Archicad menu command that opens a dialog, record the dialog, press Cancel.

Writes catalogue/census-<date>.json (per command its dialogs: title, panels, items, labels, values, rows) and next to it
a coverage table for people (.md): per dialog what can be read, what can be filled and what is still dark.
Use it to see which dialogs Dialog Surfer can read and fill, and to write recipes by label instead of item id.

    python census.py --list                                 # the segments
    python census.py --segment views                        # dry run: lists what it would open
    python census.py --segment views --run                  # opens and cancels each dialog of that segment
    python census.py --coverage catalogue/census-....json   # only rewrites the table, without Archicad

Safety:
- Runs only when the open project's name contains --project (default "test"). Never on a production file.
- Every dialog is cancelled, never accepted (Dialog Surfer allows the "any dialog" arm only with Cancel).
- Commands control_map.py marks "avoid", context menu commands (they need a clicked item), and any whose text says quit, close, new, open, save, merge, publish, delete,
  purge, reset, remove, clean or send, are skipped unless --include names them.
- The project snapshot (elements, attributes, MVO, 3D styles, graphic overrides, preferences, tool defaults) is compared every
  10 commands and at the end; the run stops when it changes or a dialog stays open. A stuck dialog is cancelled from outside.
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
import control_map  # noqa: E402
import dummy_project as dummy  # noqa: E402
import outside  # noqa: E402
from dialog_surfer import Surfer, SurferError  # noqa: E402

CONTEXT = re.compile(r"context menu|toolbox", re.I)
SKIP_TEXT = re.compile(r"quit|exit|close|\bnew\b|open|save|merge|publish|delete|purge|reset|remove|clean|send|receive|"
                       r"reserve|release|sign (in|out)|log ?in|log ?out|update|install|edit database|^about |license|bimcloud|shared scripts|climate data|^elements\.\.\.|^property objects|ifc project manager|roof wizard|create an? |create (collar|multiple|tie)|link property objects|import|export|extract|dump|convert|connection", re.I)
# Tools whose settings dialog Tapir can open (segment "tools"); seen live 2026-12-22, all closed with Cancel.
TOOLS = ["Wall", "Slab", "Column", "Beam", "Roof", "Shell", "Mesh", "Morph", "Object", "Lamp", "Zone", "Window", "Door", "Skylight", "Opening",
         "CurtainWall", "Stair", "Railing", "Dimension", "RadialDimension", "LevelDimension", "AngleDimension", "Text", "Label", "Hatch",
         "Line", "PolyLine", "Arc", "Spline", "Hotspot", "Picture", "Drawing", "CutPlane", "Elevation", "InteriorElevation", "Detail",
         "Worksheet", "ChangeMarker", "Camera"]
CANCEL_ANY = [{"title": "*", "press": "cancel"}] * 3    # a dialog may open a second or third one


def tapir(s: Surfer, command: str, params: dict | None = None) -> dict:
    return s.tapir(command, params)


def snapshot(s: Surfer) -> dict | None:
    try:
        return dummy.fingerprint(s)
    except (SurferError, KeyError, OSError):
        return None                                         # Archicad does not answer: a dialog is open


def back_to_plan(s: Surfer, pid: int = 0) -> str:
    """Some commands switch to another window; settings then read differently. Returns the window that was in front, or ""."""
    waited = ""
    try:
        s.version()
    except SurferError as e:
        if pid and "user input" in str(e):                        # it waits for a click in the model
            outside.escape(pid)
            time.sleep(1)
            waited = "waits for a click"
    except OSError:
        return "no answer"
    try:
        now = s.tapir("GetCurrentWindowType").get("currentWindowType", "list window")
        if now != "FloorPlan":
            s.tapir("ChangeWindow", {"windowType": "FloorPlan"})
            return now
    except (SurferError, OSError):
        return "no answer"
    return waited


def plan(cs: list[dict], segment: str) -> tuple[list[dict], list[dict]]:
    """(to open, skipped) of the dialog commands of a segment, each text once."""
    todo, skipped, seen = [], [], set()
    for c in cs:
        if not control_map.opens_dialog(c) or control_map.segment_of(c) != segment or CONTEXT.search(c["category"]):
            continue
        text = c["text"].strip()
        if control_map.route_of(c)[0] == "avoid" or SKIP_TEXT.search(text):
            skipped.append(c)
        elif text not in seen:
            seen.add(text)
            todo.append(c)
    return todo, skipped


def open_tool(s: Surfer, tool: str) -> dict:
    s.call("Arm", {"steps": CANCEL_ANY, "timeoutMs": 8000})
    s.tapir("OpenSettingsDialog", {"elementType": tool}, 40)
    return s.call("GetLastResult")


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


# --- coverage: the same catalogue as a table for people ---------------------------------------------------------------
PASSIVE = re.compile(r"Text$|Separator|Splitter|GroupBox|RollDown|SimpleTab|TabControl|IconItem|Button$", re.I)
WRITABLE = re.compile(r"Edit|Check|Radio|PopUp$|Slider|ListBox|TreeView", re.I)


def item_state(it: dict) -> str | None:
    """"fill" (readable, and of a kind Dialog Surfer can set), "read", "dark" (nothing read), or None for texts, buttons
    and hidden items. An empty text field counts as readable: empty is its value."""
    cls = it.get("class", "").split("::")[-1]
    if it.get("visible") is False or PASSIVE.search(cls):
        return None
    has_value = "val" in it or bool(it.get("text") or it.get("rows"))
    if re.search(r"ListBox|TreeView", cls):
        return "fill" if has_value else "dark"
    if WRITABLE.search(cls):
        return "fill"
    return "read" if has_value else "dark"


def coverage(catalogue: dict) -> str:
    dialogs: dict[str, dict] = {}
    silent = []
    for c in catalogue["commands"]:
        if not c.get("dialogs"):
            silent.append(f"{c['text']} ({c.get('error') or c.get('result')})")
        for d in c.get("dialogs", []):
            row = dialogs.setdefault(d.get("title") or "(no title)", {"commands": [], "fill": 0, "read": 0, "dark": {}, "windows": False})
            first = not row["commands"]
            if c["text"] not in row["commands"]:
                row["commands"].append(c["text"])
            row["windows"] = row["windows"] or d.get("kind") == "windows"
            if not first:
                continue                                    # counted once, however many commands open it
            for it in d.get("items", []):
                state = item_state(it)
                if state == "dark":
                    row["dark"][it["class"]] = row["dark"].get(it["class"], 0) + 1
                elif state:
                    row[state] += 1

    def cell(text: str) -> str:
        return text.replace("|", "\\|").replace("\n", " ")

    out = ["# Dialog coverage", "",
           f"Dialog Surfer {catalogue.get('surfer')}, {catalogue.get('date')}. {len(dialogs)} dialogs from {len(catalogue['commands'])} commands; "
           f"{len(catalogue.get('skipped', []))} commands skipped for safety.", "",
           "*Fill*: read, and of a kind that can be set (whether Archicad accepts it is only proven by a recipe). *Read*: value only. "
           "*Dark*: a visible control that gave nothing.", "",
           "| Dialog | Opened by | Fill | Read | Dark |", "|---|---|---|---|---|"]
    for title, r in sorted(dialogs.items(), key=lambda kv: -sum(kv[1]["dark"].values())):
        dark = ", ".join(f"{n} {cls}" for cls, n in sorted(r["dark"].items(), key=lambda kv: -kv[1])) or "0"
        if r["windows"]:
            dark = "(Windows dialog)"
        out.append(f"| {cell(title)} | {cell(', '.join(r['commands']))} | {r['fill']} | {r['read']} | {cell(dark)} |")
    if silent:
        out += ["", "## Commands that showed no dialog", ""] + [f"- {t}" for t in silent]
    if catalogue.get("stopped"):
        out += ["", f"**The run stopped early:** {catalogue['stopped']}"]
    return "\n".join(out) + "\n"


def write_coverage(catalogue: dict, json_path: str) -> str:
    path = os.path.splitext(json_path)[0] + "-coverage.md"
    with open(path, "w", encoding="utf-8") as f:
        f.write(coverage(catalogue))
    return path


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=19723)
    ap.add_argument("--project", default="dialog surfer test", help="the open project's name must contain this")
    ap.add_argument("--segment", choices=[k for k, _ in control_map.SEGMENTS])
    ap.add_argument("--list", action="store_true", help="the segments and how many dialogs each opens")
    ap.add_argument("--run", action="store_true", help="open the dialogs (default: dry run)")
    ap.add_argument("--include", default="", help="regex of command texts to open even though skipped")
    ap.add_argument("--greyed", action="store_true", help="also commands Archicad lists as greyed out (add-ons it has not started yet)")
    ap.add_argument("--limit", type=int, default=0, help="stop after this many commands")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "catalogue"))
    ap.add_argument("--coverage", default="", metavar="JSON", help="write the coverage table of an existing catalogue and stop")
    a = ap.parse_args()
    if a.coverage:
        with open(a.coverage, encoding="utf-8") as f:
            print(write_coverage(json.load(f), a.coverage))
        return 0

    if a.list or not a.segment:
        cs = control_map.commands()
        for key, title in control_map.SEGMENTS:
            todo, skipped = plan(cs, key)
            extra = f" + {len(TOOLS)} tool settings" if key == "tools" else ""
            print(f"{key:<12} {title:<42} {len(todo)} to open{extra}, {len(skipped)} skipped")
        return 0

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

    todo, skipped = plan(tapir(s, "GetAppCommands")["appCommands"], a.segment)
    if a.include:
        chosen = [c for c in skipped if re.search(a.include, c["text"], re.I)]
        todo, skipped = todo + chosen, [c for c in skipped if c not in chosen]
    disabled = [] if a.greyed else [c for c in todo if not c["isEnabled"]]
    todo = [c for c in todo if c["isEnabled"] or a.greyed]
    if a.segment == "tools":
        todo = [{"tool": t, "text": f"{t} settings", "category": "tool settings", "isEnabled": True,
                 "appCommandId": {"commandId": 0}} for t in TOOLS] + todo
    if a.limit:
        todo = todo[: a.limit]
    print(f"{name}, {a.segment}: {len(todo)} dialogs to open, {len(skipped)} skipped, {len(disabled)} not enabled now")
    if not a.run:
        for c in todo:
            print(f"  {c['appCommandId']['commandId']:>6}  {c['category']:<28} {c['text']}")
        print("dry run: add --run to open them")
        return 0

    jsonl = version["dialogsJsonl"]
    back_to_plan(s)
    before = snapshot(s)
    pid = outside.pid_of_port(a.port)
    catalogue = {"project": name, "surfer": version["version"], "date": time.strftime("%Y-%m-%d %H:%M"),
                 "segment": a.segment, "notEnabled": [c["text"] for c in disabled], "skipped": [c["text"] for c in skipped], "commands": []}
    stopped = None
    for i, c in enumerate(todo, 1):
        cid = c["appCommandId"]
        entry = {"commandId": cid["commandId"], "developerId": cid.get("developerId", 0), "productId": cid.get("productId", 0),
                 "text": c["text"], "category": c["category"]}
        start = jsonl_size(jsonl)
        try:
            r = open_tool(s, c["tool"]) if "tool" in c else s.run_dialog_command(cid["commandId"], steps=CANCEL_ANY, developer_id=cid.get("developerId", 0),
                                     product_id=cid.get("productId", 0), timeout=6)
            entry["result"] = r.get("state")
        except (SurferError, OSError) as e:
            entry["result"] = "error"
            entry["error"] = str(e)
        if outside.dialogs(pid):                            # what the add-on left open is cancelled from outside and noted
            entry["rescued"] = outside.rescue(pid)
            if outside.dialogs(pid):
                stopped = f"dialog left open by {c['text']!r}: press Cancel in Archicad"
        if window := back_to_plan(s, pid):
            entry["window"] = window
        try:
            s.disarm()
        except SurferError as e:                            # Archicad refuses every command while a dialog is open
            stopped = stopped or f"no answer after {c['text']!r}: {e}"
        entry["dialogs"] = read_new(jsonl, start)
        catalogue["commands"].append(entry)
        print(f"[{i}/{len(todo)}] {c['text']}: {entry['result']}, {len(entry['dialogs'])} dialog(s)")
        if stopped:
            break
        if i % 10 == 0 or i == len(todo):
            now = snapshot(s)
            changed = dummy.changed_parts(before, now) if now is not None else ["no answer"]
            if changed:
                catalogue["changed"] = changed
                stopped = f"the project changed in the last {(i - 1) % 10 + 1} commands: {changed}"
                break
    catalogue["stopped"] = stopped
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(a.out, f"{a.segment}-{time.strftime('%Y%m%d-%H%M')}.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(catalogue, f, ensure_ascii=False, indent=1)
    seen = sum(1 for e in catalogue["commands"] if e["dialogs"])
    print(f"coverage: {write_coverage(catalogue, path)}")
    print(f"catalogue: {path}\n{seen}/{len(catalogue['commands'])} commands showed a dialog; stopped: {stopped}")
    return 1 if stopped else 0


if __name__ == "__main__":
    sys.exit(main())
