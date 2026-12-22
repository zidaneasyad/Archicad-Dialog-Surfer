"""Offline tests of the recipe layer: a fake Archicad behind Surfer._post. Run: python -m unittest test_dialog_surfer"""
import unittest

import census
import control_map
import dialog_surfer as ds

ds.CANCEL_GRACE = 0
from dialog_surfer import Surfer


class Fake(Surfer):
    """Answers like Archicad. `surfer` / `tapir` map a command name to a response (or a callable)."""

    def __init__(self, surfer=None, tapir=None, modal_polls=0):
        super().__init__()
        self.surfer = {"GetVersion": {"version": "0.4.0"}, **(surfer or {})}
        self.tapir_map = tapir or {}
        self.sent = []
        self.modal = modal_polls
        self.modal_per_run = 0 if modal_polls else 2

    def _post(self, body, timeout=30):
        if body["command"] == "API.IsAlive":
            if self.modal > 0:
                self.modal -= 1
                return {"succeeded": False, "error": {"message": "Invalid program status (modal dialog: Model View Options)"}}
            return {"succeeded": True}
        cid = body["parameters"]["addOnCommandId"]
        name, params = cid["commandName"], body["parameters"].get("addOnCommandParameters")
        self.sent.append((cid["commandNamespace"], name, params))
        table = self.surfer if cid["commandNamespace"] == ds.NAMESPACE else self.tapir_map
        if name not in table:
            return {"succeeded": False, "error": {"code": 1, "message": "Add-on command namespace not found"}}
        if name == "RunDialogCommand" and self.modal_per_run:
            self.modal = self.modal_per_run      # the dialog is open for a moment, then gone
        out = table[name]
        out = out(params) if callable(out) else out
        return {"succeeded": True, "result": {"addOnCommandResponse": out}}


MVO = {"appCommands": [{"appCommandId": {"commandId": 777, "developerId": 0, "productId": 0}, "text": "Model View Options...",
                        "category": "Document", "isEnabled": True, "opensDialog": True}]}


def applied(**kw):
    return {"state": "applied", "message": "", "pendingSteps": 0, "dialogs": [], **kw}


class Steps(unittest.TestCase):
    def test_new_mvo_steps(self):
        s = Fake()
        r = s.new_model_view_options("Plan A", {"with Marker#2": True, "Show Zone Stamps": False}, dry_run=True)
        self.assertEqual(r["steps"], [
            {"title": "Model View Options", "press": "accept", "fields": [
                {"find": "New...", "click": True, "opens": True},
                {"find": "with Marker", "check": True, "nth": 2},
                {"find": "Show Zone Stamps", "check": False}]},
            {"title": "New Model View Option", "nested": True, "press": "accept", "fields": [{"find": "class:Edit", "nth": 1, "type": "Plan A"}]}])
        self.assertEqual(s.sent, [])           # dry run: no contact at all

    def test_edit_mvo_and_style_steps(self):
        s = Fake()
        self.assertEqual(s.edit_model_view_options("X", {"with Contour": True}, dry_run=True)["steps"], [
            {"title": "Model View Options", "press": "accept", "fields": [
                {"find": "class:ListBox", "nth": 1, "row": "X"}, {"find": "with Contour", "check": True}]}])
        self.assertEqual(s.set_current_3d_style("Flat", dry_run=True, title="3D Style")["steps"], [
            {"title": "3D Style", "press": "accept", "fields": [{"find": "class:ListBox", "nth": 1, "row": "Flat"}]}])


class Recipes(unittest.TestCase):
    def test_new_mvo_verifies_and_refuses_existing(self):
        names = {"modelViewOptions": [{"name": "Old"}]}
        def run(p):
            if p["steps"][1]["fields"][0]["type"] == "New" and s.sent.count(("DialogSurfer", "RunDialogCommand", p)) > 1:
                names["modelViewOptions"].append({"name": "New"})
            return {"succeeded": True}
        s = Fake({"RunDialogCommand": run, "GetLastResult": applied()},
                 {"GetAppCommands": MVO, "GetModelViewOptions": lambda p: names})
        with self.assertRaises(ds.RecipeRefused):
            s.new_model_view_options("old")
        with self.assertRaises(ds.StepFailed):          # applied, but the name never shows up
            s.new_model_view_options("New")
        self.assertTrue(s.new_model_view_options("New")["created"])
        run = [p for ns, n, p in s.sent if n == "RunDialogCommand"][-1]
        self.assertEqual(run["commandId"], 777)
        self.assertEqual(len(run["steps"]), 2)

    def test_style_unknown_and_current(self):
        t = {"Get3DStyles": {"styleNames": ["A", "B"], "currentStyleName": "A"}}
        s = Fake(tapir=t)
        with self.assertRaises(ds.RecipeRefused):
            s.set_current_3d_style("Z")
        self.assertFalse(s.set_current_3d_style("A")["changed"])

    def test_override_surfaces_inverts_use_obj_materials(self):
        s = Fake(tapir={"SetElementFields": {"executionResults": [{"success": True}]},
                        "GetElementFields": lambda p: {"elementFields": [{"fields": {"useObjMaterials": False}}]}})
        self.assertEqual(s.set_override_surfaces(["g1"], True, dry_run=True)["elementsWithFields"][0]["fields"], {"useObjMaterials": False})
        self.assertEqual(s.set_override_surfaces(["g1"], False, dry_run=True)["elementsWithFields"][0]["fields"], {"useObjMaterials": True})
        s.set_override_surfaces(["g1"], True)
        sent = [p for ns, n, p in s.sent if n == "SetElementFields"][0]
        self.assertEqual(sent["elementsWithFields"], [{"elementId": {"guid": "g1"}, "fields": {"useObjMaterials": False}}])

    def test_set_fields_readback_mismatch(self):
        s = Fake(tapir={"SetElementFields": {"executionResults": [{"success": True}]},
                        "GetElementFields": {"elementFields": [{"fields": {"sequence": 3}}]}})
        with self.assertRaises(ds.StepFailed):
            s.set_fields(["g"], {"sequence": 9})

    def test_set_fields_failure_message(self):
        s = Fake(tapir={"SetElementFields": {"executionResults": [{"success": False, "error": {"code": 1, "message": "locked"}}]}})
        with self.assertRaisesRegex(ds.StepFailed, "locked"):
            s.set_fields(["g"], {"sequence": 9})


