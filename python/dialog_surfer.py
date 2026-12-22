"""Client for the Dialog Surfer Archicad add-on. Standard library only.

Dialog Surfer registers JSON commands in the namespace "DialogSurfer" on Archicad's own JSON port (19723 and up),
so anything that can talk to Archicad can drive a dialog: this module, a Tapir script, the official Archicad MCP
server, your own MCP server. The caller asks for the result ("make a 3D Document called X"), not for a dialog.

    from dialog_surfer import Surfer
    s = Surfer(19723)
    s.new_3d_document("FDOC-ISO1", "Isometric front-left")   # opens, fills and confirms "New 3D Document"

While a modal dialog is open Archicad answers every JSON call with error 4001, Dialog Surfer's included. So
run_dialog_command posts the command, waits until Archicad answers again, then reads GetLastResult.

Recipes (new_model_view_options, set_current_3d_style, ...) need Dialog Surfer 0.4 and Tapir 3.1. Every failure is a
SurferError subclass an agent can act on; see the classes below.
"""
from __future__ import annotations

import threading
import tempfile
import os
import json
import re
import time
import urllib.request

NAMESPACE = "DialogSurfer"
MIN_VERSION = (0, 4)

# What the dialog recipes rely on. "confirm live" = not seen on a running Archicad yet: check with ReadOpenWindows /
# a census, or pass the right value as an argument of the recipe.
MVO_COMMAND_TEXT = "Model View Options..."   # seen live 2026-12-22 (English Archicad 30), like the ones below
MVO_TITLE = "Model View Options"             # seen: probe-results/2026-12-21-layers-mvo-tabs.log
MVO_NEW_BUTTON = "New..."                    # seen: same log, item 3 (DG::Button)
MVO_LIST = "class:ListBox"                   # seen: item 2 is DG::MultiSelListBox; confirm live that find takes the part
NEW_NAME_TITLE = "New Model View Option"     # seen
NEW_NAME_EDIT = "class:Edit"                 # seen: its only edit is the name
STYLES_COMMAND_TEXT = "3D Styles..."         # seen
STYLES_TITLE = "3D Styles"                   # seen
STYLES_LIST = "class:ListBox"                # seen from outside as a ListBox; its DG class: confirm live


CANCEL_GRACE = 25    # seconds: past its time limit Dialog Surfer cancels the dialog itself, so wait for that


class SurferError(RuntimeError):
    """Base of every Dialog Surfer failure."""


class NotInstalled(SurferError):
    """Dialog Surfer is not loaded: install the add-on (Options > Add-On Manager) and restart Archicad."""


class TooOld(SurferError):
    """Dialog Surfer is older than 0.4 (no find/click/check/type/row/choose, no nested steps): update the add-on."""


class CommandNotEnabled(SurferError):
    """The menu command cannot run now: it needs a selection, another window, or Archicad did not take it."""


class DialogMismatch(SurferError):
    """A dialog did not match the arm (wrong title, none in time) or one is still open / already open. Close it by hand."""


class StepFailed(SurferError):
    """A step failed; the dialog was cancelled, nothing was confirmed. .message and .dialogs say where."""

    def __init__(self, message: str, dialogs: list | None = None):
        super().__init__(message)
        self.message = message
        self.dialogs = dialogs or []


class RecipeRefused(SurferError):
    """A recipe refused up front (name already exists, no such style ...): nothing was changed."""


def _message(err) -> str:
    return str(err.get("message", err)) if isinstance(err, dict) else str(err)


def classify(text: str) -> SurferError:
    """Maps an error text of Archicad or of the add-on (v0.4.0) to the error class an agent can act on."""
    low = text.lower()
    if "registered add-on command" in low or "namespace" in low or "unknown command" in low or ("not found" in low and "command" in low):  # confirm live
        return NotInstalled(text)
    if "not enabled now" in low or "did not take the command" in low:
        return CommandNotEnabled(text)
    if "dialog is already open" in low or "modal dialog" in low or "4001" in low:
        return DialogMismatch(text)
    return SurferError(text)


