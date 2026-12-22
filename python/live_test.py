"""The live tests, one stage at a time, in the project dummy_project.py makes. Writes test-results/<time>.json and .md.

    python live_test.py --list
    python live_test.py --stage look              # Dialog Surfer only watches; outside.py opens and cancels
    python live_test.py --stage cancel            # Dialog Surfer closes dialogs, never confirms
    python live_test.py --stage confirm           # changes the dummy project
    python live_test.py --only P4                 # one test again

look and cancel stop at the first failure. confirm goes on as long as no dialog is left open. After every test the runner
checks from outside that no dialog is open, and cancels what is.
"""
from __future__ import annotations

import argparse
import json
import os
import sys
import tempfile
import threading
import time
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dummy_project as dummy  # noqa: E402
import outside  # noqa: E402
from dialog_surfer import StepFailed, Surfer, SurferError  # noqa: E402

LOG = os.path.join(tempfile.gettempdir(), "DialogSurfer.log")
MVO, STYLES, NEW_3D, OPEN = 1550, 1797, 19461, 515            # command ids, Archicad 30
TESTS: list[tuple[str, str, str, object]] = []


def test(stage: str, tid: str, what: str):
    def add(fn):
        TESTS.append((stage, tid, what, fn))
        return fn
    return add


def check(ok, text: str) -> None:
    if not ok:
        raise AssertionError(text)


class Live:
    def __init__(self, port: int):
        self.s = Surfer(port)
        self.pid = outside.pid_of_port(port)
        self.log_start = 0

    def log(self) -> str:
        with open(LOG, "rb") as f:
            f.seek(self.log_start)
            return f.read().decode("utf-8", "replace")

    def guid(self, name: str) -> str:
        return dummy.ids(self.s)[name]

    def open_only(self, command_id: int) -> dict:
        """Opens a dialog that Dialog Surfer must leave alone (the armed title matches nothing). Returns its window."""
        self.s.call("RunDialogCommand", {"commandId": command_id, "title": "DS look only", "press": "none", "timeoutMs": 1000})
        now = outside.wait(self.pid, lambda d: any(x["enabled"] for x in d))
        check(now, "no dialog opened")
        time.sleep(0.8)                                       # the add-on reads it 0.4 s after it opens
        return next(d for d in outside.dialogs(self.pid) if d["enabled"])

    def close_all(self) -> None:
        outside.rescue(self.pid)
        check(outside.wait(self.pid, lambda d: not d) is not None, "a dialog could not be closed from outside")

    def counts_agree(self) -> None:
        """Every opening event must report as many dialogs as levels, or one less while the new window is still being made."""
        import re
        lines = [x for x in self.log().splitlines() if "ModalStateIncreased" in x]
        check(lines, "no ModalStateIncreased in the log")
        for x in lines:
            m = re.search(r"depth=(\d+) dialogs=(\d+)", x)
            check(m, "no depth in the log line: is v0.4 loaded? " + x)
            check(int(m[1]) - int(m[2]) in (0, 1), "depth and dialogs disagree: " + x)

    def in_thread(self, command: str, params: dict | None):
        box: dict = {}

        def run():
            try:
                box["result"] = self.s.tapir(command, params, 60)
            except Exception as e:                            # noqa: BLE001 - shown in the report
                box["error"] = repr(e)
        t = threading.Thread(target=run, daemon=True)
        t.start()
        return t, box


def mvo(t: Live, name: str) -> dict:
    d = t.s.tapir("GetModelViewOptionDetails", {"modelViewOptions": [{"name": name}]})["modelViewOptionDetails"][0]
    check("modelViewOptions" in d, f"cannot read MVO {name!r}: {d}")
    return d["modelViewOptions"]


# --- look -------------------------------------------------------------------------------------------------------------
@test("look", "L1", "One dialog: read, left alone")
def l1(t: Live):
    d = t.open_only(MVO)
    check(d["title"] == "Model View Options", f"title {d['title']!r}")
    t.close_all()
    check("title=Model View Options" in t.log(), "the add-on did not log the dialog")
    t.counts_agree()


@test("look", "L2", "Dialog in a dialog: both levels seen, left alone")
def l2(t: Live):
    d = t.open_only(MVO)
    check(outside.press(d["hwnd"], "New..."), "no New... button")
    check(outside.wait(t.pid, lambda n: len(n) == 2), "the inner dialog did not open")
    time.sleep(0.8)
    t.close_all()
    check("title=New Model View Option" in t.log(), "the add-on did not log the inner dialog")
    t.counts_agree()


