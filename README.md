# Dialog Surfer

**An Archicad add-on that lets automation get through Archicad's own dialogs.**

Have you ever started an automated task in Archicad, only to find later that it had quietly paused or stopped because
a dialog window was open? Or found that the tool you needed can't be reached through the API at all, only through a
dialog? Do you want Tapir, or your AI agent, to be able to work a dialog window?
**Dialog Surfer is the answer.**

> **Dialog Surfer MUST be installed in Archicad to fully automate Archicad from inside.** Without it, any command
> whose only route is a dialog (New 3D Document, settings that only a dialog exposes, nested "New..." prompts) stops
> an AI agent, a Tapir script or an MCP server: while a modal dialog is open, Archicad answers every JSON API call with
> error 4001 *"Invalid program status (there is an open modal dialog)"*, and nothing outside can reach the dialog's
> fields. With Dialog Surfer loaded, the dialog is filled and confirmed from inside Archicad, so the workflow carries on.

## What it is
A small C++ add-on (Archicad 30, Windows) that sits inside Archicad and watches its dialog library
(`DG::ApplicationObserver`). Every time Archicad opens a modal dialog, Dialog Surfer reads it 0.4 s later: title,
every item, every tab page, with text and values.

- **Unarmed it is read-only.** It only writes what it sees to `%TEMP%\DialogSurfer.log`.
- **Armed, it acts on one named dialog.** "Arm, then fire": the caller says *which* dialog (exact title), *which* fields
  to set, and *which* button to press. Then it runs the menu command. Dialog Surfer fills that dialog and presses
  OK (or Cancel). Any other dialog is left untouched, and an arm that isn't used within its timeout (default 15 s) is
  dropped, so it can never act on a dialog the user opens later.

## Seamless: called like any Archicad command
Dialog Surfer registers its own JSON commands on Archicad's JSON port (19723 and up), next to Tapir's. Anything that
talks to Archicad can call them through `API.ExecuteAddOnCommand`: a Python script, a Tapir script, the official
Archicad MCP server, your own MCP server. An agent never has to "use Dialog Surfer": a tool such as
`create_3d_document(ref_id, name)` calls it underneath.

| Command (namespace `DialogSurfer`) | What it does |
|---|---|
| `RunDialogCommand` | Arms, then posts a menu command (`commandId`, e.g. 19461 New 3D Document). Returns at once; the dialog is filled and closed about 0.4 s after it opens |
| `Arm` | Arms for a dialog that something else opens |
| `ReadOpenWindows` | Reads the palettes (Info Box, Navigator…) and modeless dialogs open now, with their items |
| `GetLastResult` | `idle` / `armed` / `applied` / `expired` / `refused`, plus the read-back of every field it set |
| `GetVersion` | Version, and whether the observer is attached |

A step is `{"title": "...", "fields": [...], "press": "accept|cancel|none"}`. A field is
`{"panel": <tab page id, 0 = the dialog>, "item": <id>, "text" | "long" | "real": <value>}`: item and panel IDs are
the ones the log shows. `steps: [...]` arms several dialogs in the order they open (a dialog opened from a dialog). Prompts ("Save changes?")
and Windows file dialogs are handled too: their fields are addressed by control id, and `press` may be a button's text.
`title: "*"` matches any dialog, but only to Cancel it (used by the census).

Every dialog seen is also written as one JSON line to `%TEMP%\DialogSurfer.dialogs.jsonl`, with each field's label,
value, picker type (pen, fill, surface…), folded state and list/tree rows.
[python/census.py](python/census.py) opens and cancels every dialog command in a test project and writes a catalogue,
so recipes can name fields by label: `run_by_label(catalogue, cmd, "Wall Selection Settings", {"Junction Order": 9})`.

For agents: the `archicad-architect` MCP server has tools on top of these (`run_archicad_dialog`, `create_3d_document`,
`read_archicad_palette`, `answer_archicad_prompt`, `dialog_surfer_status`).

