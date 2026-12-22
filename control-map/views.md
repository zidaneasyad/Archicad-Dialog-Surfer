# Views and display

226 commands: 74 api, 120 menu, 13 dialog, 19 hand. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| 3D Styles... | 04 View | 1797 | Tapir Create3DStyles, Tapir Change3DStyles, Tapir Get3DStyleDetails (partly: SetCurrent3DStyle always refuses) |
| Open Project Index... | 04 View | 11777 |  |
| Open Schedule... | 04 View | 11521 | Tapir GetSchedules (partly: read only) |
| Redefine 3D Document based on current Floor Plan Window... | 04 View | 19470 |  |
| Redefine 3D Document... | 04 View | 19471 |  |
| Redefine 3D Document... | 04 View | 19467 |  |
| Redefine based on current 3D Window... | 04 View | 19466 |  |
| Set Snap Point Values... | 04 View | 16943 |  |
| Snap to Story... | 04 View | 1822 |  |
| Model View Options... | 06 Document | 1550 | Tapir GetModelViewOptionDetails, Tapir SetViewOptions (partly: no function creates, renames or changes a stored combination) |
| Renovation Filter Options... | 06 Document | 22529 | Tapir GetRenovationFilters, Tapir SetActiveRenovationFilter (partly: no function creates or changes a filter) |
| Select and Manage Scenes... | 06 Document | 1826 | Tapir GetRenderingScenes, Tapir SetCurrentRenderingScene, Tapir PhotoRender (partly: scene settings not writable) |
| Browse for Trace Reference... | 15 Trace & Reference | 21780 |  |

## hand: needs clicks in the drawing, no function known

