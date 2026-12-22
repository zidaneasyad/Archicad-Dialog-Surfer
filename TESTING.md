# Live tests

Only in the dummy project (`Dialog Surfer test.pln`); the scripts refuse any other. Close it **without saving** at the end:
that removes everything the tests made. Windows, English Archicad 30, Tapir 3.1.

## Before
1. Quit Archicad, swap `DialogSurfer.apx`, start Archicad. Close other work.
2. No dummy project yet: open a new blank project and run
   `python python/dummy_project.py --build "<folder>/Dialog Surfer test.pln"`.
   It makes a twin pair (A and B) of 7 kinds of wall, slabs, beams, column, roof, mesh, morph, object, zone, window and door,
   plus two 3D styles and two layer combinations. Otherwise open the saved one.

**Twin method:** change A through the API and B through the dialog, then compare every field of both.

## v0.4
| Stage | Command | What it proves |
|---|---|---|
| Look | `python python/live_test.py --stage look` | Dialog Surfer sees dialogs, a dialog in a dialog, rows, warnings and settings dialogs, and leaves them alone |
| Cancel | `... --stage cancel` | It closes dialogs, warnings and file dialogs with Cancel; failures end in Cancel; bad input is refused |
| Confirm | `... --stage confirm` | 3D Document, MVO combinations (made, edited, compared), 3D style, 7 kinds of wall by API and by dialog, Junction Order, settings hook |
| Pick | `... --stage pick` | Pop-up, reference line, icon strip, material, layer and surface by exact name, table value, library object, live mode |

Look and cancel stop at the first failure; confirm goes on while no dialog is left open. `--only P4` repeats one test. Reports go
to `test-results/`. [python/outside.py](python/outside.py) watches from outside Archicad and cancels whatever is left open.

If Archicad misbehaves with the settings hook: quit it, create an empty `%TEMP%\DialogSurfer.nohook` and start again.

## Everything else, by segment
For each segment: open and read every dialog (always Cancel), read the coverage table, write recipes for what
matters, test them on twins, log what stays out of reach as a gap.

    python python/census.py --list
    python python/census.py --segment views          # what it would open
    python python/census.py --segment views --run

With an empty `%TEMP%\DialogSurfer.deep` the log also shows what dark controls are made of. The run compares a snapshot of the
project (elements, attributes, MVO, 3D styles, overrides, preferences, tool defaults) every 10 dialogs and stops when it changed.

[control-map/](control-map/README.md) lists every Archicad command with its route: API, menu, dialog, hand (a gap) or avoid.

## Results, 2026-12-22 (Archicad 30 INT, Tapir 3.1)
- All 34 tests pass on the final build (the calculation units test was dropped: Tapir sets them). Eleven MCP tools passed through the real server.
- A close request is not always OK: Renovation Filter Options closes without saving, and was reported as applied. The add-on now presses the real OK button.
- Tapir auto close closes the dialog before it is filled in. The client raises an error that says so.
- P1 and P2 make new items, so they pass once per session: close without saving to repeat them.
- 12 random building materials picked by name: 12 right, checked in the model.
- Traps met: a picker took a **wrong row and still reported success** (row positions count from the panel, not the list), so the
  row under the click is now checked first. Enter must wait for the arrow keys. A section unfolded by code shows no table edits.
- Archicad crashed twice on Tapir's `GetGridSettings` while the Edit Database list window was in front, and once when a palette closed
  with WM_CLOSE from outside was opened again. The scripts avoid both.
- Live mode lost about 1 answer in 22: the client held the answer file open while the add-on replaced it. Now 0 of 300.
- A command that waits for a click in the model blocks the JSON interface; `outside.escape(pid)` ends it.
- Greyed-out add-on commands often run anyway: `census.py --greyed`.

## Seen before v0.4 was loaded (2026-12-22, with Tapir and outside.py)
- 40 tool settings dialogs open and cancel; nothing in the project snapshot changes.
- In a nested dialog the parent window is disabled, and `GetFirstModalDialog` returns the inner dialog first. Order of events:
  Begin, Increased, Increased, Decreased, End, Decreased.
- Archicad's alerts are plain `#32770` windows with hidden, disabled spare buttons. One with only an OK button ignores WM_CLOSE.
- Tapir `SetElementFields`: `useObjMaterials` works; `wallConnPriority` is not kept; Junction Order is `sequence` = 4200 + 100 × the number (small values were tried first, so it looked impossible).