Python (standard library only, [python/dialog_surfer.py](python/dialog_surfer.py)):
```python
from dialog_surfer import Surfer
s = Surfer(19723)
s.new_3d_document("ISO-1", "Isometric front-left")     # opens, fills and confirms "New 3D Document"
s.run_dialog_command(19461, "New 3D Document", [{"item": 4, "text": "ISO-2"}, {"item": 6, "text": "Another"}])
```
Raw JSON:
```json
{"command": "API.ExecuteAddOnCommand", "parameters": {
  "addOnCommandId": {"commandNamespace": "DialogSurfer", "commandName": "RunDialogCommand"},
  "addOnCommandParameters": {"commandId": 19461, "title": "New 3D Document",
    "fields": [{"item": 4, "text": "ISO-1"}, {"item": 6, "text": "Isometric front-left"}], "press": "accept"}}}
```
The arm file `%TEMP%\DialogSurfer.arm` is a second, file-based way to arm it (see the header of
[addon/Src/DialogSurfer.cpp](addon/Src/DialogSurfer.cpp)).

## Only reachable through a dialog (found so far)
Features that a person can reach in Archicad 30 but that neither the **official Archicad MCP server** nor **Tapir 3.0.0**
can, checked against both command lists (2026-12-21). This list grows with the census ([ROADMAP.md](ROADMAP.md) M4),
which opens every dialog command and compares it with both APIs.

| Feature | Where in Archicad | Official MCP | Tapir 3.0.0 | Dialog Surfer |
|---|---|---|---|---|
| **Create, edit or rename a Model View Options combination** | Document › Model View › Model View Options... | Lists combinations and switches the current one only | Reads stored combinations only; its own docs: "the Archicad API has no function to change, rename or create a stored combination" | The whole dialog reads (every option row, check box and pop-up); the write recipe, including the nested "New..." dialog, is M5 |
| **Make a 3D style the current one** in the 3D window | View › 3D Styles... | No 3D style field | Creates, changes and lists 3D styles; no "set current" | Not probed yet (census) |
| **Remove a Surface's texture** | Options › Element Attributes › Surfaces... | — | Overwriting a surface keeps its texture (no way to clear it) | Not probed yet (census) |

**Dialogs that stop automation** (not features, but they freeze a script until someone clicks): for example a modal dialog raised
during railing creation on another story, after which every API call times out. Dialog Surfer logs every such dialog
and `answer_prompt` / `Arm` can answer it.

**No longer dialog-only** (the API has caught up; kept here so nobody builds a dialog route for them):
| Feature | Now reachable through |
|---|---|
| New 3D Document | Tapir `Create3DDocuments` |
| An Object's "Override Surfaces" | Tapir 3.0 `ModifyObjects` (`useObjectMaterials` false + `surfaceId`): to confirm live |
| Moving an Opening by a transformation | Tapir 3.0 `SetOpeningDetails` now lists a transformation: to confirm live (it was refused in an earlier version) |

## Status
Milestones and plan: [ROADMAP.md](ROADMAP.md).

| | |
|---|---|
| Read any Archicad dialog, including fields inside tab pages | **Proven** (Archicad 30 INT) |
| Fill text fields and press OK from inside (arm file) | **Proven**: New 3D Document made with no click |
| JSON commands, deeper reading, census, prompts and file dialogs, labels | v0.3.0: compiles; **not yet tested live** ([TESTING.md](TESTING.md)) |
| Check box, pop-up and number values (`long`, `real`) | Not yet tested: some dialogs only update on a real click, so read the result back through the API |
| Nested dialogs (`steps`) | Not yet tested |
| Alerts ("Save changes?") | Seen, but they are not DG dialogs: not readable from inside |
| Archicad-drawn pickers (pen, fill, surface), layer table | Found, values not read yet |
| macOS | Compiles in CI (experimental, unsigned); not tested in Archicad for Mac; prompts and file dialogs Windows-only |