| Command | Menu | Id | Functions |
|---|---|---|---|
| Create Guide Line Segment | 04 View | 7942 |  |
| Lock to Guide Line / Snap Guide | 04 View | 7947 |  |
| Look to Perpendicular | 04 View | 1808 |  |
| Offset | 04 View | 1812 |  |
| Pan | 04 View | 2566 |  |
| Pick Plane | 04 View | 1811 |  |
| Place Snap Guide Circle | 04 View | 7946 |  |
| Place Snap Guide Line | 04 View | 7945 |  |
| 3D Edit | 14 3D Navigation | 18689 |  |
| Explore Model | 14 3D Navigation | 18690 |  |
| Horizontal View | 14 3D Navigation | 18700 |  |
| Lateral Move | 14 3D Navigation | 18692 |  |
| Look To | 14 3D Navigation | 18695 |  |
| Look to Perpendicular of Clicked Surface | 14 3D Navigation | 18696 |  |
| Orbit | 14 3D Navigation | 18694 |  |
| Turn | 14 3D Navigation | 18693 |  |
| Walk | 14 3D Navigation | 18691 |  |
| Drag Reference | 15 Trace & Reference | 21762 |  |
| Rotate Reference | 15 Trace & Reference | 21763 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| 2D Script | 04 View | 20228 |  |
| 2D Symbol | 04 View | 20227 |  |
| 2D View | 04 View | 20229 |  |
| 3D Script | 04 View | 20230 |  |
| Apply Render Safe Frame | 04 View | 15111 |  |
| Backward Migration Script | 04 View | 20237 |  |
| Between Intersection Points | 04 View | 16945 |  |
| Between Nodes | 04 View | 16944 |  |
| Block | 04 View | 15106 |  |
| Bold Cut Lines | 04 View | 10256 |  |
| Construction Grid Display | 04 View | 1540 |  |
| Dimension Reference Lines | 04 View | 10260 |  |
| Drawing Frames | 04 View | 10254 |  |
| Editing Plane Display | 04 View | 1818 |  |
| Erase Guide Lines | 04 View | 7948 |  |
| Figure Handles | 04 View | 10247 |  |
| Fill Handles | 04 View | 10245 |  |
| Fit to Width | 04 View | 2569 |  |
| Forward Migration Script | 04 View | 20236 |  |
| Go to First Layout | 04 View | 20740 |  |
| Go to First Page in Layout | 04 View | 20747 |  |
| Go to Last Layout | 04 View | 20744 |  |
| Go to Last Page in Layout | 04 View | 20750 |  |
| Go to Next Layout | 04 View | 20743 |  |
| Go to Next Page in Layout | 04 View | 20749 |  |
| Go to Previous Layout | 04 View | 20741 |  |
| Go to Previous Page in Layout | 04 View | 20748 |  |
| Grid Snap | 04 View | 1539 |  |
| Guide Lines | 04 View | 7937 |  |
| Hardware accelerated 3D Engine | 04 View | 15110 |  |
| Hidden Line | 04 View | 15108 |  |
| Hidden Morph Geometry | 04 View | 10259 |  |
| Highlight Source Markers | 04 View | 10257 |  |
| Home Zoom | 04 View | 2573 |  |
| Horizontal | 04 View | 1809 |  |
| Horizontal | 04 View | 1814 |  |
| Interface Script | 04 View | 20233 |  |
| Library Part | 04 View | 20225 |  |
| Marker Range | 04 View | 10252 |  |
| Master Items on Layout | 04 View | 10255 |  |
| Master Script | 04 View | 20226 |  |
| Next Plane | 04 View | 1821 |  |
| Next Zoom | 04 View | 2576 |  |
| No Grid Snap | 04 View | 18964 |  |
| Open 3D Source | 04 View | 19465 |  |
| Open Source Story | 04 View | 19469 |  |
| Open Source View | 04 View | 19472 |  |
| Opening Cutting Bodies | 04 View | 10264 |  |
| Opening Reference Planes | 04 View | 10265 |  |
| Origin Display | 04 View | 1830 |  |
| Orthogonal Grid | 04 View | 18963 |  |
| Parameter Script | 04 View | 20234 |  |
| Perpendicular to Editing Plane | 04 View | 1816 |  |
| Perpendicular to Result Plane | 04 View | 1817 |  |
| Pin Snap Guide | 04 View | 7949 |  |
| Preview Picture | 04 View | 20238 |  |
| Previous Zoom | 04 View | 2575 |  |
| Properties Script | 04 View | 20232 |  |
| Railing Reference Lines | 04 View | 10263 |  |
| Remove All Guide Lines | 04 View | 7938 |  |
| Remove Guide Line | 04 View | 7943 |  |
| Return to Last Editing Plane | 04 View | 1813 |  |
| Roof Pivot Lines | 04 View | 10243 |  |
| Rotated Grid | 04 View | 18962 |  |
| Ruler | 04 View | 1557 |  |
| Set Home Zoom | 04 View | 2574 |  |
| Shading | 04 View | 15109 |  |
| Show Drafting & Editing Aids | 04 View | 10244 |  |
| Show Source Marquee and Selection | 04 View | 19463 |  |
| Snap Guides | 04 View | 16972 |  |
| Snap Guides and Points | 04 View | 16971 |  |
| Snap Point Methods | 04 View | 16922 |  |
| Snap Point Variants | 04 View | 16946 |  |
| Snap Points | 04 View | 16941 |  |
| Snap Points From Middle | 04 View | 16969 |  |
| Snap Points Menu | 04 View | 16923 |  |
| Snap Points Off | 04 View | 16942 |  |
| Snap to Construction Grid | 04 View | 18966 |  |
| Snap to Snap Grid | 04 View | 18965 |  |
| Spline Handles | 04 View | 10248 |  |
| Stair Baselines | 04 View | 10261 |  |
| Stair Calculated Walking Lines | 04 View | 10262 |  |
| Stair Landing Calculation Guidelines | 04 View | 10266 |  |
| Textbox Handles | 04 View | 10246 |  |
| Trimming Bodies | 04 View | 10258 |  |
| True Fill Appearance | 04 View | 10250 |  |
| True Line Weight | 04 View | 10249 |  |
| Vectorial 3D Engine | 04 View | 15204 |  |
| Vertical | 04 View | 1810 |  |
| Vertical | 04 View | 1815 |  |
| Wall & Beam Reference Lines | 04 View | 10242 |  |
| Wireframe | 04 View | 15107 |  |
| PhotoRender Projection | 06 Document | 1799 | Tapir GetRenderingScenes, Tapir SetCurrentRenderingScene, Tapir PhotoRender (partly: scene settings not writable) |
| PhotoRendering Settings | 06 Document | 1798 | Tapir GetRenderingScenes, Tapir SetCurrentRenderingScene, Tapir PhotoRender (partly: scene settings not writable) |
| 3D Sensitive Cursor | 14 3D Navigation | 18702 |  |
| Animation Controls | 14 3D Navigation | 18704 |  |
| Axonometry | 14 3D Navigation | 18698 |  |
| Cursor Projection | 14 3D Navigation | 18703 |  |
| Lock Target Point | 14 3D Navigation | 18705 |  |
| Perspective | 14 3D Navigation | 18697 |  |
| Reset Roll Angle | 14 3D Navigation | 18699 |  |
| Two-point Perspective | 14 3D Navigation | 18706 |  |
| Activate Reference | 15 Trace & Reference | 21766 |  |
| Entire Model Display | 15 Trace & Reference | 21779 |  |
| Reference - As last shown in Active Content | 15 Trace & Reference | 21773 |  |
| Reference - IE Siblings | 15 Trace & Reference | 21775 |  |
| Reference - Own Model | 15 Trace & Reference | 21774 |  |
| Reference - Source View | 15 Trace & Reference | 21777 |  |
| Reference - Story Related | 15 Trace & Reference | 21776 |  |
| Reference on Top | 15 Trace & Reference | 21772 |  |
| Reset to Default Position | 15 Trace & Reference | 21764 |  |
| Show/Hide Splitter | 15 Trace & Reference | 21770 |  |
| Switch Reference with Active | 15 Trace & Reference | 21769 |  |
| Temporarily displace Reference | 15 Trace & Reference | 21767 |  |
| Transparent Fills and Zones | 15 Trace & Reference | 21771 |  |
| Turn off Trace everywhere | 15 Trace & Reference | 21781 |  |
| Lock Survey Point | 26 Survey Point | 23301 | Tapir GetSurveyPointTransformation (partly: read only) |
| Show Survey Point | 26 Survey Point | 23297 | Tapir GetSurveyPointTransformation (partly: read only) |
| Show Survey Point Coordinates | 26 Survey Point | 23299 | Tapir GetSurveyPointTransformation (partly: read only) |
| Zoom to Survey Point | 26 Survey Point | 23300 | Tapir GetSurveyPointTransformation (partly: read only) |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| 3D Cutaway | 04 View | 1796 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| 3D Projection Settings... | 04 View | 1793 | Tapir Get3DProjectionSettings, Tapir Set3DProjectionSettings |
| 3D View | 04 View | 20231 | Tapir ChangeWindow |
| 3D Window | 04 View | 2819 | Tapir ChangeWindow |
| Actual Size | 04 View | 2570 | Tapir SetZoom |
| Along Entire Element | 04 View | 16970 | Tapir AlignElements, Tapir DistributeElements |
| Clean Wall & Beam Intersections | 04 View | 10241 | Tapir SetAutoIntersect |
| Create Custom Cutting Plane | 04 View | 19714 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Create Cutting Plane Here | 04 View | 19718 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Delete All Cutting Planes | 04 View | 19716 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Delete Cutting Plane | 04 View | 19715 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Filter and Cut Elements in 3D... | 04 View | 1794 | Tapir Get3DFilterAndCutSettings, Tapir Set3DFilterAndCutSettings |
| Fit in Window | 04 View | 2568 | Tapir FitInWindow |
| Go Down a Story | 04 View | 6403 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Go Up a Story | 04 View | 6402 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Go to Layout... | 04 View | 20742 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Go to Story... | 04 View | 6404 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Grids & Background... | 04 View | 1538 | Tapir GetGridSettings, Tapir SetGridSettings |
| Hide Selection in 3D | 04 View | 1829 | Tapir ShowElementsIn3D |
| Open 3D Documents... | 04 View | 22017 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Detail Drawing... | 04 View | 12033 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Elevation... | 04 View | 20993 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Interior Elevation... | 04 View | 21249 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Layout... | 04 View | 11009 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Master Layout... | 04 View | 11265 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Section... | 04 View | 10753 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Worksheets... | 04 View | 21505 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Rebuild | 04 View | 2562 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate | 04 View | 2563 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All 3D Documents from Model | 04 View | 19460 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Drawing Elevations from Model | 04 View | 2634 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Drawing Interior Elevations from Model | 04 View | 2602 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Drawing Sections from Model | 04 View | 15626 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Elevations from Model | 04 View | 2630 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Interior Elevations from Model | 04 View | 2598 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Model Elevations from Model | 04 View | 2632 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Model Interior Elevations from Model | 04 View | 2600 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Model Sections from Model | 04 View | 15624 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate All Sections from Model | 04 View | 15622 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild & Regenerate from Model | 04 View | 15618 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All 3D Documents from Model | 04 View | 19459 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Detail from Source View | 04 View | 15875 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Drawing Elevations from Model | 04 View | 2633 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Drawing Interior Elevations from Model | 04 View | 2601 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Drawing Sections from Model | 04 View | 15625 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Elevations from Model | 04 View | 2629 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Interior Elevations from Model | 04 View | 2597 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Model Elevations from Model | 04 View | 2631 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Model Interior Elevations from Model | 04 View | 2599 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Model Sections from Model | 04 View | 15623 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Sections from Model | 04 View | 15621 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild All Worksheet from Source View | 04 View | 18435 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild from Model | 04 View | 15617 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild from Source View | 04 View | 15873 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Redraw | 04 View | 2561 | Tapir RedrawCurrentDatabase |
| Reset Orientation | 04 View | 2581 | Tapir SetViewRotation |
| Reverse Cutting Plane Direction | 04 View | 19717 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Rotate Cutting Plane | 04 View | 19719 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Rotate Orientation | 04 View | 2580 | Tapir SetViewRotation |
| Set Rotated Grid | 04 View | 18961 | Tapir SetViewRotation |
| Set Window Size... | 04 View | 1828 | Tapir Get3DWindowSettings, Tapir Set3DWindowSettings |
| Show All in 3D | 04 View | 1805 | Tapir ShowElementsIn3D |
| Show Cutting Planes | 04 View | 19713 | Tapir Get3DCutPlanes, Tapir Set3DCutPlanes, Tapir Set3DCutawayStatus |
| Show Selection in 3D | 04 View | 1807 | Tapir ShowElementsIn3D |
| Special Zoom | 04 View | 2577 | Tapir SetZoom |
| Zoom In | 04 View | 2564 | Tapir SetZoom |
| Zoom Out | 04 View | 2565 | Tapir SetZoom |
| Zoom to Selection | 04 View | 2567 | Tapir ZoomToElements |
| Floor Plan Cut Plane... | 06 Document | 6407 | MCP get_floor_plan_cut_plane, MCP set_floor_plan_cut_plane |
| Floor Plan Scale... | 06 Document | 1537 | Tapir SetCurrentWindowDrawingScale |
| Partial Structure Display... | 06 Document | 1555 | Tapir GetStructureDisplay, Tapir SetStructureDisplay |
| Rebuild Reference | 15 Trace & Reference | 21765 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Trace | 15 Trace & Reference | 21761 | Tapir GetGhostStorySettings, Tapir SetGhostStorySettings |
| Trace & Reference | 15 Trace & Reference | 5907 | Tapir GetGhostStorySettings, Tapir SetGhostStorySettings |