class Errors(unittest.TestCase):
    def test_not_installed(self):
        s = Fake()
        s.surfer = {}
        with self.assertRaises(ds.NotInstalled):
            s.version()

    def test_too_old(self):
        with self.assertRaises(ds.TooOld):
            Fake({"GetVersion": {"version": "0.3.1"}}).run_steps(1, [{"title": "x"}])

    def test_find_command(self):
        s = Fake(tapir={"GetAppCommands": MVO})
        self.assertEqual(s.find_command("model view   options\u2026")["commandId"], 777)
        with self.assertRaises(ds.RecipeRefused):
            s.find_command("Nope")
        two = {"appCommands": MVO["appCommands"] * 2}
        with self.assertRaises(ds.RecipeRefused):
            Fake(tapir={"GetAppCommands": two}).find_command("Model View Options...")
        off = {"appCommands": [dict(MVO["appCommands"][0], isEnabled=False)]}
        with self.assertRaises(ds.CommandNotEnabled):
            Fake(tapir={"GetAppCommands": off}).find_command("Model View Options...")

    def test_classify(self):
        c = ds.classify
        self.assertIsInstance(c("the command is not enabled now (e.g. it needs a selection or another window)"), ds.CommandNotEnabled)
        self.assertIsInstance(c("Archicad did not take the command"), ds.CommandNotEnabled)
        self.assertIsInstance(c("a dialog is already open"), ds.DialogMismatch)
        self.assertIsInstance(c("Archicad has no command with this id"), ds.SurferError)

    def test_run_steps_states(self):
        def run(last):
            return Fake({"RunDialogCommand": {"succeeded": True}, "GetLastResult": last}).run_steps(1, [{"title": "T"}])
        self.assertEqual(run(applied())["state"], "applied")
        with self.assertRaises(ds.StepFailed) as e:
            run({"state": "failed", "message": "no such row in 2/5. Dialog cancelled", "dialogs": [{"state": "failed"}], "pendingSteps": 0})
        self.assertIn("no such row", e.exception.message)
        self.assertEqual(len(e.exception.dialogs), 1)
        with self.assertRaises(ds.DialogMismatch):
            run({"state": "expired", "message": "", "pendingSteps": 0})
        with self.assertRaises(ds.CommandNotEnabled):
            run({"state": "refused", "message": "", "pendingSteps": 0})

    def test_dialog_still_open(self):
        s = Fake({"RunDialogCommand": {"succeeded": True}, "GetLastResult": applied()}, modal_polls=10_000)
        with self.assertRaises(ds.DialogMismatch):
            s.run_dialog_command(1, "T", timeout=0.3)



class ControlMap(unittest.TestCase):
    def test_routes(self):
        def route(text, category="02 Edit", dialog=False):
            return control_map.route_of({"text": text, "category": category, "opensDialog": dialog})[0]
        self.assertEqual(control_map.unknown_functions(), [])                 # every function named exists
        self.assertEqual([route("Send Backward"), route("Send Changes"), route("Stretch"), route("Undo")], ["menu", "avoid", "hand", "api"])
        self.assertEqual(route("Model View Options...", "06 Document", True), "dialog")

    def test_census_never_opens_what_is_marked_avoid(self):
        for segment, _ in control_map.SEGMENTS:
            for c in census.plan(control_map.commands(), segment)[0]:
                self.assertNotEqual(control_map.route_of(c)[0], "avoid", c["text"])


class Census(unittest.TestCase):
    def test_coverage_counts_what_is_dark(self):
        items = [{"class": "DG::RealEdit", "text": ""}, {"class": "DG::CheckBox", "val": 1}, {"class": "UC::UC257", "val": 3},
                 {"class": "DG::UserItem"}, {"class": "DG::UserItem", "visible": False}, {"class": "DG::LeftText", "text": "Name"},
                 {"class": "DG::ListBox"}, {"class": "DG::PopUp", "val": 2}]
        dialog = {"kind": "dg", "title": "A|B", "items": items}
        md = census.coverage({"commands": [{"text": "X...", "dialogs": [dialog]}, {"text": "Y...", "dialogs": [dialog]},
                                           {"text": "Z...", "dialogs": [], "result": "expired"}]})
        self.assertIn("| A\\|B | X..., Y... | 3 | 1 | 1 DG::UserItem, 1 DG::ListBox |", md)
        self.assertIn("- Z... (expired)", md)


if __name__ == "__main__":
    unittest.main()