## Probe results (Archicad 30 INT, a test project)
1. **The hook fires for all of Archicad's own dialogs.** The dialog can't be found at `ModalStateBegin`, but 0.4 s later
   it can, fully filled. Example: New 3D Document has items 1 OK, 2 Cancel, 4 reference ID, 6 name.
2. **Settings dialogs keep their fields inside tab pages**, reached with `DG::TabControl::GetTabPage`. Model View Options
   reads completely: each element row's pop-up value and check boxes with labels (panel 1254 doors/windows, 1256 stair,
   1265 railing). 7 panels show no items, and the Layers table (`DGHierarchicalTableView`) is not readable yet.
3. **First write.** An isometric 3D Document of the selection was made with no click: Tapir
   `Set3DProjectionSettings` (Isometric, azimuth 180) → menu command 1807 "Show Selection/Marquee" → arm → menu command
   19461 "New 3D Document". Dialog Surfer set and read back both fields, then pressed OK; the dialog closed 32 ms later.
4. **Wall Selection Settings**: 263 items of 32 control types, with real values (heights, angles, structural flags,
   junction order), including the Model panel's "Override Surfaces" pickers with the surface names.
   ([probe-results/](probe-results/))

## Install (users)
**Quickest:** quit Archicad, then run [install.ps1](install.ps1) (right-click › Run with PowerShell). It downloads the
newest release into Archicad 30's own `Add-Ons` folder, which Archicad loads at start. `install.ps1 -Uninstall` removes it.

By hand:
1. Download the `.apx` from [Releases](https://github.com/zidaneasyad/Archicad-Dialog-Surfer/releases) (latest: [v0.2.0, pre-release, Archicad 30 Windows](https://github.com/zidaneasyad/Archicad-Dialog-Surfer/releases/tag/v0.2.0)) and put it in a folder of your choice (for example `Documents\Archicad Add-Ons`).
2. Archicad: **Options › Add-On Manager › Edit list of available Add-Ons › Add...**, pick the file, tick it, then restart Archicad.
3. Check: the log `%TEMP%\DialogSurfer.log` starts with `Dialog Surfer 0.2.0 loaded`.

The add-on carries its developer ID in its resources (MDID), so it loads in a full Archicad licence with no DevKit.
It must be built for the matching Archicad version (this one: 30).

## Build (developers)
Every push is built by GitHub Actions ([.github/workflows/build.yml](.github/workflows/build.yml)): Windows, plus an
experimental macOS job. Pushing a tag `v*` attaches the builds to that tag's pre-release.

Locally:
Needs Visual Studio 2022 (v143), CMake 3.19+, and the [Archicad API DevKit 30.3000](https://github.com/GRAPHISOFT/archicad-api-devkit/releases/tag/30.3000).
The DevKit's build scripts are under Graphisoft's licence, so they are not in this repo: copy
`Examples/AddOnCommandTest/Tools` from your DevKit to `addon/Tools`.
```bat
set AC_DEVKIT=<path to>\Archicad API DevKit 30.3000
cmake -S addon -B build -G "Visual Studio 17 2022" -A x64 -T v143
cmake --build build --config RelWithDebInfo
```
Output: `build\RelWithDebInfo\DialogSurfer.apx`. Archicad locks a loaded `.apx`, so quit Archicad before rebuilding.
To build under your own name, put your own developer ID and local ID in `addon/RFIX/DialogSurferFix.grc` (`'MDID'`).

## Safety rules built in
- It acts only on a dialog whose **exact title** matches the arm, and only once per arm.
- An unused arm expires (default 15 s).
- `RunDialogCommand` refuses to run when a dialog is already open, when the command does not exist, or when it is not
  enabled now.
- Unarmed it never sets an item or closes a dialog.

## Licence
Open source under the [MIT licence](LICENSE).