@test("look", "L3", "Tree and list rows: 3D Styles, Attribute Manager")
def l3(t: Live):
    for cid in (STYLES, t.s.find_command("Attribute Manager...")["commandId"]):
        t.open_only(cid)
        t.close_all()
    check("  | " in t.log(), "no rows in the log")
    return "rows logged: " + str(sum("  | " in x for x in t.log().splitlines()))


@test("look", "L4", "Archicad's own warning: seen as a prompt")
def l4(t: Live):
    th, box = t.in_thread("ShowAlert", {"alertType": "information", "title": "DS alert", "message": "Dialog Surfer test", "button1": "OK"})
    check(outside.wait(t.pid, bool), "no alert")
    time.sleep(0.8)
    t.close_all()
    th.join(5)
    check("windows dialog" in t.log() and "title=DS alert" in t.log(), "the add-on did not log the alert")


@test("look", "L5", "Settings dialogs with the settings hook on")
def l5(t: Live):
    before = dummy.fingerprint(t.s)
    for tool in ("Wall", "Object", "Slab"):
        th, box = t.in_thread("OpenSettingsDialog", {"elementType": tool})
        check(outside.wait(t.pid, bool), f"{tool}: no dialog")
        time.sleep(0.8)
        t.close_all()
        th.join(5)
        check(box.get("result", {}).get("cancelled") is True, f"{tool}: {box}")
    check("[hook]" in t.log(), "the settings hook logged nothing")
    check(not (c := dummy.changed_parts(before, dummy.fingerprint(t.s))), f"cancel changed {c}")


# --- cancel -----------------------------------------------------------------------------------------------------------
@test("cancel", "C1", "A field that does not exist: failed and cancelled")
def c1(t: Live):
    r = t.s.run_dialog_command(MVO, "Model View Options", [{"find": "No such button", "click": True}], press="accept")
    check(r["state"] == "failed", r)
    return r["message"]


@test("cancel", "C2", "Any dialog, Cancel (the census way)")
def c2(t: Live):
    r = t.s.run_dialog_command(STYLES, "*", press="cancel")
    check(r["state"] == "applied", r)


@test("cancel", "C3", "Dialog in a dialog, both cancelled")
def c3(t: Live):
    before = dummy.fingerprint(t.s)
    r = t.s.run_steps(MVO, [{"title": "Model View Options", "press": "cancel", "fields": [{"find": "New...", "click": True, "opens": True}]},
                            {"title": "New Model View Option", "nested": True, "press": "cancel", "fields": []}])
    check(not (c := dummy.changed_parts(before, dummy.fingerprint(t.s))), f"cancel changed {c}")
    return [(d.get("dialog"), d.get("state")) for d in r.get("dialogs", [])]


@test("cancel", "C4", "The inner step fails: both dialogs cancelled")
def c4(t: Live):
    try:
        t.s.run_steps(MVO, [{"title": "Model View Options", "press": "accept", "fields": [{"find": "New...", "click": True, "opens": True}]},
                            {"title": "New Model View Option", "nested": True, "press": "accept", "fields": [{"find": "Nope", "type": "x"}]}])
    except StepFailed as e:
        check("Nope" in str(e.dialogs), f"it failed before the inner step: {e} {e.dialogs}")
        return str(e)
    raise AssertionError("no failure reported")


@test("cancel", "C5", "Archicad's warnings: any-dialog Cancel, OK only by exact title")
def c5(t: Live):
    said = []
    for buttons, title, press, want in (({"button1": "Yes", "button2": "Cancel"}, "*", "cancel", 2), ({"button1": "OK"}, "*", "cancel", 1),
                                        ({"button1": "Yes", "button2": "No"}, "DS alert", "No", 2)):
        t.s.arm(title, press=press)
        r = t.s.tapir("ShowAlert", {"alertType": "warning", "title": "DS alert", "message": "Dialog Surfer test", **buttons}, 60)
        check(r.get("clickedButton") == want, f"{buttons} {press}: {r}")
        said.append(r["clickedButton"])
    return said


