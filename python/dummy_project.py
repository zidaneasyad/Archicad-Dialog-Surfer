"""The dummy project the live tests run in: one twin pair (A and B) of every kind of element, plus things to compare.

    python dummy_project.py --port 19723                 # what is there
    python dummy_project.py --port 19723 --build PATH    # fill the open blank project, save it as PATH (.pln)

Twin method: change A through the API and B through a dialog. If the dialog route works, both differ from their old state in
exactly the same fields. Only for an empty or a "Dialog Surfer test" project: anything else is refused. Uses Tapir only.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dialog_surfer import RecipeRefused, Surfer, SurferError  # noqa: E402

PROJECT_NAME = "Dialog Surfer test"
STYLES = ["DS Style A", "DS Style B"]
LAYER_COMBINATIONS = ["DS Layers A", "DS Layers B"]


def project_name(s: Surfer) -> str:
    return s.tapir("GetProjectInfo").get("projectName", "")


def all_guids(s: Surfer) -> list[str]:
    r = s._post({"command": "API.GetAllElements"})
    if not r.get("succeeded"):
        raise SurferError(r.get("error", r))
    return [e["elementId"]["guid"] for e in r["result"]["elements"]]


def ids(s: Surfer) -> dict[str, str]:
    """Element ID -> guid of the dummy elements ("DS wall composite A", ...)."""
    guids = all_guids(s)
    if not guids:
        return {}
    d = s.tapir("GetDetailsOfElements", {"elements": [{"elementId": {"guid": g}} for g in guids]})["detailsOfElements"]
    return {x["id"]: g for g, x in zip(guids, d) if str(x.get("id", "")).startswith("DS ")}


def require_dummy(s: Surfer) -> None:
    name = project_name(s)
    if PROJECT_NAME.lower() not in name.lower():
        raise RecipeRefused(f"the open project is {name or 'untitled'!r}, not {PROJECT_NAME!r}: nothing done")


def fields_of(s: Surfer, guid: str) -> dict:
    r = s.tapir("GetElementFields", {"elements": [{"elementId": {"guid": guid}}]})["elementFields"][0]
    if "fields" not in r:
        raise SurferError(r.get("error", r))
    return r["fields"]


def difference(before: dict, after: dict) -> dict:
    """{field: [before, after]} of the fields that changed."""
    def same(a, b) -> bool:
        if isinstance(a, float) and isinstance(b, float):
            return abs(a - b) < 1e-5                          # a profile's thickness drifts by 0.4 micron at every write
        return a == b
    return {k: [before.get(k), after.get(k)] for k in sorted(before.keys() | after.keys()) if not same(before.get(k), after.get(k))}


# What a cancelled dialog must never change. Read only; a command this Archicad refuses is noted as an error, not skipped silently.
FINGERPRINT = [("GetModelViewOptionDetails", None), ("Get3DStyleDetails", None), ("Get3DStyles", None), ("GetStories", None),
               ("GetGraphicOverrideRules", None), ("GetGraphicOverrideCombinations", None),
               ("GetProjectPreferences", None), ("GetCalculationUnits", None), ("GetGridSettings", None), ("GetViewOptions", None),
               ("Get3DProjectionSettings", None), ("GetProjectInfoFields", None), ("GetLibraries", None),
               ("GetFieldsOfElementDefaults", {"elementTypes": ["Wall", "Slab", "Column", "Beam", "Roof", "Object", "Zone"]})] + [
              ("GetAttributesByType", {"attributeType": t}) for t in
              ("Layer", "Line", "Fill", "Composite", "Surface", "LayerCombination", "ZoneCategory", "Profile", "PenTable", "BuildingMaterial")]


def fingerprint(s: Surfer) -> dict:
    # Tapir 3.1.0 GetGridSettings crashes Archicad while a list window (Calculate > Edit Database...) is in front (2026-12-22).
    # There GetCurrentWindowType fails too, so ask that first.
    window = s.tapir("GetCurrentWindowType")
    if "currentWindowType" not in window:
        raise SurferError(f"the window in front is not a model window, snapshot not taken: {window}")
    out = {"elements": sorted(all_guids(s))}
    for command, params in FINGERPRINT:
        key = command + (" " + str(next(iter(params.values()))) if params else "")
        try:
            out[key] = s.tapir(command, params)
        except SurferError as e:
            out[key] = {"error": str(e)}
    return out


def changed_parts(before: dict, after: dict) -> list[str]:
    return [k for k in before if json.dumps(before[k], sort_keys=True) != json.dumps(after.get(k), sort_keys=True)]


# --- building ---------------------------------------------------------------------------------------------------------
def _attribute(s: Surfer, kind: str, name: str) -> dict:
    for a in s.tapir("GetAttributesByType", {"attributeType": kind})["attributes"]:
        if a["name"] == name:
            return {"guid": a["attributeId"]["guid"]}
    raise SurferError(f"no {kind} called {name!r} in this template")


def _box(x: float, y: float, w: float = 3, h: float = 2) -> list[dict]:
    return [{"x": x, "y": y}, {"x": x + w, "y": y}, {"x": x + w, "y": y + h}, {"x": x, "y": y + h}]


def plan(s: Surfer) -> list[tuple[str, str, str, dict]]:
    """(kind, Tapir command, its list parameter, one item). Twin A at y, twin B 100 m higher."""
    concrete = _attribute(s, "BuildingMaterial", "Reinforced Concrete - Structural")
    brick = _attribute(s, "BuildingMaterial", "Brick - Structural")
    walls = {
        "basic": {"structureType": "Basic", "buildingMaterialId": brick, "thickness": 0.2},
        "composite": {"structureType": "Composite", "compositeId": _attribute(s, "Composite", "100 Block Insulated Cavity Plastered")},
        "profile": {"structureType": "Profile", "profileId": _attribute(s, "Profile", "Brick Veneer Block Wall")},
        "slanted": {"structureType": "Basic", "buildingMaterialId": concrete, "thickness": 0.2, "profileType": "Slanted", "slantAlpha": math.radians(75)},
        "double slanted": {"structureType": "Basic", "buildingMaterialId": concrete, "thickness": 0.6, "profileType": "Trapez",
                           "slantAlpha": math.radians(85), "slantBeta": math.radians(85)},
        "curved": {"structureType": "Basic", "buildingMaterialId": brick, "thickness": 0.2, "arcAngle": math.radians(60)},
        "trapezoid": {"structureType": "Basic", "buildingMaterialId": concrete, "geometryType": "Trapezoid", "begThickness": 0.2, "endThickness": 0.5},
    }
    out = []
    for i, (kind, w) in enumerate(walls.items()):
        out.append((f"wall {kind}", "CreateWalls", "wallsData",
                    {"begCoordinate": {"x": 0, "y": i * 4}, "endCoordinate": {"x": 5, "y": i * 4}, "height": 3, **w}))
    x = 12
    out += [
        ("slab basic", "CreateSlabs", "slabsData", {"level": 0, "thickness": 0.2, "structureType": "Basic", "buildingMaterialId": concrete, "polygonCoordinates": _box(x, 0)}),
        ("slab composite", "CreateSlabs", "slabsData", {"level": 0, "structureType": "Composite",
                                                        "compositeId": _attribute(s, "Composite", "Concrete Floor with Parquet"), "polygonCoordinates": _box(x, 4)}),
        ("column", "CreateColumns", "columnsData", {"coordinates": {"x": x, "y": 8, "z": 0}, "height": 3, "width": 0.3, "depth": 0.3, "buildingMaterialId": concrete}),
        ("beam basic", "CreateBeams", "beamsData", {"begCoordinate": {"x": x, "y": 10}, "endCoordinate": {"x": x + 4, "y": 10}, "zCoordinate": 3, "width": 0.2, "height": 0.4}),
        ("beam profile", "CreateBeams", "beamsData", {"begCoordinate": {"x": x, "y": 12}, "endCoordinate": {"x": x + 4, "y": 12}, "zCoordinate": 3,
                                                      "profileId": _attribute(s, "Profile", "IPE300")}),
        ("roof", "CreateRoofs", "roofsData", {"level": 3, "polygonCoordinates": _box(x, 14, 5, 4)}),
        ("mesh", "CreateMeshes", "meshesData", {"polygonCoordinates": _box(x, 20)}),
        ("morph", "CreateMorphs", "morphsData", {"basePoint": {"x": x, "y": 24, "z": 0}, "size": {"x": 1, "y": 1, "z": 1}}),
        ("object", "CreateObjects", "objectsData", {"libraryPartName": "Chair 01", "coordinates": {"x": 20, "y": 0, "z": 0}}),
        ("zone", "CreateZones", "zonesData", {"name": "DS", "numberStr": "1", "geometry": {"polygonCoordinates": _box(20, 4)}}),
    ]
    return out


def _shift(v, dy: float):
    """The same item, moved in y."""
    if isinstance(v, dict):
        if "y" in v and "x" in v and not ("z" in v and len(v) == 3 and v.get("x") == v.get("y") == v.get("z")):
            return {**v, "y": v["y"] + dy}
        return {k: _shift(x, dy) for k, x in v.items()}
    if isinstance(v, list):
        return [_shift(x, dy) for x in v]
    return v


def build(s: Surfer) -> dict:
    """Creates what is missing. Returns {"made": [...], "failed": {what: why}}."""
    if all_guids(s):
        require_dummy(s)
    have, made, failed = ids(s), [], {}

    def one(what: str, command: str, params: dict) -> None:
        try:
            r = s.tapir(command, params)
            if r.get("succeeded") is False:
                raise SurferError(r.get("error", r))
            first = next((v for v in r.values() if isinstance(v, list)), [r])
            bad = [x for x in first if isinstance(x, dict) and ("error" in x or x.get("success") is False)]
            if bad:
                raise SurferError(bad[0].get("error", bad[0]))
            made.append(what)
        except SurferError as e:
            failed[what] = str(e)

    for kind, command, key, item in plan(s):
        for twin, dy in (("A", 0), ("B", 100)):
            name = f"DS {kind} {twin}"
            if name not in have:
                one(name, command, {key: [{**_shift(item, dy), "id": name}]})
    have = ids(s)
    for kind, command, key in (("window", "CreateWindows", "windowsData"), ("door", "CreateDoors", "doorsData")):
        for twin in "AB":
            name, host = f"DS {kind} {twin}", have.get(f"DS wall {'basic' if kind == 'window' else 'composite'} {twin}")
            if name not in have and host:
                one(name, command, {key: [{"ownerWallId": {"guid": host}, "centerOffset": 2.5, "id": name}]})
    styles = s.tapir("Get3DStyles")["styleNames"]
    for name, contours in zip(STYLES, (1, 0)):
        if name not in styles:
            one(name, "Create3DStyles", {"styles": [{"name": name, "transparency": bool(contours)}]})
    lcs = [a["name"] for a in s.tapir("GetAttributesByType", {"attributeType": "LayerCombination"})["attributes"]]
    for name in LAYER_COMBINATIONS:
        if name not in lcs:
            one(name, "CreateLayerCombinations", {"layerCombinationDataArray": [{"name": name}]})
    return {"made": made, "failed": failed}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=19723)
    ap.add_argument("--build", metavar="PLN", help="fill the open blank project and save it under this path")
    a = ap.parse_args()
    s = Surfer(a.port)
    if a.build:
        if PROJECT_NAME.lower() not in os.path.basename(a.build).lower():
            print(f"the file name must contain {PROJECT_NAME!r}")
            return 2
        r = build(s)
        print(f"made {len(r['made'])}")
        for k, v in r["failed"].items():
            print(f"FAILED {k}: {v}")
        print("saved:", s.tapir("SaveProject", {"projectPath": os.path.abspath(a.build), "overwrite": False}))
    print("project:", project_name(s) or "untitled")
    for name in sorted(ids(s)):
        print(" ", name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
