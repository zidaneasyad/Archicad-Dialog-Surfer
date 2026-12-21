# One test session for v0.3 (M2, M3, M4, M6, M7)

Everything below runs in **one Archicad session**, in a test project only (its name must contain "test").
Order matters: each step relies on the one before. About 20 minutes plus the census run.

## Before
1. Quit Archicad. Copy the new `DialogSurfer.apx` over the one the Add-On Manager points to (or point it at the new file).
2. Start Archicad and open the test project. Select a few elements.
3. Note the port (19723 if only one Archicad runs).

## M2 · JSON commands
| # | Do | Pass when |
|---|---|---|
| 2.1 | `Surfer(port).version()` | `version` = `0.3.0`, `observerAttached` = true |
| 2.2 | `Surfer(port).new_3d_document("DS-T1", "Dialog Surfer test 1")` | New 3D Document opens and closes by itself; `state` = `applied`; read-back = `DS-T1` / `Dialog Surfer test 1`; `GetDatabases` lists it |
| 2.3 | `arm("No such dialog", timeout_ms=2000)`, wait 3 s, `call("GetLastResult")` | `state` = `expired` |

## M3 · Deeper reading
| # | Do | Pass when |
|---|---|---|
| 3.1 | Open Wall Selection Settings by hand, look at the log, close it | Picker items show `picker=pen/fill/surface` with a value; section headers show `[open]` or `[folded]`; template fields show `[hidden]`; fields show `label="..."` |
| 3.2 | Same dialog: the Floor Plan and Section panel and the Classification list | Rows appear under their item (`  | ...`). If the panel is still empty, note its item classes |
| 3.3 | `read_open_windows("Info Box")` with the Info Box open | Items with labels and values |
| 3.4 | `%TEMP%\DialogSurfer.dialogs.jsonl` | One valid JSON line per dialog opened in 3.1 |

## M4 · Census
| # | Do | Pass when |
|---|---|---|
| 4.1 | `python census.py --port 19723` (dry run) | Lists the dialog commands to open and how many are skipped; nothing opens |
| 4.2 | `python census.py --port 19723 --limit 10 --run` | 10 dialogs open and cancel by themselves; element count unchanged; catalogue file written |
| 4.3 | Full run: `python census.py --port 19723 --run` | Runs to the end or stops with a reason; element count unchanged; no dialog left open |

## M6 · Prompts and Windows file dialogs
| # | Do | Pass when |
|---|---|---|
| 6.1 | `arm("*", press="cancel")`, then File › Open... by hand (Archicad's own Open dialog) | The log shows `windows dialog` with its controls, and the dialog closes by itself |
| 6.2 | Change something, `answer_prompt("<exact prompt title from the log>", "Cancel")`, then File › Close | The prompt closes with Cancel; the project stays open |

## M7 · By label
| # | Do | Pass when |
|---|---|---|
| 7.1 | `Surfer.find_field(catalogue, "New 3D Document", "Name")` | Returns item 6 |
| 7.2 | Select one wall. `run_by_label(catalogue, <Selection Settings command id>, "Wall Selection Settings", {"Junction Order": 9})` | `GetDetailsOfElements` shows the wall's junction order changed (the first test of a value write: if it did not change, M5's "needs a real click" risk is real) |

## After
- Delete the test 3D Documents by hand (no API deletes 3D Documents).
- Undo the junction order change.
- Record results in ROADMAP.md (status per milestone) and attach the catalogue.
