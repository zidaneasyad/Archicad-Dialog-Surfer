# Dialog Surfer roadmap

**Goal:** an AI agent can reach every Archicad command that a person can reach through a dialog, by asking for the
result ("make a 3D Document", "turn on Override Surfaces"), never for a dialog, and without a click.

Status key: ✅ done · 🟡 built, not yet tested live · ⬜ planned · 🔴 out of reach (logged as a gap)

| # | Milestone | Version | Status | Needs a restart of Archicad |
|---|---|---|---|---|
| M0 | See every dialog | 0.1 | ✅ | — |
| M1 | First write from inside | 0.1 | ✅ | — |
| M2 | Callable like any Archicad command | 0.2 | 🟡 | 1 (shared with M3) |
| M3 | Read everything a dialog shows | 0.3 | 🟡 | 1 (shared with M2) |
| M4 | Census: the map of every dialog | 0.3 | 🟡 | — (runs live) |
| M5 | Reliable writes beyond text | 0.5 | ⬜ | 1 |
| M6 | Prompts and file dialogs | 0.3 | 🟡 | — (in 0.3) |
| M7 | Agents use it without knowing | 0.3 | 🟡 | — |
| M8 | Install anywhere | 0.3 / 1.0 | 🟡 | — |
| M9 | macOS | 1.x | ⏸ on hold | Mac to test |

**Testing:** all milestones built so far are tested together in one Archicad session: [TESTING.md](TESTING.md).

Order: M2 → M3 → M4 → M5, M6 → M7 → M8 → M9. M5 and M6 do not depend on each other. M4 tells M5 and M7 which
dialogs matter, so it comes before them.

---

## M0 · See every dialog ✅
`DG::ApplicationObserver` fires for every modal dialog; the dialog is read 0.4 s after it opens, tab pages included.
- **Proven:** New 3D Document, Layers, Model View Options, Wall Selection Settings (263 items, all six sections).
- **Evidence:** [probe-results/](probe-results/).

## M1 · First write from inside ✅
Arm file → `DGSetItemText` → `PostCloseRequest(Accept)`.
- **Proven:** an isometric 3D Document of the selection, made with no click. Both fields read back correctly, and the dialog closed 32 ms after it was filled.

## M2 · Callable like any Archicad command 🟡
JSON commands in the namespace `DialogSurfer` (`RunDialogCommand`, `Arm`, `GetLastResult`, `GetVersion`), field
addressing by panel and item, `long` / `real` values, `steps` for nested dialogs, 15 s arm expiry, Python client.
- **Acceptance (one run, test project):**
  1. `GetVersion` answers `0.2.0`.
  2. `Surfer.new_3d_document(...)` makes a 3D Document with the given name and ID, and `GetLastResult` = `applied` with matching read-back.
  3. An arm for a dialog that never opens shows `expired` in `GetLastResult` after its timeout.
  4. `RunDialogCommand` is refused while a dialog is open.
- **Left over:** each test 3D Document must be deleted by hand (no API deletes 3D Documents).

## M3 · Read everything a dialog shows 🟡
Built in 0.3.0 (not yet tested live): visibility, folded state, labels, picker type and value, list and tree rows,
UC popup selection, palettes and modeless dialogs (`ReadOpenWindows`), one JSON line per dialog in
`%TEMP%\DialogSurfer.dialogs.jsonl`.

What M0 found but could not read:
| Dark spot | Plan |
|---|---|
| Pen, fill, surface and line-type pickers (`UC::UC257`, `UC::PopupControl`) | `UC257GetType` / `UC257GetData`, `UCPopup` getters |
| List and tree rows (Classification list, Floor Plan and Section tree, Layers table) | `DGListGetItemText`, tree-view item getters; hierarchical table: probe |
| Empty panels (Wall 20180/20182, 7 in MVO) | Look for child panels hosted by user items |
| Which sections are folded | Log `RollDown::IsExpanded()` |
| Hidden template fields (~100 zero-value edits in Wall) | Log `IsVisible()`; skip hidden items |
| Field names | Pair every field with its nearest label: `"Junction Order" → 20452/15` |
| Palettes (Info Box, Navigator, Organizer) | `DG::GetFirstPalette`, read on request through a JSON command |
- **Acceptance:** the Wall Selection Settings dump shows the picker values, the tree rows, labels for every visible field, and no hidden templates; Info Box read on request.

## M4 · Census: the map of every dialog 🟡
Built in 0.3.0 (not yet run): [python/census.py](python/census.py), with the "any dialog, Cancel only" arm (`title: "*"`).

