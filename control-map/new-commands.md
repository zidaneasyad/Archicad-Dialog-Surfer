# What Dialog Surfer adds

Archicad 30, checked 2026-12-22 against Tapir 3.1.0 (848 commands) and the official Archicad MCP server.

## Proven: changed in a project and read back
No Tapir command or official MCP tool does these. "Recipe" is the Python function in `dialog_surfer.py`.

| Feature | What Tapir does today | Recipe | `archicad-architect` MCP tool |
|---|---|---|---|
| Create a Model View Options combination | reads them only | `new_model_view_options` | `create_model_view_options` |
| Change a stored Model View Options combination | reads them only | `edit_model_view_options` | `edit_model_view_options` |
| Create a renovation filter, with Show / Hide / Override per group | lists and activates them only | `new_renovation_filter` | `create_renovation_filter` |
| Make a 3D style the current one | `SetCurrent3DStyle` refuses: Archicad's API function crashes. Workaround: a saved view with that style | `set_current_3d_style` | `set_current_3d_style` |
| Take the texture off a surface | `CreateSurfaces` with overwrite keeps the old picture (tried 3 ways) | `remove_surface_texture` | `remove_surface_texture` |

The changed check boxes of a Model View Options combination are read back in the dialog, the rest in the project through Tapir.

## Opened, read and cancelled, but no change tried yet
72 dialogs that, as far as the command lists show, no function fully covers. Dialog Surfer can fill them, but each needs its own test first.

- **Add-ons:** 3ds to GDL Conversion Options, Align View, Attach Xref, Building Systems, CALHYDRA System Translator, Climate Data, Create Animation, Create Truss, Create a hip or valley rafter, DXF-DWG Translation Setup, Detect IFC Model Changes, Edit Truss, Energy Costs, Energy Simulation Options, Energy Source Factors, Environment Settings, IFC Local Preferences, IFC Translators, Index Settings, Manage Script Shortcuts, PARAM-O Manager, Place Mesh from Surveyors Data, Polyline Accessories, Roof Accessories, Roof Wizard, SAF Translators, Scheme Settings, Select, Slab Accessories, Thermal Bridge Simulation, Wall Accessories, Xref Manager
- **Work environment and preferences:** Advanced Redraw Options, Appearance, Data Safety and Integrity, Dialog Boxes and Palettes, Info Box, Input Constraints and Guides, Keyboard Shortcuts, Magic Wand Settings, Menus, More Options, On-Screen Options, Selection and Element Information, Special Folders, Stair Rules and Standards, Tool Settings Dialog Boxes, Toolbars, Toolbox, Tracker and Coordinate Input, Work Environment
- **Documentation, layouts, navigator:** Book Settings, Create Fly-Through, Create Sun Study, Index Settings, Scheme Settings, Thermal Bridge Simulation, Transmittal History
- **Library developer:** Create Library Package, Library Localization Preferences, Subtype - Classification Mapping
- **Editing and design:** Edit Elements by Stories
- **Properties, schedules, model checks:** Edit Property Objects, Element Check, Set Up List Schemes
- **MEP and structural analysis:** Load Mapping, Structural Analytical Model Representation, Structural Analytical Model Units, Structural Load Units
- **Attributes and graphic overrides:** Operation Profiles
- **Project, files, libraries, teamwork:** Place External Drawing, Plot, Plot Setup
- **Views and display:** Select and Manage Scenes, Set Snap Point Values

## Use Tapir for these
New 3D Document (`Create3DDocuments`), calculation units and rules (`SetProjectPreferences`), Junction Order (`SetElementFields`, `sequence` = 4200 + 100 × the number), and most element settings
(`SetElementFields`, `Modify...`). See [overlap.md](overlap.md).
