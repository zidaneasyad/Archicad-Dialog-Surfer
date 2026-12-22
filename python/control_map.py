"""The control map: every Archicad command, and the way an agent can reach what it does. Divided into segments.

    python control_map.py --fetch --port 19723     # read the command lists of the running Archicad into inventory/
    python control_map.py                          # write ../control-map/ from inventory/ (no Archicad needed)

Routes, best first:
  api      a Tapir or official MCP function gives the same result, with parameters
  menu     no dialog: Tapir ExecuteAppCommand can run it (a switch, or a step on the current selection)
  dialog   opens a dialog, which Tapir refuses: Dialog Surfer's work
  hand     needs clicks or drags in the drawing, and no function known here does it: a gap
  avoid    quits, leaves, sends, signs in, or changes the installation: never run by a test
  (placeholders such as "No Stories" are left out)
A route is a lead until a test proves it. Proof comes from python/live_test.py and the census catalogues.
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
HERE = os.path.dirname(os.path.abspath(__file__))
INVENTORY = os.path.join(HERE, "..", "inventory")
OUT = os.path.join(HERE, "..", "control-map")

SEGMENTS = [("views", "Views and display"), ("attributes", "Attributes and graphic overrides"), ("tools", "Element tools and their settings"),
            ("edit", "Editing and design"), ("documents", "Documentation, layouts, navigator"), ("data", "Properties, schedules, model checks"),
            ("project", "Project, files, libraries, teamwork"), ("environment", "Work environment and preferences"),
            ("mep", "MEP and structural analysis"), ("addons", "Add-ons"), ("library", "Library developer")]

_ATTRIBUTES = re.compile(r"^(building materials|composites|fills|lines|surfaces|pens & color|attribute|graphic override|zone categories|"
                         r"mep systems|layers|show all layers|profile manager|operation profiles)|surface painter", re.I)
_DATA = re.compile(r"^(classification manager|property manager|calculation|element check|collision|design option)", re.I)
_VIEWS = re.compile(r"^(model view options|floor plan (scale|cut)|partial structure|renovation filter|photorender|select and manage scenes)", re.I)
_CATEGORY = [(r"^(04|14|15|26)", "views"), (r"^(12|19|20|21|22)", "tools"), (r"^(02|03|05|11|13)|^RichText", "edit"),
             (r"^(06|28)|^Navigator|^Drawing Manager|^Special Context", "documents"), (r"^(16|23|27)|^Issue|Model Review", "data"),
             (r"^(00|01|08|10)|^Teamwork|^Saving", "project"), (r"^(07|09)|^Palette", "environment"), (r"^(25|30)", "mep"),
             (r"^17", "addons"), (r"^59", "library")]

PLACEHOLDER = re.compile(r"^No .*(in list|files|lists|combinations|subtypes|recent files|recent objects|pen sets|filters|stories|pictures|open)$|"
                         r"^Add-On Commands in |^Recent |^3D Styles list$|^Graphisoft ID", re.I)
AVOID = re.compile(r"^(quit|exit|close project|new & reset|sign (in|out)|upload|download|check for updates|leave teamwork|force user|share|"
                   r"migrate|open/join|export to bimcloud|merge from bimcloud|manage bimcloud|open bimcloud|prepare for migration|"
                   r"project preview & architect|publish bimx|create support package|send(?! (backward|to back))|receive|release|reserve|rollback|"
                   r"clear all gdl|more (add-ons|objects) by|enable all informational|redefine all surfaces|import all surfaces|place all objects|"
                   r"test all library|disable library|add-on manager|updates and network|desktop ai|early access|start d5|live sync|sync |"
                   r"archicad help|learning center|open graphisoft|reset gdl)|connection\.*$|update in separate|new archicad session", re.I)
HAND = re.compile(r"^(-?adjust|split|stretch$|trim$|intersect$|intersect morph|offset|resize|fillet|curve & merge|drag|rotate( |$)|mirror|multiply|elevate|along |"
                  r"special align|special distribute|cut additional|create hole|define shell|subtract|union|unify|modify segmentation|"
                  r"place snap guide|create guide|create custom cutting|create cutting|pick plane|lock to guide|"
                  r"3d edit|orbit|walk|turn$|look to|explore|lateral|horizontal view|outline polygon with magic|capture profile|surface painter|"
                  r"create patch|split curtain|extract boundary|redefine boundary|split stair|quick rotate|place |set origin|set direction|"
                  r".*constraint$|scroll |pan$)", re.I)

# What the command does -> functions that do it too. T: Tapir (checked against its command list), O: official MCP tool.
API = [
    (r"^layers \(model|^show all layers|^layer settings", "T:GetLayers CreateLayers ModifyLayers CreateLayerCombinations ActivateLayerCombination"),
    (r"^model view options\.", "T:GetModelViewOptionDetails SetViewOptions", "partly: no function creates, renames or changes a stored combination"),
    (r"^3d styles\.", "T:Create3DStyles Change3DStyles Get3DStyleDetails", "partly: SetCurrent3DStyle always refuses"),
    (r"^3d projection settings", "T:Get3DProjectionSettings Set3DProjectionSettings"),
    (r"^filter and cut elements in 3d", "T:Get3DFilterAndCutSettings Set3DFilterAndCutSettings"),
    (r"^3d cutaway|cutting plane", "T:Get3DCutPlanes Set3DCutPlanes Set3DCutawayStatus"),
    (r"^set window size", "T:Get3DWindowSettings Set3DWindowSettings"), (r"^grids & background", "T:GetGridSettings SetGridSettings"),
    (r"^(fit in window)", "T:FitInWindow"), (r"^zoom to selection", "T:ZoomToElements"), (r"^(zoom in|zoom out|special zoom|actual size)", "T:SetZoom"),
    (r"^(re)?set (rotated grid|orientation)|^rotate orientation|^reset orientation", "T:SetViewRotation"),
    (r"^show (selection|all) in 3d|^hide selection in 3d", "T:ShowElementsIn3D"), (r"^redraw$", "T:RedrawCurrentDatabase"),
    (r"^rebuild", "T:RebuildView RebuildCurrentDatabase"), (r"^go to (story|layout)|^go (up|down) a story|^open (elevation|section|layout|master layout|worksheets|detail drawing|3d documents|interior)", "T:ChangeWindow O:switch_to_navigator_item"),
    (r"^(3d window|3d view)$", "T:ChangeWindow"), (r"^floor plan scale", "T:SetCurrentWindowDrawingScale"),
    (r"^floor plan cut plane", "O:get_floor_plan_cut_plane set_floor_plan_cut_plane"), (r"^partial structure", "T:GetStructureDisplay SetStructureDisplay"),
    (r"^renovation filter", "T:GetRenovationFilters SetActiveRenovationFilter", "partly: no function creates or changes a filter"),
    (r"^photorender(ing settings|.*projection)|^select and manage scenes", "T:GetRenderingScenes SetCurrentRenderingScene PhotoRender", "partly: scene settings not writable"),
    (r"^trace", "T:GetGhostStorySettings SetGhostStorySettings"), (r"survey point", "T:GetSurveyPointTransformation", "partly: read only"),
    (r"^building materials", "T:CreateBuildingMaterials GetBuildingMaterials"), (r"^composites", "T:CreateComposites GetComposites"),
    (r"^fills\.|^fill consolidation", "T:CreateFills GetFills ConsolidateFills"), (r"^lines\.|^linework consolidation", "T:CreateLines GetLines ConsolidateLines"),
    (r"^surfaces\.", "T:CreateSurfaces GetSurfaces", "partly: a texture cannot be removed"), (r"^pens & color", "T:CreatePenTables ModifyPens SetPens"),
    (r"^attribute manager|^replace attributes", "T:ImportAttributesFromProject DeleteAndReplaceAttributes ReindexAttributes RenameAttributes"),
    (r"^graphic override rules", "T:CreateGraphicOverrideRules ModifyGraphicOverrideRules DeleteGraphicOverrideRules"),
    (r"^graphic override combinations", "T:CreateGraphicOverrideCombinations ModifyGraphicOverrideCombinations"),
    (r"^zone categories", "T:CreateZoneCategories GetZoneCategories"), (r"^mep systems", "T:CreateMEPSystems GetMEPSystems"),
    (r"^profile manager|composite/profile", "T:CreateProfiles GetProfiles"),
    (r"^delete$", "T:DeleteElements DeleteNavigatorItems"), (r"^(drag|move selected)$|^nudge", "T:MoveElements"), (r"^drag (a copy|multiple)", "T:CopyElements"),
    (r"^rotate( a copy| multiple copies)?$|^quick rotate", "T:RotateElements RotateCopyElements"), (r"^mirror", "T:MirrorElements"),
    (r"^elevate", "T:ElevateElements"), (r"^resize", "T:ScaleElements"), (r"^split$", "T:SplitElements"), (r"^trim$|^trim elements to roof|^crop to single", "T:TrimElements"),
    (r"^merge (elements|walls|beams|columns)", "T:MergeElements"), (r"^(group|ungroup|autogroup|suspend groups|enable/suspend)", "T:CreateGroups UngroupElements SetSuspendGroupsMode"),
    (r"^(lock|unlock)$|^unlock all", "T:LockElements UnlockElements"), (r"^special (align|distribute)|^(horizontal|vertical) (left|center|right|top|bottom)$|^along ", "T:AlignElements DistributeElements"),
    (r"^(bring|send) (forward|to front|backward|to back)|^reset default order", "T:GetElementsInDrawOrder", "partly: read only for existing elements"),
    (r"^find & select", "T:GetElementsByCriteria FilterElements ChangeSelectionOfElements O:criteria_evaluator"), (r"^edit selection set", "T:CreateElementSets"),
    (r"^select all", "T:GetElementsByType ChangeSelectionOfElements"), (r"^solid element operations", "T:CreateSolidElementLinks CreateSolidOperations"),
    (r"^story settings|^edit story|^create new story|^delete this story|^rename story", "T:SetStories InsertStory DeleteStory ModifyStory"),
    (r"^relink home story", "T:SetElementFields"), (r"^modify (wall|slab) reference", "T:ModifyWalls ModifySlabs"), (r"^invert wall", "T:ModifyWalls"),
    (r"^collision detection", "T:GetCollisions"), (r"^update zones|^zones\.", "T:UpdateZones GetZoneLabelingSettings SetZoneLabelingSettings"),
    (r"^(wall|slab|column|beam|roof|shell|mesh|morph|object|lamp|zone|stair|railing|curtain wall|door|window|opening|skylight)$", "T:CreateWalls CreateSlabs CreateColumns CreateObjects O:place_wall place_stair place_railing"),
    (r"^(line|polyline|arc/circle|spline|hotspot|fill|figure|text|label)$", "T:CreateLineElements CreatePolylines CreateArcs CreateSplines CreateHatches CreateTexts CreateLabels"),
    (r"^(dimension|level dimension|angle dimension|radial dimension)$", "T:CreateAssociativeDimensions CreateLevelDimensions CreateAngleDimensions CreateRadialDimensions"),
    (r"^(section|elevation|interior elevation|detail|worksheet|camera|drawing|change|grid element)$", "T:CreateSections CreateElevations CreateInteriorElevations CreateDetailMarkers CreateWorksheetMarkers CreateCameras CreateDrawings CreateChangeMarkers CreateGridElements"),
    (r"^wall end$", "O:place_wall_end"), (r"^corner-window$", "O:place_corner_window"), (r"^(wall default|tool) settings$", "T:GetFieldsOfElementDefaults SetFieldsOfElementDefaults"),
    (r"^(duct|pipe|cable carrier) |^equipment$|^electrical (device|panel)$", "T:CreateMEPElements CreateMEPRoutingElements CreateElectricalDevices CreateElectricalPanels"),
    (r"^structural .*(load|link|support)$", "T:CreateAnalyticalLoads CreateAnalyticalLinks CreateAnalyticalSupports"), (r"^marquee$", "T:GetMarquee SetMarquee"),
    (r"^new 3d document|^rename 3d document|^delete 3d document", "T:Create3DDocuments RenameNavigatorItem DeleteNavigatorItems"), (r"3d document settings", "T:Get3DDocumentSettings Set3DDocumentSettings"),
    (r"independent (detail|worksheet)", "T:CreateDetails CreateWorksheets"), (r"independent (section|elevation)", "T:CreateSections CreateElevations"),
    (r"^new layout|^layout settings", "T:CreateLayout GetLayoutSettings SetLayoutSettings"), (r"^new master layout|^master layout settings", "T:GetLayoutSettings SetLayoutSettings", "partly: no function creates a master layout"),
    (r"subset", "T:CreateLayoutSubset ChangeLayoutSubsetSettings"), (r"^update( drawing.*| the drawing.*)?$|^fully update", "T:UpdateDrawings"),
    (r"^link drawing to|^link to original", "T:ChangeDrawingLink"), (r"^drawing settings|^crop drawing|^uncrop", "T:CreateDrawings GetDrawingContentBoxes", "partly"),
    (r"^save view and place|^place on layout", "T:CreateViewsInViewMap CreateDrawings"), (r"^view settings|view settings$", "T:GetViewSettings SetViewSettings"),
    (r"^(section|elevation|interior elevation) settings", "T:SetSectionsAndElevationsDetails SetInteriorElevationsDetails"), (r"^(detail|worksheet) settings", "T:ModifyDetailMarkers"),
    (r"^camera settings|^path|^modify this camera", "T:ModifyCameras ModifyCameraSets"), (r"^rename ", "T:RenameNavigatorItem"), (r"^delete ", "T:DeleteNavigatorItems"),
    (r"^new folder", "T:CreateViewMapFolder"), (r"^keynotes", "T:CreateKeynoteItems ModifyKeynoteItems CreateKeynoteLabels"), (r"^label .*selected elements", "T:CreateLabels"),
    (r"^reset renovation status", "T:SetRenovationStatusOfElements"), (r"^publish\.|^publishing prop", "T:PublishPublisherSet GetPublisherSets", "partly: sets cannot be created or changed"),
    (r"transmittal", "T:GetDocumentRevisions GetRevisionIssues ModifyRevisionIssues", "partly"),
    (r"^classification manager", "T:CreateClassificationSystems CreateClassificationItems ImportClassificationsXml"), (r"^property manager", "T:CreatePropertyDefinitions UpdatePropertyDefinitions ImportPropertiesXml"),
    (r"^calculation (units|rules)|^model rebuild options", "T:GetProjectPreferences SetProjectPreferences"), (r"^design option", "T:CreateDesignOptions CreateDesignOptionCombinations"), (r"^(new|modify|delete|show containing issue|add to new issue)\b.*", "T:CreateIssue DeleteIssue AttachElementsToIssue", "issue"),
    (r"link property objects", "T:SetLinkedPropertyObjectsOfElements"), (r"^open (element|component|zone) list", "T:GetQuantitiesOfElements GetElementTable"),
    (r"^open\.\.\.", "T:OpenProject"), (r"^save$|^save as", "T:SaveProject"), (r"^new\.\.\.", "T:NewProject"), (r"^project info", "T:SetProjectInfoField CreateProjectInfoFields"),
    (r"^project notes", "T:GetProjectNotes SetProjectNotes"), (r"^location settings|^set project north", "T:SetGeoLocation SetPlaceSettings"),
    (r"^library manager", "T:SetLibraries AddLibraries ModifyLibraryList CheckLibraries"), (r"^reload libraries", "T:ReloadLibraries"),
    (r"^hotlink module|^place hotlink|^break hotlink", "T:CreateHotlinkNodes CreateHotlinkInstances UpdateHotlinks BreakHotlinkNodes"), (r"^merge from file", "T:MergeFile"),
    (r"^save selection as module", "T:SaveAsModuleFile"), (r"^print", "T:PrintView"), (r"^create container", "T:SaveProjectAsArchive"),
    (r"^(working units|dimensions|reference levels|legacy|construction elements)\.", "T:GetProjectPreferences SetProjectPreferences"), (r"^auto intersection|^clean wall", "T:SetAutoIntersect"),
    (r"^edit object", "T:ModifyObjects"), (r"^physical model quality|^mep model quality|^model check", "T:RunActionCenterChecks"),
    (r"^load (categories|manager)", "T:CreateAnalyticalLoadGroups CreateAnalyticalLoadCases"), (r"^load combinations", "T:CreateAnalyticalLoadCombinations"),
    (r"analytical model generation", "T:UpdateAnalyticalModel SetAnalyticalGenerationSettingsToNoRule"), (r"^electrical project settings", "T:ModifyElectricalProjectSettings"),
    (r"^route specifications", "T:GetMEPPreferenceTables SetMEPPreferenceTableRows"), (r"^ifc translators|^ifc project manager", "T:GetIFCExportTranslators IFCFileOperation", "partly: translators cannot be changed"),
    (r"^element id manager", "T:SetDetailsOfElements"), (r"^search & replace text", "T:ChangeTextContent"), (r"^grid system", "T:CreateGridElements"),
    (r"^spell|^check duplicates", "T:GetElementTable", "partly"), (r"dimensioning", "T:CreateAssociativeDimensions CreateWallThicknessDimensions"),
    (r"^schedule|^scheme settings|^new schedule|^open schedule", "T:GetSchedules", "partly: read only"), (r"^convert selection to morph", "T:GetElementFields CreateMorphs", "partly"),
    (r"^(undo|redo|copy|cut|paste)$", "T:ExecuteAppCommand"), (r"^text style", "T:ModifyTexts"), (r"^element transfer|^(pick up|inject) parameters", "T:CreateFavoritesFromElements ApplyFavoritesToElements"),
]


def segment_of(c: dict) -> str:
    cat, text = c["category"], c["text"].strip()
    if re.match(r"^(05|06|07)", cat):
        for rx, seg in ((_ATTRIBUTES, "attributes"), (_DATA, "data"), (_VIEWS, "views")):
            if rx.search(text):
                return seg
    return next((seg for rx, seg in _CATEGORY if re.search(rx, cat)), "addons")


def api_of(c: dict) -> tuple[list[str], str]:
    text = c["text"].strip().replace("…", "...")
    for row in API:
        note = row[2] if len(row) > 2 else ""
        if note == "issue":
            if not c["category"].startswith("Issue"):
                continue
            note = ""
        if re.search(row[0], text, re.I):
            names, prefix = [], "Tapir"
            for w in row[1].split():
                if w[:2] in ("T:", "O:"):
                    prefix, w = ("Tapir" if w[0] == "T" else "MCP"), w[2:]
                names.append(f"{prefix} {w}")
            return names, note
    return [], ""


def opens_dialog(c: dict) -> bool:
    return bool(c["opensDialog"]) or c["text"].strip().endswith(("...", "…"))


def route_of(c: dict) -> tuple[str, list[str], str]:
    text = c["text"].strip()
    names, note = api_of(c)
    if AVOID.search(text):
        return "avoid", names, note
    if names and not note.startswith("partly"):
        return "api", names, note
    if opens_dialog(c):
        return "dialog", names, note
    if HAND.search(text):
        return "hand", names, note
    return "menu", names, note


def load(name: str):
    with open(os.path.join(INVENTORY, name), encoding="utf-8") as f:
        return json.load(f)


def commands() -> list[dict]:
    return [c for c in load("archicad-commands.json") if c["text"].strip() and not PLACEHOLDER.search(c["text"].strip())]


def fetch(port: int) -> None:
    from dialog_surfer import Surfer
    s = Surfer(port)
    cs = [c for c in s.tapir("GetAppCommands")["appCommands"] if not c["text"].startswith("Graphisoft ID")]     # the user's name
    os.makedirs(INVENTORY, exist_ok=True)
    for name, data in (("archicad-commands.json", [{**c["appCommandId"], **{k: c[k] for k in ("category", "text", "isEnabled", "opensDialog")}} for c in cs]),
                       ("tapir-commands.json", {"version": s.tapir("GetAddOnVersion")["version"],
                                                "commands": sorted(c["name"] for c in s.tapir("GetCommands")["commands"])})):
        with open(os.path.join(INVENTORY, name), "w", encoding="utf-8") as f:
            json.dump(data, f, ensure_ascii=False, indent=0)


def unknown_functions() -> list[str]:
    """Functions named in API that this Tapir or the official MCP does not have: a typo here, or an API change."""
    tapir, mcp = set(load("tapir-commands.json")["commands"]), set(load("official-mcp-tools.json"))
    names = {n for c in commands() for n in api_of(c)[0]}
    return sorted(n for n in names if n.split()[1] not in (tapir if n.startswith("Tapir") else mcp))


def overlap() -> str:
    """The dialog commands that a function covers too: which one to use."""
    both, part = [], []
    for c in commands():
        names, note = api_of(c)
        if names and opens_dialog(c) and not AVOID.search(c["text"].strip()):
            (part if note.startswith("partly") else both).append((segment_of(c), c["text"].strip(), ", ".join(names), note.removeprefix("partly").strip(": ")))
    out = ["# Dialog or function?", "", "**Rule: use the function whenever it does the whole job.** It needs no window, does not take over the screen, and does many",
           "elements in one call. Use a dialog only for what no function does, and only for that part of the job.", "",
           "Seen live: a function that answers \"done\" may still not keep the value (the texture of a surface). Read back; if it was not kept,",
           "use the dialog.", ""]
    for title, rows, last in ((f"## Use the function ({len({r[1] for r in both})})", both, False), (f"## Function first, dialog for the rest ({len({r[1] for r in part})})", part, True)):
        out += [title, "", "| Command | Segment | Function |" + (" Only by dialog |" if last else ""), "|---|---|---|" + ("---|" if last else "")]
        seen = set()
        for seg, text, names, note in sorted(rows):
            if text not in seen:
                seen.add(text)
                out.append(f"| {text} | {seg} | {names} |" + (f" {note or 'not worked out yet'} |" if last else ""))
        out.append("")
    return "\n".join(out)


def write() -> dict:
    os.makedirs(OUT, exist_ok=True)
    rows = collections.defaultdict(list)
    for c in commands():
        rows[segment_of(c)].append((c, *route_of(c)))
    totals = {}
    for key, title in SEGMENTS:
        seg = rows[key]
        n = totals[key] = collections.Counter(r[1] for r in seg)
        lines = [f"# {title}", "", f"{len(seg)} commands: " + ", ".join(f"{n[k]} {k}" for k in ROUTES if n[k]) + ". A route is a lead until a test proves it.", ""]
        for route in ("dialog", "hand", "menu", "api", "avoid"):
            part = sorted((r for r in seg if r[1] == route), key=lambda r: (r[0]["category"], r[0]["text"]))
            if not part:
                continue
            lines += [f"## {route}: {ROUTES[route]}", "", "| Command | Menu | Id | Functions |", "|---|---|---|---|"]
            for c, _, names, note in part:
                cell = (", ".join(names) + (f" ({note})" if note else "")).replace("|", "\\|")
                lines.append(f"| {c['text'].strip()} | {c['category'].replace('|', ' › ')} | {c['commandId']} | {cell} |")
            lines.append("")
        with open(os.path.join(OUT, f"{key}.md"), "w", encoding="utf-8") as f:
            f.write("\n".join(lines))
    head = ["# Control map", "", f"Archicad 30 commands against Tapir {load('tapir-commands.json')['version']} and the official MCP server. Made by python/control_map.py.", "",
            "| Segment | " + " | ".join(ROUTES) + " | all |", "|---|" + "---|" * (len(ROUTES) + 1)]
    for key, title in SEGMENTS:
        head.append(f"| [{title}]({key}.md) | " + " | ".join(str(totals[key][k]) for k in ROUTES) + f" | {sum(totals[key].values())} |")
    s = sum(totals.values(), collections.Counter())
    head.append("| **All** | " + " | ".join(f"**{s[k]}**" for k in ROUTES) + f" | **{sum(s.values())}** |")
    head += [""] + [f"- **{k}**: {v}" for k, v in ROUTES.items()] + ["", "Which one to use when both work: [overlap.md](overlap.md).", "", "A route is a lead until a test proves it.", ""]
    with open(os.path.join(OUT, "README.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(head))
    with open(os.path.join(OUT, "overlap.md"), "w", encoding="utf-8") as f:
        f.write(overlap())
    return {"all": dict(s), "dialog": {k: totals[k]["dialog"] for k, _ in SEGMENTS}}


ROUTES = {"api": "a function gives the same result", "menu": "no dialog, runs as a menu command", "dialog": "needs Dialog Surfer",
          "hand": "needs clicks in the drawing, no function known", "avoid": "never run by a test"}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--fetch", action="store_true")
    ap.add_argument("--port", type=int, default=19723)
    a = ap.parse_args()
    if a.fetch:
        fetch(a.port)
    if bad := unknown_functions():
        print("not in the function lists:", bad)
    print(json.dumps(write(), indent=1))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