@test("cancel", "C6", "Windows file dialog (File > Open...), cancelled")
def c6(t: Live):
    r = t.s.run_dialog_command(OPEN, "*", press="cancel")
    check(r["state"] == "applied", r)
    return r.get("dialog")


@test("cancel", "C8", "Older dialogs that are not in Archicad's dialog list: Floor Plan Scale, Go to Story")
def c8(t: Live):
    for cid in (1537, 6404):
        r = t.s.run_dialog_command(cid, "*", press="cancel")
        check(r["state"] == "applied", r)


@test("cancel", "C7", "Refusals: misspelled key, wrong type, expired arm")
def c7(t: Live):
    for bad in ({"title": "X", "feilds": []}, {"title": "X", "fields": [{"item": 1, "check": "yes"}]}, {"title": "*", "press": "accept"}):
        try:
            t.s.call("Arm", bad)
        except SurferError:
            continue
        t.s.disarm()
        raise AssertionError(f"accepted: {bad}")
    t.s.arm("No such dialog", timeout_ms=500)
    time.sleep(1)
    check(t.s.call("GetLastResult")["state"] == "expired", "the arm did not expire")


# --- confirm ----------------------------------------------------------------------------------------------------------
@test("confirm", "P1", "A new 3D Document")
def p1(t: Live):
    r = t.s.new_3d_document("DS-T1", "Dialog Surfer test 1")
    check(r["state"] == "applied", r)
    names = [d["name"] for d in t.s.tapir("GetDatabases", {"types": ["DocumentFrom3D"]})["databases"]]
    check(any("Dialog Surfer test 1" in n for n in names), f"not in {names}")


@test("confirm", "P2", "Two new MVO combinations that differ in one option")
def p2(t: Live):
    t.s.new_model_view_options("DS MVO A")
    now = mvo(t, "DS MVO A")["zoneHideZoneStamp"]
    t.s.new_model_view_options("DS MVO B", {"Show Zone Stamps": now})             # "show" is the opposite of "hide"
    diff = dummy.difference(mvo(t, "DS MVO A"), mvo(t, "DS MVO B"))
    check(list(diff) == ["zoneHideZoneStamp"], f"differ in {diff}")
    return diff


@test("confirm", "P3", "Edit the first MVO combination until both are equal")
def p3(t: Live):
    t.s.edit_model_view_options("DS MVO A", {"Show Zone Stamps": not mvo(t, "DS MVO B")["zoneHideZoneStamp"]})
    check(not (d := dummy.difference(mvo(t, "DS MVO A"), mvo(t, "DS MVO B"))), f"still differ in {d}")


@test("confirm", "P4", "Switch the current 3D style, there and back")
def p4(t: Live):
    old = t.s.tapir("Get3DStyles")["currentStyleName"]
    for name in (*dummy.STYLES, old):
        t.s.set_current_3d_style(name)


@test("confirm", "P5", "Seven kinds of wall: the same check box by API (A) and by dialog (B)")
def p5(t: Live):
    ids, out, bad = dummy.ids(t.s), {}, []
    for kind in sorted({n[:-2] for n in ids if n.startswith("DS wall ")}):
        a, b = ids[kind + " A"], ids[kind + " B"]
        b0 = dummy.fields_of(t.s, b)
        want = not b0["inheritEndSurface"]
        if dummy.fields_of(t.s, a)["inheritEndSurface"] == want:    # left over from an earlier run
            t.s.set_fields([a], {"inheritEndSurface": not want})
        a0 = dummy.fields_of(t.s, a)
        try:
            t.s.set_fields([a], {"inheritEndSurface": want})
            by_api = dummy.difference(a0, dummy.fields_of(t.s, a))
        except SurferError as e:
            by_api = f"refused: {e}"
        try:
            t.s.edit_settings([b], "Wall", [{"find": "End Surfaces: Override using Adjoining Walls", "check": want}])
            by_dialog = dummy.difference(b0, dummy.fields_of(t.s, b))
        except SurferError as e:
            by_dialog = f"refused: {e}"
        out[kind] = {"api": by_api, "dialog": by_dialog}
        if by_api != by_dialog and not (isinstance(by_api, str) and isinstance(by_dialog, str)):
            bad.append(kind)
        if outside.dialogs(t.pid):
            raise AssertionError(f"{kind}: dialog left open; {out}")
    check(not bad, f"API and dialog disagree for {bad}: {out}")
    return out


