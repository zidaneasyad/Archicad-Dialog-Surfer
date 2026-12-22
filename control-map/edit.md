# Editing and design

223 commands: 80 api, 99 menu, 17 dialog, 27 hand. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Fillet/Chamfer... | 02 Edit | 7169 |  |
| Modify Segmentation... | 02 Edit | 1309 |  |
| Multiply... | 02 Edit | 786 |  |
| Smooth & Merge Faces... | 02 Edit | 848 |  |
| Subtract... | 02 Edit | 846 |  |
| Find... | 03 Edit Text | 1047 |  |
| Go to Line... | 03 Edit Text | 1038 |  |
| Open Debugger... | 03 Edit Text | 1044 |  |
| Replace... | 03 Edit Text | 1048 |  |
| Adjust Elements to Slabs... | 05 Design | 853 |  |
| Create Roof Level Lines... | 05 Design | 7173 |  |
| Crop Zone... | 05 Design | 793 |  |
| Edit Elements by Stories... | 05 Design | 6412 |  |
| Set Direction... | 05 Design | 9730 |  |
| Set Origin... | 05 Design | 9729 |  |
| Check Spelling... | RichText Context Menus | 14090 |  |
| Indents and Tabs... | RichText Context Menus | 14081 |  |

## hand: needs clicks in the drawing, no function known