def normal_text(text: str) -> str:
    """Menu text for comparing: shortcut after a tab and & dropped, ellipsis unified, case and spaces ignored."""
    t = text.split("\t", 1)[0].replace("\u2026", "...").replace("&", "")
    return re.sub(r"\s+", " ", t).strip().casefold()


class Live:
    """One open dialog, many commands: read it, change it, look again, then ok() or cancel().

        with s.live_settings([guid], "Wall") as d:
            d.do({"find": "Junction Order", "type": "9"})
            print(d.find("Reference Line"))
            d.ok()                                            # without ok() leaving the block cancels

    A dialog opened by a click (a material picker) becomes the current one; .title and .items show it.
    """

    def __init__(self, start, timeout: float = 15):
        folder = tempfile.gettempdir()
        self._in, self._out = os.path.join(folder, "DialogSurfer.live.json"), os.path.join(folder, "DialogSurfer.live.out.json")
        self.timeout, self._id, self.open, self.title, self.items = timeout, 0, False, "", []
        self._done: dict = {}

        def run():
            try:
                self._done["result"] = start()
            except Exception as e:                            # noqa: BLE001 - raised again in _wait
                self._done["error"] = e
        self._thread = threading.Thread(target=run, daemon=True)
        self._thread.start()
        self._wait()

    def _wait(self, timeout: float | None = None) -> dict:
        end = time.monotonic() + (timeout or self.timeout)
        while time.monotonic() < end:
            try:
                with open(self._out, encoding="utf-8") as f:
                    r = json.load(f)
            except (OSError, ValueError):
                r = None
            if r is not None:                                 # gone at once: a file held open here cannot be replaced, and the answer was lost
                try:
                    os.remove(self._out)
                except OSError:
                    pass
            if r and r["id"] == self._id:
                self.open, self.title = r["open"], r["dialog"]
                self.items = r["items"] or self.items
                return r
            if "error" in self._done:
                raise self._done["error"]
            time.sleep(0.05)
        raise SurferError("the live dialog does not answer")

    def do(self, *fields: dict, press: str = "none") -> dict:
        """Runs the fields in the current dialog. Raises StepFailed when one fails; the dialog stays open."""
        self._id += 1
        with open(self._in + ".tmp", "w", encoding="utf-8") as f:
            json.dump({"id": self._id, "fields": list(fields), "press": press}, f, ensure_ascii=False)
        os.replace(self._in + ".tmp", self._in)
        r = self._wait()
        if not r["ok"]:
            raise StepFailed(r["message"], [r["dialog"]])
        return r

    def find(self, text: str) -> list[dict]:
        """The items whose label, text or class contains this."""
        low = text.lower()
        return [i for i in self.items if any(low in str(i.get(k, "")).lower() for k in ("label", "text", "class"))]

    def item(self, panel: int, item: int) -> dict | None:
        return next((i for i in self.items if i["panel"] == panel and i["item"] == item), None)

    def pick(self, panel: int, item: int, name: str) -> dict:
        """Picks exactly this name through the picker a button opens (building material, layer, surface).

        Never a near match. The button must show the name afterwards, else StepFailed: a picker closes on the click,
        so only that proves what was taken. Unknown name: StepFailed with the names the search did find.
        """
        same = lambda a: a.strip().lower() == name.strip().lower()
        home, before = self.title, self.item(panel, item)
        if before is None:
            raise StepFailed(f"item {panel}/{item} not found", [home])
        if same(before["text"]):
            return {"was": before["text"], "now": before["text"]}
        self.do({"panel": panel, "item": item, "click": True})
        lists = lambda: [i for i in self.items if "ListBox" in i["class"] and i.get("visible", True)]
        end = time.monotonic() + 5
        while self.title == home or not lists():
            if time.monotonic() > end:
                raise StepFailed(f"no picker opened from {panel}/{item}", [self.title])
            time.sleep(0.3)
            self.do()
        try:
            search = next(i for i in self.items if "Edit" in i["class"] and i.get("visible", True))
            self.do({"panel": search["panel"], "item": search["item"], "type": name})
            names: list[str] = []
            end = time.monotonic() + 3
            while time.monotonic() < end:
                self.do()
                rows = [[c for c in r.split("\t") if c and "%#" not in c] for r in (lists()[-1].get("rows") or [])]
                names = [r[0] for r in rows if r]
                if any(same(n) for n in names):
                    break
                time.sleep(0.3)
            hits = [n for n in names if same(n)]
            if len(hits) != 1:
                raise StepFailed(f"{len(hits)} entries are called {name!r}; the search shows {names[:20]}", [self.title])
            box = lists()[-1]
            self.do({"panel": box["panel"], "item": box["item"], "row": hits[0]})
            time.sleep(0.4)
            self.do()
            if self.title != home:
                raise StepFailed(f"{name!r} is a folder or cannot be picked", [self.title])
        except (SurferError, StopIteration):
            if self.open and self.title != home:
                self.do(press="cancel")
                time.sleep(0.4)
                self.do()
            raise
        now = self.item(panel, item)
        if now is None or not same(now["text"]):
            raise StepFailed(f"asked for {name!r}, the button shows {now and now['text']!r}", [home])
        return {"was": before["text"], "now": now["text"]}

    def ok(self) -> dict:
        r = self.do(press="accept")
        self._thread.join(3)
        return r

    def cancel(self) -> dict:
        r = self.do(press="cancel")
        self._thread.join(3)
        return r

    def __enter__(self) -> "Live":
        return self

    def __exit__(self, *_) -> None:
        for _ in range(4):                                    # a picker may lie on top
            if not self.open:                                 # the last one closed: is there another under it?
                keep, self.timeout = self.timeout, 1.5
                try:
                    self.do()
                except SurferError:
                    pass
                self.timeout = keep
            if not self.open:
                break
            try:
                self.cancel()
            except SurferError:
                break                                         # after a minute the add-on cancels by itself
        self._thread.join(3)