@test("confirm", "P6", "Junction Order of a wall by Tapir: the dialog shows the same number")
def p6(t: Live):
    g = t.guid("DS wall slanted B")
    before = dummy.fields_of(t.s, g)
    want = 9 if before["sequence"] != 5100 else 3
    t.s.set_junction_order([g], want)
    with t.s.live_settings([g], "Wall") as d:
        shown = d.item(20452, 15)["text"]
    check(shown == str(want), f"the dialog shows {shown}, not {want}")
    return [before["sequence"], want]


@test("confirm", "P7", "Settings hook: wall height by API (A) and inside the open dialog (B)")
def p7(t: Live):
    ids = dummy.ids(t.s)
    a, b = ids["DS wall trapezoid A"], ids["DS wall trapezoid B"]
    b0 = dummy.fields_of(t.s, b)
    t.s.set_fields([a], {"height": b0["height"], "visibility.showRelAbove": b0["visibility.showRelAbove"]})
    a0, want = dummy.fields_of(t.s, a), 3.5 if b0["height"] != 3.5 else 3.0
    t.s.set_fields([a], {"height": want})
    t.s.edit_settings([b], "Wall", [], element=[{"field": "height", "real": want}])
    da, db = dummy.difference(a0, dummy.fields_of(t.s, a)), dummy.difference(b0, dummy.fields_of(t.s, b))
    check(da.get("height") == db.get("height") and "height" in db, f"API {da}, hook {db}")
    return {"api": da, "hook": db}                           # the dialog may also update showRelAbove, which follows the height


# --- pick: every kind of control, on twins; the API says what really changed ---------------------------------------------
def changed_by(t: Live, name: str, tool: str, fields: list[dict], other: dict) -> dict:
    """Sets the value; when it was set already (an earlier run), the other value, so that a change must show."""
    g = t.guid(name)
    for last in (fields[-1], {**{k: v for k, v in fields[-1].items() if k in ("find", "panel", "item")}, **other}):
        before = dummy.fields_of(t.s, g)
        t.s.edit_settings([g], tool, fields[:-1] + [last])
        if diff := dummy.difference(before, dummy.fields_of(t.s, g)):
            return diff
    return {}


@test("pick", "K1", "Pop-up list: Relation To Zones")
def k1(t: Live):
    diff = changed_by(t, "DS wall basic B", "Wall", [{"find": "Relation To Zones", "chooseIndex": 1}], {"chooseIndex": 2})
    check("zoneRel" in diff, diff)
    return diff


@test("pick", "K2", "Picker with a list: reference line")
def k2(t: Live):
    diff = changed_by(t, "DS wall basic B", "Wall", [{"panel": 20450, "item": 40, "chooseIndex": 3}], {"chooseIndex": 1})
    check("referenceLineLocation" in diff, diff)
    return diff


@test("pick", "K3", "Icon strip: basic to composite")
def k3(t: Live):
    diff = changed_by(t, "DS wall basic B", "Wall", [{"panel": 20450, "item": 16, "chooseIndex": 2}], {"chooseIndex": 1})
    check("modelElemStructureType" in diff, diff)
    return diff


def pick_there(t: Live, name: str, panel: int, item: int, wanted: tuple[str, str], first: list[dict] = []) -> dict:
    """Picks the one of the two names that is not set now; every name must come back exactly."""
    g = t.guid(name)
    with t.s.live_settings([g], "Wall") as d:
        if first:
            d.do(*first)
        now = d.item(panel, item)["text"]
        r = d.pick(panel, item, next(w for w in wanted if w != now))
        d.ok()
    with t.s.live_settings([g], "Wall") as d:                  # opened again: it was kept
        kept = d.item(panel, item)["text"]
        d.cancel()
    check(kept == r["now"], f"picked {r['now']}, kept {kept}")
    return r


@test("pick", "K4", "Material by exact name, from another folder")
def k4(t: Live):
    g = t.guid("DS wall curved B")
    before = dummy.fields_of(t.s, g)
    r = pick_there(t, "DS wall curved B", 20450, 17, ("Insulation - Fiber Soft", "Concrete - Structural"))
    diff = dummy.difference(before, dummy.fields_of(t.s, g))
    check("buildingMaterial" in diff, diff)
    return [r, diff]


