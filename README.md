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
talks to Archicad can call them through `API.ExecuteAddOnCommand`: a Python script, a Tapir script, your own
MCP server. (Not through the official Archicad MCP server or `tapir-archicad-mcp`: their tools cannot call another add-on's commands.) An agent never has to "use Dialog Surfer": a tool such as
`create_3d_document(ref_id, name)` calls it underneath.

| Command (namespace `DialogSurfer`) | What it does |
|---|---|
| `RunDialogCommand` | Arms, then posts a menu command (`commandId`, e.g. 19461 New 3D Document). Returns at once; the dialog is filled and closed about 0.4 s after it opens |
| `Arm` | Arms for a dialog that something else opens |
| `ReadOpenWindows` | Reads the palettes (Info Box, Navigator…) and modeless dialogs open now, with their items |
| `GetLastResult` | `idle` / `armed` / `applied` / `failed` / `expired` / `refused`, plus the read-back of every field it set |
| `GetVersion` | Version, and whether the observer is attached |

A step is `{"title": "...", "fields": [...], "press": "accept|cancel|none"}`. A field is
`{"panel": <tab page id, 0 = the dialog>, "item": <id>, "text" | "long" | "real": <value>}`: item and panel IDs are
the ones the log shows. `steps: [...]` arms several dialogs in the order they open (a dialog opened from a dialog). Prompts ("Save changes?")
and Windows file dialogs are handled too: their fields are addressed by control id, and `press` may be a button's text.
`title: "*"` matches any dialog, but only to Cancel it (used by the census).

**Real input (0.4).** Some dialogs ignore a value set by code. So a field can also act the way a person does, and it can be
found by its label instead of its ID: `{"find": "New...", "click": true, "opens": true}`. Actions: `click`, `check`, `type`,
`row` / `rowIndex`, `choose` / `chooseIndex` (pop-ups, icon strips and pick lists such as the reference line). Folded sections open by themselves. A click with `opens` waits while the next step (`"nested": true`) handles the dialog it opens.
A prompt (a warning, "Save changes?") is confirmed only by a step with its exact title.
Unknown keys and values of the wrong type are refused before anything opens. **If any field fails, or does not keep its value, the dialog is cancelled**, never confirmed half-filled, and `GetLastResult` says `failed` and why.

**Live mode.** With `"live": true` the dialog stays open and takes one command after the other: read, change, look again, then OK
or Cancel. In Python: `with s.live_settings([guid], "Wall") as d:` and then `d.do(...)`, `d.find(...)`, `d.ok()`. Leaving without `ok()` cancels;
so does a minute of silence. `d.pick(panel, item, "Brick - Red")` picks a material, layer or surface by its exact name: never a near
match, and the button must show that name afterwards. Choosing *which* one is up to you or your agent; Dialog Surfer only picks what it is told.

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
can, checked against both command lists (2026-12-21; Tapir 3.1.0 checked 2026-12-22, no change to this table). This list grows with the census ([ROADMAP.md](ROADMAP.md) M4),
which opens every dialog command and compares it with both APIs.

| Feature | Where in Archicad | Official MCP | Tapir 3.0.0 | Dialog Surfer |
|---|---|---|---|---|
| **Create, edit or rename a Model View Options combination** | Document › Model View › Model View Options... | Lists combinations and switches the current one only | Reads stored combinations only; its own docs: "the Archicad API has no function to change, rename or create a stored combination" | The whole dialog reads (every option row, check box and pop-up); recipes `new_model_view_options` / `edit_model_view_options`, confirmed live 2026-12-22 |
| **Make a 3D style the current one** in the 3D window | View › 3D Styles... | No 3D style field | Creates, changes and lists 3D styles; no working "set current" | Recipe `set_current_3d_style`, confirmed live 2026-12-22 |
| **A wall's Junction Order** | Wall Selection Settings | — | Written values are not kept, on any path (seen live 2026-12-22) | Recipe `set_junction_order`, confirmed live 2026-12-22 |
| **Remove a Surface's texture** | Options › Element Attributes › Surfaces... | — | Overwriting a surface keeps its texture (no way to clear it) | Recipe `remove_surface_texture`, confirmed live 2026-12-22 |
| **Create a renovation filter** | Document › Renovation › Renovation Filter Options... | Lists and switches filters only | Lists and activates filters only | Recipe `new_renovation_filter`, confirmed live 2026-12-22 |

**Dialogs that stop automation** (not features, but they freeze a script until someone clicks): for example a modal dialog raised
during railing creation on another story, after which every API call times out. Dialog Surfer logs every such dialog
and `answer_prompt` / `Arm` can answer it.

**Which one to use: Tapir or Dialog Surfer?** Tapir first, always: a dialog is the last resort. [control-map/overlap.md](control-map/overlap.md) lists every command both can do. Tapir's `SetDialogAutoClose`
also closes dialogs, but always with their *default* button and without filling anything. Keep it **off** while Dialog
Surfer works: it closes the dialog first and nothing is filled in (tested 2026-12-22; the Python client says so).

**No longer dialog-only** (the API has caught up; kept here so nobody builds a dialog route for them):
| Feature | Now reachable through |
|---|---|
| New 3D Document | Tapir `Create3DDocuments` |
| Calculation units and rules | Tapir `SetProjectPreferences` |
| Most element settings | Tapir `SetElementFields`, or the `Modify...` command of the element |
| An Object's "Override Surfaces" | Tapir `SetElementFields` (`useObjMaterials` false): confirmed live 2026-12-22 by reading the field back |
| Moving an Opening by a transformation | Tapir 3.0 `SetOpeningDetails` now lists a transformation: to confirm live (it was refused in an earlier version) |

**Short list of what is new, and what is only read so far:** [control-map/new-commands.md](control-map/new-commands.md).

**The whole picture:** [control-map/](control-map/README.md) lists every Archicad command with the way an agent can reach it.

## Status
Milestones and plan: [ROADMAP.md](ROADMAP.md).

| | |
|---|---|
| Read any Archicad dialog, including fields inside tab pages | **Proven** (Archicad 30 INT) |
| Fill text fields and press OK from inside (arm file) | **Proven**: New 3D Document made with no click |
| JSON commands, deeper reading, prompts and file dialogs, labels | **Proven** 2026-12-22 ([TESTING.md](TESTING.md)) |
| Real clicks, nested dialogs, settings hook | **Proven** 2026-12-22 |
| Pickers (material, layer, surface, library object, reference line, icon strips, table values), live mode | **Proven** 2026-12-22 on walls and objects; other tools use the same controls but were not tried |
| Census | 144 different windows opened, read and cancelled, a few of them only warnings. Some commands need a selection first |
| Print, Page Setup | Not readable from inside; [python/outside.py](python/outside.py) can cancel them |
| Previews and areas drawn by Archicad itself | Not readable |
| macOS | On hold. The source is prepared for it, but there is no Mac build yet |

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
1. Download the `.apx` from [Releases](https://github.com/zidaneasyad/Archicad-Dialog-Surfer/releases) (latest: [v0.4.0, pre-release, Archicad 30 Windows](https://github.com/zidaneasyad/Archicad-Dialog-Surfer/releases/tag/v0.4.0)) and put it in a folder of your choice (for example `Documents\Archicad Add-Ons`).
2. Archicad: **Options › Add-On Manager › Edit list of available Add-Ons › Add...**, pick the file, tick it, then restart Archicad.
3. Check: the log `%TEMP%\DialogSurfer.log` starts with `Dialog Surfer 0.4.0 loaded`.

The add-on carries its developer ID in its resources (MDID), so it loads in a full Archicad licence with no DevKit.
It must be built for the matching Archicad version (this one: 30).

## Build (developers)
Every push is built by GitHub Actions ([.github/workflows/build.yml](.github/workflows/build.yml)) on Windows (a macOS
job is there but switched off). Pushing a tag `v*` attaches the builds to that tag's pre-release.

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
- An unused arm expires (default 15 s). If something unexpected keeps an armed dialog open past that time, it is cancelled, never confirmed. A dialog that you open yourself over an armed one is cancelled too.
- A first dialog whose title does not match is left open for you: close it by hand.
- `RunDialogCommand` refuses to run when a dialog is already open, when the command does not exist, or when it is not
  enabled now.
- Unarmed it never sets an item or closes a dialog.

## Licence
Open source under the [MIT licence](LICENSE).
