"""Client for the Dialog Surfer Archicad add-on. Standard library only.

Dialog Surfer registers JSON commands in the namespace "DialogSurfer" on Archicad's own JSON port (19723 and up),
so anything that can talk to Archicad can drive a dialog: this module, a Tapir script, the official Archicad MCP
server, your own MCP server. The caller asks for the result ("make a 3D Document called X"), not for a dialog.

    from dialog_surfer import Surfer
    s = Surfer(19723)
    s.new_3d_document("FDOC-ISO1", "Isometric front-left")   # opens, fills and confirms "New 3D Document"

While a modal dialog is open Archicad answers every JSON call with error 4001, Dialog Surfer's included. So
run_dialog_command posts the command, waits until Archicad answers again, then reads GetLastResult.
"""
from __future__ import annotations

import json
import time
import urllib.request

NAMESPACE = "DialogSurfer"


class SurferError(RuntimeError):
    pass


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
            raise SurferError(r.get("error", r))
        out = r["result"]["addOnCommandResponse"]
        if out.get("succeeded") is False:
            raise SurferError(out.get("error", out))
        return out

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
        while seen and time.time() - start < timeout:   # Dialog Surfer closes it about 0.4 s after it opens
            if self.dialog_open() is None:
                break
            time.sleep(0.1)
        still = self.dialog_open()
        if still:
            raise SurferError(f"dialog still open: {still!r} (the arm did not match it; close it by hand)")
        result = self.call("GetLastResult")
        result["dialogSeen"] = seen
        return result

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