@test("pick", "K9", "Layer by exact name")
def k9(t: Live):
    return pick_there(t, "DS wall curved B", 20182, 2, ("Finish - Wall", "Structural - Bearing"))


@test("pick", "K10", "Surface override: switch it on, then a surface by exact name")
def k10(t: Live):
    return pick_there(t, "DS wall slanted B", 20452, 4, ("Brick - Red", "Brick - Brown"), [{"panel": 20452, "item": 2, "check": True}])


@test("pick", "K11", "A name that does not exist: refused, wall unchanged")
def k11(t: Live):
    g = t.guid("DS wall curved B")
    before = dummy.fields_of(t.s, g)
    with t.s.live_settings([g], "Wall") as d:
        try:
            d.pick(20450, 17, "Insulation - Fib")
        except StepFailed as e:
            said = str(e)
        else:
            raise AssertionError("a near match was accepted")
        d.cancel()
    check(not dummy.difference(before, dummy.fields_of(t.s, g)), "the wall changed")
    return said


@test("pick", "K5", "Table value in a folded section: uncut line pen")
def k5(t: Live):
    diff = changed_by(t, "DS wall slanted B", "Wall", [{"panel": 20451, "item": 32, "row": "Uncut Line Pen"}, {"panel": 20451, "item": 3, "type": "5"}], {"type": "7"})
    check(diff, "no field changed")
    return diff


@test("pick", "K6", "Angle and mirror of an object")
def k6(t: Live):
    diff = changed_by(t, "DS object B", "Object", [{"panel": 20950, "item": 30, "type": "45"}], {"type": "30"})
    check("angle" in diff, diff)
    return diff


@test("pick", "K7", "Live: twelve looks and changes in one opening, then Cancel")
def k7(t: Live):
    g = t.guid("DS wall composite B")
    before, start, texts = dummy.fields_of(t.s, g), time.time(), []
    with t.s.live_settings([g], "Wall") as d:
        for n in range(3, 15):
            d.do({"find": "Junction Order", "type": str(n)})
            texts.append(next(i["text"] for i in d.find("Junction Order") if "Edit" in i["class"] and "Spin" not in i["class"]))
        try:
            d.do({"find": "Nope", "click": True})
        except StepFailed:
            pass
        else:
            raise AssertionError("a wrong name was accepted")
        check(d.open, "a failed command closed the dialog")
        d.cancel()
    check(texts == [str(n) for n in range(3, 15)], texts)
    check(not dummy.difference(before, dummy.fields_of(t.s, g)), "cancel changed the wall")
    return f"{time.time() - start:.1f} s for 13 commands"


@test("pick", "K8", "Another object from the library browser")
def k8(t: Live):
    g = t.guid("DS object B")
    before = dummy.fields_of(t.s, g)
    with t.s.live_settings([g], "Object") as d:
        items = next(i for i in d.items if i["panel"] == 20187 and i["item"] == 18)
        check(items.get("rows"), "the library list gives no names")
        now = next(i["text"] for i in d.items if i["panel"] == 20203 and i["item"] == 4)
        name = next(r for r in items["rows"] if r and r != now)
        d.do({"panel": 20187, "item": 18, "rowIndex": items["rows"].index(name) + 1})
        d.ok()
    diff = dummy.difference(before, dummy.fields_of(t.s, g))
    check("libInd" in diff, f"{now} -> {name}: {diff}")
    return [now, name, diff.get("libInd")]


# --- running ----------------------------------------------------------------------------------------------------------
# --- project settings that no function reaches ------------------------------------------------------------------------

@test("project", "S1", "A new renovation filter is really saved, the active one stays")
def s1(t: Live):
    get = lambda: t.s.tapir("GetRenovationFilters")
    before, name = get(), f"DS Filter {time.strftime('%H%M%S')}"
    t.s.new_renovation_filter(name, before["renovationFilters"][0]["name"], new="Hide")
    after = get()
    check(name in [f["name"] for f in after["renovationFilters"]], "not in the list")
    check(after["activeRenovationFilterId"] == before["activeRenovationFilterId"], "the active filter changed")
    return name


@test("project", "S3", "Take the texture off a surface")
def s3(t: Live):
    ids = [{"attributeId": a["attributeId"]} for a in t.s.tapir("GetAttributesByType", {"attributeType": "Surface"})["attributes"]]
    name = next(x["name"] for x in t.s.tapir("GetSurfaces", {"attributeIds": ids})["surfaces"] if x.get("texture", {}).get("name"))
    return t.s.remove_surface_texture(name)