| Command | Menu | Id | Functions |
|---|---|---|---|
| Adjust | 02 Edit | 791 |  |
| Create Hole in Shell | 02 Edit | 840 |  |
| Curve & Merge Edges | 02 Edit | 843 |  |
| Cut Additional Element with Opening | 02 Edit | 866 |  |
| Define Shell Contour | 02 Edit | 839 |  |
| Intersect | 02 Edit | 7171 |  |
| Intersect | 02 Edit | 847 |  |
| Intersect Morph Faces | 02 Edit | 844 |  |
| Offset | 02 Edit | 818 |  |
| Stretch | 02 Edit | 788 |  |
| Unify | 02 Edit | 7172 |  |
| Union | 02 Edit | 845 |  |
| Capture Profile of Selection | 05 Design | 804 |  |
| Outline Polygon with Magic Wand | 05 Design | 1302 |  |
| Split into Single-plane Roofs | 05 Design | 841 |  |
| Align to Surface Constraint | 11 Actions | 16950 |  |
| Angle Bisector Constraint | 11 Actions | 16918 |  |
| Multiple Offset Constraint | 11 Actions | 16961 |  |
| Offset Constraint | 11 Actions | 16960 |  |
| Offset/Multiple Offset | 11 Actions | 16919 |  |
| Parallel Constraint | 11 Actions | 16948 |  |
| Perpendicular Constraint | 11 Actions | 16949 |  |
| Scroll Down | 11 Actions | 16932 |  |
| Scroll Left | 11 Actions | 16933 |  |
| Scroll Right | 11 Actions | 16934 |  |
| Scroll Up | 11 Actions | 16931 |  |
| Snap Point Constraint | 11 Actions | 16920 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| Bring Forward | 02 Edit | 14850 | Tapir GetElementsInDrawOrder (partly: read only for existing elements) |
| Bring to Front | 02 Edit | 14849 | Tapir GetElementsInDrawOrder (partly: read only for existing elements) |
| Check Solidity | 02 Edit | 1307 |  |
| Check for inverted elements | 02 Edit | 855 |  |
| Clear All Connections | 02 Edit | 837 |  |
| Cover with Faces | 02 Edit | 1308 |  |
| Explode into Current View | 02 Edit | 1290 |  |
| Move Selected Point Clouds by Origin | 02 Edit | 860 |  |
| Repeat Last Command | 02 Edit | 771 |  |
| Reset Default Order | 02 Edit | 14853 | Tapir GetElementsInDrawOrder (partly: read only for existing elements) |
| Select & Activate Tool | 02 Edit | 861 |  |
| Send Backward | 02 Edit | 14851 | Tapir GetElementsInDrawOrder (partly: read only for existing elements) |
| Send to Back | 02 Edit | 14852 | Tapir GetElementsInDrawOrder (partly: read only for existing elements) |
| Sub-Element Selection | 02 Edit | 842 |  |
| Undo SetElementFields / Ground Floor | 02 Edit | 769 |  |
| Check Script | 03 Edit Text | 1043 |  |
| Comment | 03 Edit Text | 1039 |  |
| Find Again | 03 Edit Text | 1036 |  |
| Find Selection | 03 Edit Text | 1035 |  |
| Insert Own GUID | 03 Edit Text | 14346 |  |
| Repeat Last Command | 03 Edit Text | 1027 |  |
| Replace Again | 03 Edit Text | 1037 |  |
| Uncomment | 03 Edit Text | 1040 |  |
| Convert Selection to Morph(s) | 05 Design | 1305 | Tapir GetElementFields, Tapir CreateMorphs (partly) |
| Convert to Independent Label | 05 Design | 1310 |  |
| Hide Story Levels in this Section/Elevation | 05 Design | 6410 |  |
| Open Story | 05 Design | 6411 |  |
| Reset All | 05 Design | 9731 |  |
| Section/Elevation Range | 05 Design | 13988 |  |
| Undo All Crops | 05 Design | 862 |  |
| Arrow Tool/Last Tool Toggle | 11 Actions | 16929 |  |
| Bottom Elevation | 11 Actions | 16900 |  |
| Cancel | 11 Actions | 16925 |  |
| Change Flip Status | 11 Actions | 16967 |  |
| Change Grid Snap States | 11 Actions | 16930 |  |
| Cursor Snap Variant Horizontal | 11 Actions | 16964 |  |
| Cursor Snap Variant Perpendicular | 11 Actions | 16962 |  |
| Cursor Snap Variant Vertical | 11 Actions | 16963 |  |
| Cursor Snap Variants | 11 Actions | 16916 |  |
| Force Snap Reference | 11 Actions | 16938 |  |
| ID | 11 Actions | 16901 |  |
| Next Tool in Toolbox | 11 Actions | 16927 |  |
| OK | 11 Actions | 16924 |  |
| Open Favorite Popup for Tool in Toolbox | 11 Actions | 16973 |  |
| Parallel/Perpendicular | 11 Actions | 16917 |  |
| Previous Tool in Toolbox | 11 Actions | 16926 |  |
| Set Reference Level | 11 Actions | 16915 |  |
| Sub-Element Selection Modifier | 11 Actions | 16965 |  |
| Switch Construction Methods | 11 Actions | 16898 |  |
| Switch Geometry Methods | 11 Actions | 16897 |  |
| Switch Geometry Methods Backward | 11 Actions | 16968 |  |
| Switch Orthogonal/Rotated Grid | 11 Actions | 16913 |  |
| Switch to the Next Detected Element | 11 Actions | 16947 |  |
| Switch to the Next Pet Palette Item | 11 Actions | 16939 |  |
| Switch to the Previous Pet Palette Item | 11 Actions | 16940 |  |
| Top Elevation | 11 Actions | 16899 |  |
| 1st Reference Level | 13 Numeric Input | 18953 |  |
| 2nd Reference Level | 13 Numeric Input | 18954 |  |
| Activate Next Tracker Value | 13 Numeric Input | 18970 |  |
| Activate Previous Tracker Value | 13 Numeric Input | 18971 |  |
| Angle | 13 Numeric Input | 16906 |  |
| Current Story | 13 Numeric Input | 18952 |  |
| Distance Guides | 13 Numeric Input | 18976 |  |
| Edit value in Tracker | 13 Numeric Input | 18945 |  |
| Expand Tracker Automatically | 13 Numeric Input | 18949 |  |
| Gravitate to Mesh | 13 Numeric Input | 18958 |  |
| Gravitate to Roof | 13 Numeric Input | 18959 |  |
| Gravitate to Shell | 13 Numeric Input | 18974 |  |
| Gravitate to Slab | 13 Numeric Input | 18956 |  |
| Gravity | 13 Numeric Input | 18955 |  |
| Gravity | 13 Numeric Input | 16914 |  |
| Hide Parameter Tags | 13 Numeric Input | 18950 |  |
| Home Story | 13 Numeric Input | 16959 |  |
| Lock Angle | 13 Numeric Input | 16911 |  |
| Lock Radius/Distance | 13 Numeric Input | 16910 |  |
| Lock X Coordinate | 13 Numeric Input | 16907 |  |
| Lock Y Coordinate | 13 Numeric Input | 16908 |  |
| Lock Z Coordinate | 13 Numeric Input | 16909 |  |
| Lock to Plane | 13 Numeric Input | 16966 |  |
| Measure | 13 Numeric Input | 18968 |  |
| Prefer X - Y coordinates in Tracker | 13 Numeric Input | 18947 |  |
| Project Zero | 13 Numeric Input | 18951 |  |
| Radius/Distance | 13 Numeric Input | 16905 |  |
| Relative Coordinates in Tracker | 13 Numeric Input | 18969 |  |
| Sea Level | 13 Numeric Input | 18975 |  |
| Set User Origin | 13 Numeric Input | 18960 |  |
| Show Z in Tracker | 13 Numeric Input | 18948 |  |
| Show/Hide Tracker | 13 Numeric Input | 18946 |  |
| To door/window center | 13 Numeric Input | 18980 |  |
| To door/window nominal size endpoints | 13 Numeric Input | 18979 |  |
| To edges | 13 Numeric Input | 18977 |  |
| To reference lines | 13 Numeric Input | 18978 |  |
| Tracker Always On | 13 Numeric Input | 18967 |  |
| X Coordinate | 13 Numeric Input | 16902 |  |
| Y Coordinate | 13 Numeric Input | 16903 |  |
| Z Coordinate | 13 Numeric Input | 16904 |  |
| Check Spelling as You Type | RichText Context Menus | 14091 |  |
| Insert Autotext | RichText Context Menus | 14083 |  |
| Insert Symbol | RichText Context Menus | 14082 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| Along X | 02 Edit | 5377 | Tapir AlignElements, Tapir DistributeElements |
| Along XY | 02 Edit | 5379 | Tapir AlignElements, Tapir DistributeElements |
| Along Y | 02 Edit | 5378 | Tapir AlignElements, Tapir DistributeElements |
| Autogroup | 02 Edit | 1284 | Tapir CreateGroups, Tapir UngroupElements, Tapir SetSuspendGroupsMode |
| Copy | 02 Edit | 773 | Tapir ExecuteAppCommand |
| Cut | 02 Edit | 772 | Tapir ExecuteAppCommand |
| Delete | 02 Edit | 775 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Drag | 02 Edit | 779 | Tapir MoveElements |
| Drag Multiple Copies | 02 Edit | 801 | Tapir CopyElements |
| Drag a Copy | 02 Edit | 782 | Tapir CopyElements |
| Edit Selection Set... | 02 Edit | 796 | Tapir CreateElementSets |
| Element Transfer Settings... | 02 Edit | 863 | Tapir CreateFavoritesFromElements, Tapir ApplyFavoritesToElements |
| Elevate... | 02 Edit | 785 | Tapir ElevateElements |
| Fill Consolidation... | 02 Edit | 806 | Tapir CreateFills, Tapir GetFills, Tapir ConsolidateFills |
| Find & Select... | 02 Edit | 777 | Tapir GetElementsByCriteria, Tapir FilterElements, Tapir ChangeSelectionOfElements, MCP criteria_evaluator |
| Group | 02 Edit | 1281 | Tapir CreateGroups, Tapir UngroupElements, Tapir SetSuspendGroupsMode |
| Horizontal Center | 02 Edit | 5125 | Tapir AlignElements, Tapir DistributeElements |
| Horizontal Left | 02 Edit | 5121 | Tapir AlignElements, Tapir DistributeElements |
| Horizontal Right | 02 Edit | 5123 | Tapir AlignElements, Tapir DistributeElements |
| Inject Parameters | 02 Edit | 800 | Tapir CreateFavoritesFromElements, Tapir ApplyFavoritesToElements |
| Invert Wall Direction | 02 Edit | 850 | Tapir ModifyWalls |
| Linework Consolidation... | 02 Edit | 805 | Tapir CreateLines, Tapir GetLines, Tapir ConsolidateLines |
| Lock | 02 Edit | 1285 | Tapir LockElements, Tapir UnlockElements |
| Merge Elements | 02 Edit | 856 | Tapir MergeElements |
| Mirror | 02 Edit | 781 | Tapir MirrorElements |
| Mirror a Copy | 02 Edit | 784 | Tapir MirrorElements |
| Modify Slab Reference Plane... | 02 Edit | 851 | Tapir ModifyWalls, Tapir ModifySlabs |
| Modify Wall Reference Line... | 02 Edit | 849 | Tapir ModifyWalls, Tapir ModifySlabs |
| Paste | 02 Edit | 774 | Tapir ExecuteAppCommand |
| Pick Up Parameters | 02 Edit | 799 | Tapir CreateFavoritesFromElements, Tapir ApplyFavoritesToElements |
| Redo | 02 Edit | 770 | Tapir ExecuteAppCommand |
| Relink Home Story... | 02 Edit | 852 | Tapir SetElementFields |
| Resize... | 02 Edit | 789 | Tapir ScaleElements |
| Rotate | 02 Edit | 780 | Tapir RotateElements, Tapir RotateCopyElements |
| Rotate Multiple Copies | 02 Edit | 802 | Tapir RotateElements, Tapir RotateCopyElements |
| Rotate a Copy | 02 Edit | 783 | Tapir RotateElements, Tapir RotateCopyElements |
| Select All Walls | 02 Edit | 776 | Tapir GetElementsByType, Tapir ChangeSelectionOfElements |
| Special Align | 02 Edit | 5127 | Tapir AlignElements, Tapir DistributeElements |
| Special Distribute | 02 Edit | 5380 | Tapir AlignElements, Tapir DistributeElements |
| Split | 02 Edit | 790 | Tapir SplitElements |
| Suspend Groups | 02 Edit | 1283 | Tapir CreateGroups, Tapir UngroupElements, Tapir SetSuspendGroupsMode |
| Trim | 02 Edit | 798 | Tapir TrimElements |
| Trim Elements to Roof/Shell | 02 Edit | 836 | Tapir TrimElements |
| Ungroup | 02 Edit | 1282 | Tapir CreateGroups, Tapir UngroupElements, Tapir SetSuspendGroupsMode |
| Unlock | 02 Edit | 1286 | Tapir LockElements, Tapir UnlockElements |
| Unlock All | 02 Edit | 1287 | Tapir LockElements, Tapir UnlockElements |
| Vertical Bottom | 02 Edit | 5126 | Tapir AlignElements, Tapir DistributeElements |
| Vertical Center | 02 Edit | 5122 | Tapir AlignElements, Tapir DistributeElements |
| Vertical Top | 02 Edit | 5124 | Tapir AlignElements, Tapir DistributeElements |
| Wall Default Settings | 02 Edit | 797 | Tapir GetFieldsOfElementDefaults, Tapir SetFieldsOfElementDefaults |
| Copy | 03 Edit Text | 1029 | Tapir ExecuteAppCommand |
| Cut | 03 Edit Text | 1028 | Tapir ExecuteAppCommand |
| Delete | 03 Edit Text | 1031 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Paste | 03 Edit Text | 1030 | Tapir ExecuteAppCommand |
| Redo | 03 Edit Text | 1026 | Tapir ExecuteAppCommand |
| Select All | 03 Edit Text | 1032 | Tapir GetElementsByType, Tapir ChangeSelectionOfElements |
| Text Style... | 03 Edit Text | 1033 | Tapir ModifyTexts |
| Undo | 03 Edit Text | 1025 | Tapir ExecuteAppCommand |
| Crop to Single-plane Roof... | 05 Design | 792 | Tapir TrimElements |
| Edit Selected Composite/Profile... | 05 Design | 807 | Tapir CreateProfiles, Tapir GetProfiles |
| Edit Story Levels | 05 Design | 6408 | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Merge Beams | 05 Design | 1298 | Tapir MergeElements |
| Merge Columns | 05 Design | 1297 | Tapir MergeElements |
| Merge Walls | 05 Design | 1296 | Tapir MergeElements |
| Solid Element Operations... | 05 Design | 795 | Tapir CreateSolidElementLinks, Tapir CreateSolidOperations |
| Story Settings... | 05 Design | 6401 | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Update Zones... | 05 Design | 1292 | Tapir UpdateZones, Tapir GetZoneLabelingSettings, Tapir SetZoneLabelingSettings |
| Enable/Suspend Groups | 11 Actions | 16921 | Tapir CreateGroups, Tapir UngroupElements, Tapir SetSuspendGroupsMode |
| Nudge Down | 11 Actions | 16956 | Tapir MoveElements |
| Nudge Down (Larger) | 11 Actions | 16952 | Tapir MoveElements |
| Nudge Left | 11 Actions | 16957 | Tapir MoveElements |
| Nudge Left (Larger) | 11 Actions | 16953 | Tapir MoveElements |
| Nudge Right | 11 Actions | 16958 | Tapir MoveElements |
| Nudge Right (Larger) | 11 Actions | 16954 | Tapir MoveElements |
| Nudge Up | 11 Actions | 16955 | Tapir MoveElements |
| Nudge Up (Larger) | 11 Actions | 16951 | Tapir MoveElements |
| Set Rotated Grid | 11 Actions | 16912 | Tapir SetViewRotation |
| Tool Settings | 11 Actions | 16928 | Tapir GetFieldsOfElementDefaults, Tapir SetFieldsOfElementDefaults |
| Zoom In | 11 Actions | 16935 | Tapir SetZoom |
| Zoom Out | 11 Actions | 16936 | Tapir SetZoom |