The add-on lists every menu command whose text ends in "..." (Tapir's `opensDialog` rule), opens each one in the
test project with an arm that presses **Cancel**, and writes one catalogue:
`catalogue/<archicad version>.json` → per command: dialog title, panels, items, labels, value types, nested dialogs.
- **Safety:** Cancel only; a skip list for commands that change the model, close the project or quit; the run stops at
  the first dialog it can't close; the element count is compared before and after.
- **Acceptance:** catalogue covers every dialog command not on the skip list; no dialog left open; the model is unchanged.
- **Output for people:** a coverage table (dialog → readable / writable / dark), which feeds the gap log.

## M5 · Reliable writes beyond text ⬜
The risk: some dialogs only take a value after a real click, so a value set by code may be ignored on OK.
| Route | For |
|---|---|
| Item write + read back through the API after OK (`long`, `real`) | Every dialog; tells which items need a click |
| **Settings-panel hook** (`APIToolUIPanel` + `IAPIToolUIData::SetAPIElement`): Dialog Surfer adds its own panel to every tool's settings dialog and edits the element the dialog holds, with the dialog notified | Tool settings dialogs (Wall, Slab, Object, Door…) |
| Simulated click on the item, if a DG route exists | Items that ignore a plain write |
- **Acceptance, three recipes verified through the API after OK:**
  1. Wall Junction Order changed through Wall Settings.
  2. A new Model View Options combination made through **MVO › New...**, a nested dialog (closes the "MVO cannot be created" gap if it works).
  3. Object **Override Surfaces** switched on and rendered in 3D (closes the "Object surface override" gap if it works).

## M6 · Prompts and file dialogs 🟡
Built in 0.3.0 (not yet tested live): non-DG dialogs found as windows of Archicad's main thread, logged with their
controls, filled by control id, pressed by OK / Cancel or by button text.

Alerts ("Save changes?", delete warnings) and Windows Open/Save/Import dialogs are not DG dialogs. Dialog Surfer runs
inside Archicad's process, so it can find them by Win32 (`EnumThreadWindows`) and press a named button or fill the file
name. Same arm rules: exact title, one shot, expiry.
- **Acceptance:** a "Save changes?" prompt answered with the armed button; an Import dialog filled with a path and confirmed.

## M7 · Agents use it without knowing 🟡
Python part built in 0.3.0: `find_field` / `run_by_label` (fields by label from a census catalogue), `answer_prompt`,
`read_open_windows`, `disarm`. MCP tools added to `archicad-architect` (loads, 106 tools): `dialog_surfer_status`,
`run_archicad_dialog` (fields by id or by label), `create_3d_document` (Dialog Surfer when loaded, else Tapir),
`read_archicad_palette`, `answer_archicad_prompt`. FDOC needs no change: Tapir `Create3DDocuments` already covers it.

- **Recipe library:** one function per result (`new_3d_document`, `set_junction_order`, `new_mvo`, ...), built from the M4 catalogue, using labels instead of item IDs, with read-back through the API.
- **Tools:** the same recipes as tools in `archicad-architect` (and in FDOC: `new_3d_document` uses Dialog Surfer when it is loaded, otherwise the other routes).
- **Errors an agent can act on:** "Dialog Surfer not installed", "command not enabled: needs a selection", "dialog did not match".
- **Acceptance:** an agent asked "make an isometric 3D Document of the selection" does it with no mention of dialogs in its tool calls.

## M8 · Install anywhere (1.0) 🟡
Built: GitHub Actions builds every push (DevKit downloaded per build) and attaches the `.apx` to the pre-release of a
pushed `v*` tag; [install.ps1](install.ps1) downloads the newest release into Archicad's own `Add-Ons` folder (no
Add-On Manager steps), and `-Uninstall` removes it. Still to do: the clean-machine test.

- `.apx` on GitHub Releases, one per Archicad version; install guide; version check in `GetVersion`.
- Optional: an installer that adds it to the Add-On Manager list.
- **Acceptance:** a fresh Archicad 30 machine, no DevKit: installed from the release, `GetVersion` answers, the M2 test passes.

## M9 · macOS ⏸ on hold
Started, then paused: the source has a platform layer (temp paths, timers, time, class names) and the Windows-only
code is fenced off. The CI's `macos` job is in the workflow but switched off (`if: false`); its DevKit setup was not
finished. On macOS, prompts and file dialogs are not handled yet (M6 is Win32).

Same DG library on Mac, so the add-on code should carry over. Needs a Mac build, Apple code signing and notarisation,
and its own test of the observer and of M6 (no Win32 there: use Cocoa windows).
- **Acceptance:** M2 test passes on Archicad 30 for Mac.

## Out of reach 🔴
Commands that need clicks in the drawing (Split, Trim, Offset, Magic Wand, Adjust) don't open a dialog, so there is
nothing for Dialog Surfer to fill. Use the API equivalent where one exists; otherwise log it as a gap.

## How each milestone is worked
- **One live test run per milestone**, in a test project, never a production file. The test reads results back through the API.
- **Archicad locks the loaded add-on:** build into a separate folder, quit Archicad, swap the file, restart. Milestones are batched so two of them share one restart (M2 with M3).
- **Suggested model and effort per milestone:**
  - M3 and M6: standard tier. They are known APIs, so it's mostly typing and checking.
  - M4: standard tier. The skip list needs care.
  - M5 and the settings-panel hook: strong tier. It's an unknown API with a real risk of silent failure.
  - M7: standard tier.
  - M8: light tier.