@test("project", "S4", "Tapir's auto close on: said plainly, nothing done")
def s4(t: Live):
    t.s.tapir("SetDialogAutoClose", {"enabled": True})
    try:
        t.s.new_3d_document("AC", "auto close")
    except SurferError as e:
        check("auto close" in str(e), str(e))
        return str(e)
    finally:
        t.s.tapir("SetDialogAutoClose", {"enabled": False})
    raise AssertionError("no error")


def run(t: Live, tests: list) -> list[dict]:
    out = []
    for stage, tid, what, fn in tests:
        t.log_start = os.path.getsize(LOG) if os.path.exists(LOG) else 0
        rec = {"id": tid, "stage": stage, "what": what, "ok": True}
        start = time.time()
        t.s.tapir("ChangeWindow", {"windowType": "FloorPlan"})    # P1 leaves its new 3D Document in front
        try:
            note = fn(t)
            if note:
                rec["note"] = note
        except Exception as e:                                # noqa: BLE001 - every failure belongs in the report
            rec.update(ok=False, error=f"{type(e).__name__}: {e}")
            if not isinstance(e, (AssertionError, SurferError)):
                rec["trace"] = traceback.format_exc()
        if left := outside.dialogs(t.pid):
            rec.update(ok=False, leftOpen=[d["title"] for d in left], rescued=outside.rescue(t.pid))
        rec["seconds"] = round(time.time() - start, 1)
        if not rec["ok"]:
            rec["log"] = t.log()[-6000:]
        out.append(rec)
        print(f"{'ok  ' if rec['ok'] else 'FAIL'} {tid} {what} ({rec['seconds']} s)" + (f"\n     {rec.get('error', '')}" if not rec["ok"] else ""), flush=True)
        if outside.dialogs(t.pid):
            print("STOPPED: a dialog is still open. Press Cancel in Archicad.")
            break
        if not rec["ok"] and stage in ("look", "cancel"):
            print(f"STOPPED: nothing after a failure in {stage!r}.")
            break
        try:
            t.s.disarm()
        except SurferError as e:
            print("STOPPED:", e)
            break
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=19723)
    ap.add_argument("--stage", choices=["look", "cancel", "confirm", "pick", "project"], action="append")
    ap.add_argument("--only", help="test ids, comma separated")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    only = a.only.split(",") if a.only else None
    tests = [x for x in TESTS if (x[1] in only if only else x[0] in (a.stage or []))]
    if a.list or not tests:
        for stage, tid, what, _ in TESTS:
            print(f"{stage:<8} {tid}  {what}")
        return 0
    t = Live(a.port)
    if open_now := outside.dialogs(t.pid):
        print("close this dialog first:", [d["title"] for d in open_now])
        return 2
    dummy.require_dummy(t.s)
    version = t.s.require_version()
    if t.s.tapir("GetDialogAutoClose").get("enabled"):
        print("Tapir's dialog auto-close is on: switch it off first, it would answer the dialogs")
        return 2
    results = run(t, tests)
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "test-results")
    os.makedirs(folder, exist_ok=True)
    path = os.path.join(folder, time.strftime("%Y%m%d-%H%M%S") + "-" + ("-".join(a.stage) if a.stage else "only"))
    with open(path + ".json", "w", encoding="utf-8") as f:
        json.dump({"version": version, "results": results}, f, ensure_ascii=False, indent=1, default=str)
    with open(path + ".md", "w", encoding="utf-8") as f:
        f.write(f"# Live test, Dialog Surfer {version}\n\n| Test | What | Result |\n|---|---|---|\n")
        for r in results:
            text = str(r.get("error") or r.get("note") or "").replace("|", "\\|").replace("\n", " ")[:600]
            f.write(f"| {r['id']} | {r['what']} | {'ok' if r['ok'] else '**failed**'} {text} |\n")
    failed = [r["id"] for r in results if not r["ok"]]
    print(f"{len(results) - len(failed)}/{len(tests)} ok; failed: {failed or 'none'}; report: {os.path.relpath(path)}.md")
    return 1 if failed or len(results) < len(tests) else 0


if __name__ == "__main__":
    sys.exit(main())