class Surfer:
    def __init__(self, port: int = 19723, host: str = "127.0.0.1"):
        self.url = f"http://{host}:{port}"

    # --- transport -------------------------------------------------------------------------------------------------
    def _post(self, body: dict, timeout: float = 30) -> dict:
        req = urllib.request.Request(self.url, json.dumps(body).encode(), {"Content-Type": "application/json"})
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return json.loads(r.read().decode("utf-8"))

    def call(self, command: str, params: dict | None = None) -> dict:
        """One Dialog Surfer command through API.ExecuteAddOnCommand."""
        cmd = {"addOnCommandId": {"commandNamespace": NAMESPACE, "commandName": command}}
        if params:
            cmd["addOnCommandParameters"] = params
        r = self._post({"command": "API.ExecuteAddOnCommand", "parameters": cmd})
        if not r.get("succeeded"):
            raise classify(_message(r.get("error", r)))
        out = r["result"]["addOnCommandResponse"]
        if out.get("succeeded") is False:
            raise classify(_message(out.get("error", out)))
        return out

    def tapir(self, command: str, params: dict | None = None, timeout: float = 30) -> dict:
        """One Tapir command (namespace TapirCommand) through API.ExecuteAddOnCommand."""
        cmd = {"addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command}}
        if params:
            cmd["addOnCommandParameters"] = params
        r = self._post({"command": "API.ExecuteAddOnCommand", "parameters": cmd}, timeout)
        if not r.get("succeeded"):
            raise SurferError(r.get("error", r))
        return r["result"]["addOnCommandResponse"]

    def find_command(self, text: str, require_enabled: bool = True) -> dict:
        """appCommandId ({"commandId", "developerId", "productId"}) of the menu command with exactly this text.

        Compared after normal_text(), so case, '&', a shortcut and '...' vs the ellipsis sign do not matter.
        """
        want = normal_text(text)
        items = self.tapir("GetAppCommands", {"text": text.rstrip(".\u2026 ")})["appCommands"]
        hits = [c for c in items if normal_text(c["text"]) == want]
        if not hits:
            raise RecipeRefused(f"no menu command with the text {text!r} (Archicad's menu language?); "
                                f"similar: {[c['text'] for c in items][:8]}")
        if len(hits) > 1:
            raise RecipeRefused(f"{len(hits)} menu commands have the text {text!r}: "
                                f"{[(c['category'], c['appCommandId']['commandId']) for c in hits]}; pass command_id")
        if require_enabled and not hits[0].get("isEnabled", True):
            raise CommandNotEnabled(f"the command {hits[0]['text']!r} is not enabled now (needs a selection or another window?)")
        return hits[0]["appCommandId"]

    def dialog_open(self) -> str | None:
        """The title of the open modal dialog, or None when Archicad answers normally."""
        r = self._post({"command": "API.IsAlive"}, timeout=10)
        if r.get("succeeded"):
            return None
        msg = r.get("error", {}).get("message", "")
        if "modal dialog: " in msg:
            title = msg.split("modal dialog: ", 1)[1]
            return title[:-1] if title.endswith(")") and msg.startswith("Invalid program status (") else title
        return msg or "?"

    # --- commands --------------------------------------------------------------------------------------------------
    def version(self) -> dict:
        return self.call("GetVersion")

    def disarm(self) -> None:
        """Drops every pending arm (replaces them with one that expires at once)."""
        self.call("Arm", {"title": "Dialog Surfer: disarmed", "press": "none", "timeoutMs": 1})

    def read_open_windows(self, title: str | None = None) -> dict:
        """Palettes (Info Box, Navigator, ...) and modeless dialogs open now, with their items."""
        r = self.call("ReadOpenWindows", {"title": title} if title else None)
        for group in ("palettes", "modelessDialogs"):
            for w in r.get(group, []):
                w["items"] = json.loads(w.pop("itemsJson", "[]"))
        return r

    def arm(self, title: str, fields: list[dict] | None = None, press: str = "accept", timeout_ms: int = 15000) -> dict:
        """Arm for a dialog that something else opens."""
        return self.call("Arm", {"title": title, "fields": fields or [], "press": press, "timeoutMs": timeout_ms})

    def run_dialog_command(self, command_id: int, title: str | None = None, fields: list[dict] | None = None,
                           press: str = "accept", steps: list[dict] | None = None,
                           developer_id: int = 0, product_id: int = 0, timeout: float = 15) -> dict:
        """Run a menu command that opens a dialog, fill and confirm the dialog, return what happened.

        fields: [{"item": 4, "text": "..."}, {"panel": 20452, "item": 18, "long": 1}, {"panel": 20450, "item": 7, "real": 3.0}]
        steps:  instead of title/fields/press, one {"title", "fields", "press"} per dialog, in the order they open.
        """
        params = {"commandId": command_id, "developerId": developer_id, "productId": product_id,
                  "timeoutMs": int(timeout * 1000)}
        if steps:
            params["steps"] = steps
        else:
            params.update({"title": title, "fields": fields or [], "press": press})
        self.call("RunDialogCommand", params)
        seen = None
        start = time.time()
        while time.time() - start < 3:          # the dialog opens within moments of the post
            seen = self.dialog_open()
            if seen:
                break
            time.sleep(0.1)
        while seen and time.time() - start < timeout + CANCEL_GRACE:
            if self.dialog_open() is None:
                break
            time.sleep(0.1)
        still = self.dialog_open()
        if still:
            raise DialogMismatch(f"dialog still open: {still!r} (the arm did not match it; close it by hand)")
        result = self.call("GetLastResult")
        while result.get("state") == "armed" and time.time() - start < (4 if seen else timeout):      # between two dialogs, or slow to open
            time.sleep(0.25)
            if self.dialog_open() is None:
                result = self.call("GetLastResult")
        if result.get("state") in ("armed", "expired"):
            try:
                auto = self.tapir("GetDialogAutoClose").get("enabled")
            except SurferError:
                auto = False
            raise DialogMismatch("Tapir's dialog auto close is on: it closed the dialog before it could be filled in. "
                              "Switch it off with SetDialogAutoClose" if auto else
                              f"nothing was done: the dialog {title or steps[0].get('title')!r} never came up")
        result["dialogSeen"] = seen
        return result

    def require_version(self, minimum: tuple = MIN_VERSION) -> str:
        """The add-on's version; TooOld below `minimum`, NotInstalled when the add-on does not answer as one."""
        v = str(self.version().get("version", "0"))
        try:
            have = tuple(int(x) for x in v.split(".")[:2])
        except ValueError:
            have = (0, 0)
        if have < minimum:
            raise TooOld(f"Dialog Surfer {v} is too old, version {'.'.join(map(str, minimum))} or later is needed")
        return v

    def run_steps(self, command_id: int, steps: list[dict], developer_id: int = 0, product_id: int = 0,
                  timeout: float = 15) -> dict:
        """run_dialog_command with steps that raises unless every dialog was applied.

        StepFailed (state failed: the dialog was cancelled), DialogMismatch (expired, or the arm never saw its dialog),
        CommandNotEnabled (refused). Returns the GetLastResult dict (state, dialogs[], readBack ...).
        """
        self.require_version()
        r = self.run_dialog_command(command_id, steps=steps, developer_id=developer_id, product_id=product_id, timeout=timeout)
        state, msg = r.get("state"), r.get("message", "")
        failed = [d for d in r.get("dialogs", []) if d.get("state") == "failed"]
        if state == "failed" or failed:
            raise StepFailed(msg or (failed[0].get("message") if failed else "") or "a step failed", r.get("dialogs"))
        if state == "refused":
            raise CommandNotEnabled(msg or "Archicad did not take the command")
        if state in ("expired", "idle", "armed") or r.get("pendingSteps"):
            raise DialogMismatch(f"state {state!r}, {r.get('pendingSteps', 0)} step(s) left: the dialog did not open or did not "
                                 f"match the title {steps[0].get('title')!r}")
        return r

    def answer_prompt(self, title: str, button: str, timeout_ms: int = 15000) -> dict:
        """Arm for a prompt ("Save changes?") or a Windows dialog that something else is about to open: press `button` by its text."""
        return self.arm(title, press=button, timeout_ms=timeout_ms)

    # --- by label, from a census catalogue ---------------------------------------------------------------------------
    @staticmethod
    def find_field(catalogue: dict, dialog_title: str, label: str) -> dict:
        """{"panel", "item"} of the field with this label in a dialog of the census catalogue (case-insensitive)."""
        want = label.strip().rstrip(":").lower()
        for cmd in catalogue["commands"]:
            for d in cmd.get("dialogs", []):
                if d.get("title") != dialog_title:
                    continue
                for it in d.get("items", []):
                    if it.get("label", "").strip().rstrip(":").lower() == want:
                        return {"panel": it["panel"] if it.get("depth") else 0, "item": it["item"]}
        raise SurferError(f"no field labelled {label!r} in {dialog_title!r} in the catalogue")

    def run_by_label(self, catalogue: dict, command_id: int, title: str, values: dict, press: str = "accept") -> dict:
        """run_dialog_command with fields given by label: {"Junction Order": 8, "Name:": "X"} (int -> long, float -> real, str -> text)."""
        fields = []
        for label, v in values.items():
            f = self.find_field(catalogue, title, label)
            f["long" if isinstance(v, bool) or isinstance(v, int) else "real" if isinstance(v, float) else "text"] = int(v) if isinstance(v, bool) else v
            fields.append(f)
        return self.run_dialog_command(command_id, title, fields, press)

    # --- recipes: the result, not the dialog ------------------------------------------------------------------------
    def new_3d_document(self, ref_id: str, name: str) -> dict:
        """Document > New 3D Document from the current 3D window (its projection and filter)."""
        return self.run_dialog_command(19461, "New 3D Document", [{"item": 4, "text": ref_id}, {"item": 6, "text": name}])

    def _menu_run(self, steps: list[dict], command_id: int | None, command_text: str, timeout: float = 15) -> dict:
        ids = ({"commandId": command_id, "developerId": 0, "productId": 0} if command_id
               else self.find_command(command_text))
        return self.run_steps(ids["commandId"], steps, ids.get("developerId", 0), ids.get("productId", 0), timeout)

    def _mvo_names(self) -> list[str]:
        return [m["name"] for m in self.tapir("GetModelViewOptions")["modelViewOptions"]]

    def new_model_view_options(self, name: str, checks: dict[str, bool] | None = None, dry_run: bool = False,
                               command_id: int | None = None, command_text: str = MVO_COMMAND_TEXT, **titles) -> dict:
        """A new Model View Options combination called `name`, with these check boxes set (label -> on; "label#2" = 2nd match).

        Refuses when the name exists. Verified through Tapir GetModelViewOptions. dry_run: only the steps, no contact.
        """
        steps = mvo_new_steps(name, checks, **titles)
        if dry_run:
            return {"commandText": command_text, "steps": steps}
        if name.casefold() in (n.casefold() for n in self._mvo_names()):
            raise RecipeRefused(f"Model View Options {name!r} already exists")
        r = self._menu_run(steps, command_id, command_text)
        if name.casefold() not in (n.casefold() for n in self._mvo_names()):
            raise StepFailed(f"the dialog was applied but {name!r} is not in GetModelViewOptions", r.get("dialogs"))
        return {"name": name, "created": True, "result": r}

    def edit_model_view_options(self, name: str, checks: dict[str, bool], dry_run: bool = False,
                                command_id: int | None = None, command_text: str = MVO_COMMAND_TEXT, **titles) -> dict:
        """Sets check boxes of the existing Model View Options combination `name`.

        Tapir cannot read the flags back: the proof is the add-on's read-back of every field in result["readBack"].
        """
        steps = mvo_edit_steps(name, checks, **titles)
        if dry_run:
            return {"commandText": command_text, "steps": steps}
        if name.casefold() not in (n.casefold() for n in self._mvo_names()):
            raise RecipeRefused(f"no Model View Options called {name!r}: {self._mvo_names()}")
        return {"name": name, "result": self._menu_run(steps, command_id, command_text)}

    def set_current_3d_style(self, name: str, dry_run: bool = False, command_id: int | None = None,
                             command_text: str = STYLES_COMMAND_TEXT, **titles) -> dict:
        """Makes the 3D style `name` the current one (Tapir SetCurrent3DStyle always refuses). Verified with Get3DStyles."""
        steps = style_steps(name, **titles)
        if dry_run:
            return {"commandText": command_text, "steps": steps}
        known = self.tapir("Get3DStyles")
        if name not in known["styleNames"]:
            raise RecipeRefused(f"no 3D style {name!r}: {known['styleNames']}")
        if known["currentStyleName"] == name:
            return {"name": name, "changed": False}
        r = self._menu_run(steps, command_id, command_text)
        now = self.tapir("Get3DStyles")["currentStyleName"]
        if now != name:
            raise StepFailed(f"the dialog was applied but the current 3D style is {now!r}, not {name!r}", r.get("dialogs"))
        return {"name": name, "changed": True, "result": r}

    # --- recipes without a dialog: Tapir SetElementFields (3.1) -----------------------------------------------------
    def set_fields(self, element_guids: list[str], fields: dict, dry_run: bool = False) -> dict:
        """SetElementFields for these elements, then reads the fields back with GetElementFields. Raises StepFailed."""
        payload = {"elementsWithFields": [{"elementId": {"guid": g}, "fields": fields} for g in element_guids]}
        if dry_run:
            return payload
        res = self.tapir("SetElementFields", payload)["executionResults"]
        bad = [f"{g}: {_message(x.get('error'))}" for g, x in zip(element_guids, res) if not x.get("success")]
        if bad:
            raise StepFailed("SetElementFields failed for " + "; ".join(bad))
        back = self.tapir("GetElementFields", {"elements": [{"elementId": {"guid": g}} for g in element_guids],
                                               "fields": list(fields)})["elementFields"]
        for g, b in zip(element_guids, back):
            got = b.get("fields", {})
            for k, v in fields.items():
                if got.get(k) != v:
                    raise StepFailed(f"{g}: {k} reads back {got.get(k)!r}, not {v!r}")
        return {"changed": len(element_guids), "fields": fields}

    # --- recipes through a tool's settings dialog -------------------------------------------------------------------
    def select(self, element_guids: list[str]) -> None:
        """Selects exactly these. Without a selection the default settings would open, so a refusal is an error here."""
        self.tapir("DeselectAll")
        r = self.tapir("ChangeSelectionOfElements", {"addElementsToSelection": [{"elementId": {"guid": g}} for g in element_guids]})
        bad = [x["error"]["message"] for x in r.get("executionResultsOfAddToSelection", []) if "error" in x]
        if bad:
            raise SurferError(f"{len(bad)} of {len(element_guids)} elements cannot be selected in this window: {bad[0]}")

    def edit_settings(self, element_guids: list[str], tool: str, steps_or_fields: list[dict], press: str = "accept",
                      element: list[dict] | None = None, timeout: float = 15) -> dict:
        """Opens the settings dialog of these elements (all of one tool: "Wall", "Slab", ...), fills it and presses OK.

        Tapir opens the dialog and only answers when it is closed, so Dialog Surfer is armed first.
        """
        self.require_version()
        self.select(element_guids)
        step = {"title": f"{tool} Selection Settings", "fields": steps_or_fields, "press": press}
        if element:
            step["element"] = element
        self.call("Arm", {**step, "timeoutMs": int(timeout * 1000)})
        closed = self.tapir("OpenSettingsDialog", None, timeout + CANCEL_GRACE)
        r = self.call("GetLastResult")
        if r.get("state") != "applied":
            raise StepFailed(r.get("message") or f"state {r.get('state')!r}", r.get("dialogs"))
        r["cancelled"] = closed.get("cancelled")
        return r

    def live_settings(self, element_guids: list[str], tool: str) -> Live:
        """The settings dialog of these elements, open for as many commands as needed."""
        self.require_version()
        self.select(element_guids)
        self.call("Arm", {"title": f"{tool} Selection Settings", "press": "none", "live": True, "timeoutMs": 15000})
        return Live(lambda: self.tapir("OpenSettingsDialog", None, 600))

    def live_command(self, command_id: int, title: str, developer_id: int = 0, product_id: int = 0) -> Live:
        """The dialog a menu command opens, open for as many commands as needed."""
        self.require_version()
        return Live(lambda: self.call("RunDialogCommand", {"commandId": command_id, "developerId": developer_id, "productId": product_id,
                                                           "title": title, "press": "none", "live": True, "timeoutMs": 15000}))

    # --- project settings no function reaches (live mode) -------------------------------------------------------------
    def _command(self, text: str) -> int:
        for c in self.tapir("GetAppCommands")["appCommands"]:
            if c["text"].strip() == text and not c["appCommandId"].get("developerId"):
                return c["appCommandId"]["commandId"]
        raise SurferError(f"this Archicad has no menu command {text!r}")

    def new_renovation_filter(self, name: str, based_on: str, existing: str = "Show", demolished: str = "Show", new: str = "Show") -> dict:
        """A new renovation filter, copied from another one. Each group is "Show", "Hide" or "Override" (English Archicad).
        The filter that was active stays active: OK in this dialog would switch to the new one."""
        before = self.tapir("GetRenovationFilters")
        names = [f["name"] for f in before["renovationFilters"]]
        if name in names or based_on not in names:
            raise SurferError(f"renovation filter {name!r} exists already" if name in names else f"no renovation filter {based_on!r}: {names}")
        try:
            r = self.run_steps(self._command("Renovation Filter Options..."), [
                {"title": "Renovation Filter Options", "fields": [
                    {"panel": 3100, "item": 4, "row": based_on}, {"panel": 3100, "item": 5, "click": True, "opens": True},
                    {"panel": 3100, "item": 13, "choose": existing}, {"panel": 3100, "item": 16, "choose": demolished},
                    {"panel": 3100, "item": 19, "choose": new}]},
                {"title": "Duplicate Renovation Filter", "nested": True, "fields": [{"item": 4, "type": name}]}])
            after = self.tapir("GetRenovationFilters")
        finally:
            self.tapir("SetActiveRenovationFilter", {"renovationFilterId": before["activeRenovationFilterId"]})
        if name not in [f["name"] for f in after["renovationFilters"]]:
            raise SurferError(f"the dialog closed but {name!r} was not saved")
        return {"name": name, "readBack": r.get("readBack")}

    def _surface(self, name: str) -> dict:
        ids = [a["attributeId"] for a in self.tapir("GetAttributesByType", {"attributeType": "Surface"})["attributes"] if a["name"] == name]
        if len(ids) != 1:
            raise SurferError(f"{len(ids)} surfaces are called {name!r}")
        return self.tapir("GetSurfaces", {"attributeIds": [{"attributeId": ids[0]}]})["surfaces"][0]

    def remove_surface_texture(self, name: str) -> dict:
        """Takes the picture off a surface: functions can set a texture but not clear it."""
        was = self._surface(name).get("texture", {}).get("name", "")
        if not was:
            return {"name": name, "changed": False}
        with self.live_command(self._command("Surfaces..."), "Surfaces") as v:
            v.do({"panel": 1400, "item": 1, "type": name})             # the list shows one folder; the search shows them all
            time.sleep(0.8)
            v.do({"panel": 1400, "item": 10, "row": name})
            time.sleep(0.4)
            v.do()
            if (v.item(1401, 3) or {}).get("text") != name:
                raise SurferError(f"the dialog shows {(v.item(1401, 3) or {}).get('text')!r}, not {name!r}: nothing changed")
            v.do({"panel": 1401, "item": 6, "chooseIndex": 1})
            v.do({"panel": 1305, "item": 21, "click": True})
            time.sleep(0.6)
            v.ok()
        left = self._surface(name).get("texture", {}).get("name", "")
        if left:
            raise SurferError(f"the texture {left!r} is still there")
        return {"name": name, "changed": True, "was": was}

    def set_junction_order(self, element_guids: list[str], value: int) -> dict:
        """Junction Order (0-16) of walls or beams, without a dialog. The API field `sequence` holds 4200 + 100 * the number the
        dialog shows; anything below 4200 becomes 0 (seen live 2026-12-22, Archicad 30)."""
        if not 0 <= int(value) <= 16:
            raise RecipeRefused("Junction Order goes from 0 to 16")
        return self.set_fields(element_guids, {"sequence": 4200 + 100 * int(value)})

    def set_override_surfaces(self, object_guids: list[str], on: bool, dry_run: bool = False) -> dict:
        """An Object's or Lamp's "Override Surfaces" on/off. The field useObjMaterials means "use the library part's own
        surfaces", the opposite: override on = useObjMaterials false."""
        return self.set_fields(object_guids, {"useObjMaterials": not on}, dry_run)


# --- step JSON of the dialog recipes (pure, no Archicad) --------------------------------------------------------------
def _check_fields(checks: dict[str, bool] | None) -> list[dict]:
    """{"with Marker": True, "with Marker#2": False} -> find fields; "#n" picks the n-th check box with that label."""
    out = []
    for label, on in (checks or {}).items():
        text, _, nth = label.partition("#")
        f = {"find": text.strip(), "check": bool(on)}
        if nth:
            f["nth"] = int(nth)
        out.append(f)
    return out


def mvo_new_steps(name: str, checks: dict[str, bool] | None = None, title: str = MVO_TITLE, new_button: str = MVO_NEW_BUTTON,
                  name_title: str = NEW_NAME_TITLE, name_edit: str = NEW_NAME_EDIT) -> list[dict]:
    return [{"title": title, "press": "accept",
             "fields": [{"find": new_button, "click": True, "opens": True}] + _check_fields(checks)},
            {"title": name_title, "nested": True, "press": "accept",
             "fields": [{"find": name_edit, "nth": 1, "type": name}]}]


def mvo_edit_steps(name: str, checks: dict[str, bool], title: str = MVO_TITLE, list_find: str = MVO_LIST) -> list[dict]:
    return [{"title": title, "press": "accept",
             "fields": [{"find": list_find, "nth": 1, "row": name}] + _check_fields(checks)}]


def style_steps(name: str, title: str = STYLES_TITLE, list_find: str = STYLES_LIST) -> list[dict]:
    return [{"title": title, "press": "accept", "fields": [{"find": list_find, "nth": 1, "row": name}]}]
