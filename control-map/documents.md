# Documentation, layouts, navigator

311 commands: 115 api, 138 menu, 38 dialog, 1 hand, 19 avoid. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Book Settings... | 06 Document | 20737 |  |
| Create Fly-Through... | 06 Document | 1800 |  |
| Create New Transmittal Set... | 06 Document | 20751 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Create Patch... | 06 Document | 1289 |  |
| Create Sun Study... | 06 Document | 1801 |  |
| Layout Revision History... | 06 Document | 20755 |  |
| Master Layout Settings... | 06 Document | 20739 | Tapir GetLayoutSettings, Tapir SetLayoutSettings (partly: no function creates a master layout) |
| Modify source View Settings... | 06 Document | 10007 |  |
| Replace page... | 06 Document | 10089 |  |
| Transmittal History... | 06 Document | 20756 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Transmittal Set Details... | 06 Document | 20757 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Drawing Settings... | Drawing Manager Palette Context Menus | 19207 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Link to Archicad Drawing file... | Drawing Manager Palette Context Menus | 19215 |  |
| Read from... | Drawing Manager Palette Context Menus | 19213 |  |
| Replace page... | Drawing Manager Palette Context Menus | 19224 |  |
| Book Settings... | Navigator Context Menus | 13897 |  |
| Drawing Settings... | Navigator Context Menus | 13901 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Duplicate 3D Document... | Navigator Context Menus | 13943 |  |
| Duplicate Publisher Set... | Navigator Context Menus | 13963 |  |
| Find Linked Markers... | Navigator Context Menus | 13914 |  |
| Index Settings... | Navigator Context Menus | 13893 |  |
| Master Layout Settings... | Navigator Context Menus | 13900 | Tapir GetLayoutSettings, Tapir SetLayoutSettings (partly: no function creates a master layout) |
| New Item... | Navigator Context Menus | 13996 |  |
| New Project Index... | Navigator Context Menus | 13976 |  |
| New Publisher Set... | Navigator Context Menus | 13962 |  |
| New Schedule... | Navigator Context Menus | 13975 | Tapir GetSchedules (partly: read only) |
| Rename... | Navigator Context Menus | 13878 |  |
| Save All Current Views... | Navigator Context Menus | 13925 |  |
| Save Current View... | Navigator Context Menus | 13876 |  |
| Scheme Settings... | Navigator Context Menus | 13890 | Tapir GetSchedules (partly: read only) |
| Settings... | Navigator Context Menus | 13995 |  |
| Sunlight... | Navigator Context Menus | 13847 |  |
| Thermal Bridge Simulation... | Navigator Context Menus | 13979 |  |
| All Related Views... | Special Context Menus | 10067 |  |
| Edit Linked Change... | Special Context Menus | 10045 |  |
| Go to %T Editor... | Special Context Menus | 10049 |  |
| Open tabs... | Special Context Menus | 10068 |  |
| Place Drawing... | Special Context Menus | 10010 |  |

## hand: needs clicks in the drawing, no function known

| Command | Menu | Id | Functions |
|---|---|---|---|
| Drag Here | Special Context Menus | 9996 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| Add to Current Transmittal Set | 06 Document | 13983 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Close Current Transmittal Set | 06 Document | 20752 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Crop Drawing(s) to Frame | 06 Document | 10084 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Export to Cinema 4D | 06 Document | 1823 |  |
| New Master Layout | 06 Document | 530 | Tapir GetLayoutSettings, Tapir SetLayoutSettings (partly: no function creates a master layout) |
| Open assigned Master Layout | 06 Document | 20745 |  |
| Open source View | 06 Document | 10001 |  |
| Open source View in New Tab | 06 Document | 10077 |  |
| Open source View with Layout as Reference | 06 Document | 10023 |  |
| Remove from Current Transmittal Set | 06 Document | 13984 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Render Marquee Region | 06 Document | 1824 |  |
| Render Marquee Region and Crop | 06 Document | 1825 |  |
| Reopen Last Transmittal Set | 06 Document | 20754 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Revert All Custom Texts to Measured Value | 06 Document | 1304 |  |
| Revert All Dimension Texts to Automatic Position | 06 Document | 1303 |  |
| Set as Autotext Reference | 06 Document | 10002 |  |
| Uncrop Drawing(s) | 06 Document | 10085 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Break Link | Drawing Manager Palette Context Menus | 19203 |  |
| Crop Drawing(s) to Frame | Drawing Manager Palette Context Menus | 19222 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Go to Drawing | Drawing Manager Palette Context Menus | 19205 |  |
| Grant To | Drawing Manager Palette Context Menus | 19220 |  |
| Open external source View | Drawing Manager Palette Context Menus | 19211 |  |
| Open source View | Drawing Manager Palette Context Menus | 19201 |  |
| Open source View with Layout as Reference | Drawing Manager Palette Context Menus | 19217 |  |
| Request Selected Drawings | Drawing Manager Palette Context Menus | 19219 |  |
| Reset List Columns | Drawing Manager Palette Context Menus | 19216 |  |
| Set as Autotext Reference | Drawing Manager Palette Context Menus | 19206 |  |
| Uncrop Drawing(s) | Drawing Manager Palette Context Menus | 19223 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Visible Columns | Drawing Manager Palette Context Menus | 19209 |  |
| Add to Group | Navigator Context Menus | 13992 |  |
| Add to Transmittal Set | Navigator Context Menus | 13985 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Assign to | Navigator Context Menus | 13972 |  |
| Auto Update | Navigator Context Menus | 13871 |  |
| Auto-hide Navigator | Navigator Context Menus | 13912 |  |
| Auto-hide Organizer | Navigator Context Menus | 13913 |  |
| Crop Drawing(s) to Frame | Navigator Context Menus | 13999 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Duplicate | Navigator Context Menus | 13877 |  |
| Generate List | Navigator Context Menus | 13862 |  |
| Generate List | Navigator Context Menus | 13861 |  |
| Generate List | Navigator Context Menus | 13863 |  |
| Go to Drawing | Navigator Context Menus | 13906 |  |
| Go to Location | Navigator Context Menus | 13873 |  |
| List Floor Plan Selection only | Navigator Context Menus | 13941 |  |
| Live Update | Navigator Context Menus | 13870 |  |
| Manual Update | Navigator Context Menus | 13872 |  |
| Move to My Sets | Navigator Context Menus | 13968 |  |
| Move to Public Sets | Navigator Context Menus | 13967 |  |
| Open | Navigator Context Menus | 13881 |  |
| Open | Navigator Context Menus | 13848 |  |
| Open | Navigator Context Menus | 13849 |  |
| Open Archicad Help | Navigator Context Menus | 13868 |  |
| Open External Source View | Navigator Context Menus | 13904 |  |
| Open Home Story | Navigator Context Menus | 13837 |  |
| Open Home Story | Navigator Context Menus | 13924 |  |
| Open Project Notes | Navigator Context Menus | 13864 |  |
| Open Report | Navigator Context Menus | 13865 |  |
| Open Source View | Navigator Context Menus | 13846 |  |
| Open Source View | Navigator Context Menus | 13903 |  |
| Open Source View with Layout as Reference | Navigator Context Menus | 13917 |  |
| Open and Add to Group | Navigator Context Menus | 13993 |  |
| Open in New Tab | Navigator Context Menus | 13882 |  |
| Open/Bring to front in 3D Window | Navigator Context Menus | 13854 |  |
| Publishing Properties | Navigator Context Menus | 13966 | Tapir PublishPublisherSet, Tapir GetPublisherSets (partly: sets cannot be created or changed) |
| Redefine 3D Document based on Current 3D Window | Navigator Context Menus | 13945 |  |
| Redefine 3D Document based on Current Floor Plan Window | Navigator Context Menus | 13981 |  |
| Redefine with Current Window Settings | Navigator Context Menus | 13978 |  |
| Redraw Preview | Navigator Context Menus | 13874 |  |
| Remove from Group | Navigator Context Menus | 13994 |  |
| Remove from Transmittal Set | Navigator Context Menus | 13982 | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues (partly) |
| Request | Navigator Context Menus | 13953 |  |
| Request | Navigator Context Menus | 13970 |  |
| Request Publisher Set | Navigator Context Menus | 13958 |  |
| Save All Views and Place on Layout | Navigator Context Menus | 13926 |  |
| Save Current Projection | Navigator Context Menus | 13850 |  |
| Select Detail marker on the Source View and zoom to it | Navigator Context Menus | 13845 |  |
| Select Elevation marker on the Home Story and zoom to it | Navigator Context Menus | 13938 |  |
| Select Interior Elevation marker on the Home Story and zoom to it | Navigator Context Menus | 13923 |  |
| Select Section marker on the Home Story and zoom to it | Navigator Context Menus | 13836 |  |
| Select Worksheet marker on the Source View and zoom to it | Navigator Context Menus | 13932 |  |
| Set as Default | Navigator Context Menus | 13902 |  |
| Show as Trace Reference | Navigator Context Menus | 13828 |  |
| Uncrop Drawing(s) | Navigator Context Menus | 14000 | Tapir CreateDrawings, Tapir GetDrawingContentBoxes (partly) |
| Unlink from Model | Navigator Context Menus | 13834 |  |
| Unlink from Model | Navigator Context Menus | 13937 |  |
| Unlink from Model | Navigator Context Menus | 13922 |  |
| Update Linked Markers' Boundary | Navigator Context Menus | 13840 |  |
| Update Linked Markers' Boundary | Navigator Context Menus | 13929 |  |
| Update Master Layout | Navigator Context Menus | 13887 |  |
| Add to Linked Tabs | Special Context Menus | 10080 |  |
| All | Special Context Menus | 10082 |  |
| Associated Interior Elevations | Special Context Menus | 10052 |  |
| Check Markers List Header | Special Context Menus | 10035 |  |
| Close Tab | Special Context Menus | 10047 |  |
| Create Background Conversion Timer | Special Context Menus | 10061 |  |
| Deselect All | Special Context Menus | 9989 |  |
| Energy flow | Special Context Menus | 10042 |  |
| Energy flow | Special Context Menus | 10043 |  |
| Explode into Current View | Special Context Menus | 10046 |  |
| Get Last Settings | Special Context Menus | 10078 |  |
| Go To Info Web Page | Special Context Menus | 9995 |  |
| Go to Drawing | Special Context Menus | 10009 |  |
| Hide Embedded Layer | Special Context Menus | 10037 |  |
| Hide Layer | Special Context Menus | 9994 |  |
| Link Tab with | Special Context Menus | 10079 |  |
| Lock Layer | Special Context Menus | 9992 |  |
| Mail Actions | Special Context Menus | 2341 |  |
| Manage All Favorites | Special Context Menus | 10032 |  |
| Manage Current Default or Selected Favorite | Special Context Menus | 10031 |  |
| Manage Favorite Folders | Special Context Menus | 10065 |  |
| Mark as Read | Special Context Menus | 2344 |  |
| Match All to Current | Special Context Menus | 10076 |  |
| Move to Completed | Special Context Menus | 2345 |  |
| Open | Special Context Menus | 10071 |  |
| Open Message | Special Context Menus | 2339 |  |
| Open Worksheet | Special Context Menus | 10016 |  |
| Open Worksheet in New Window | Special Context Menus | 10017 |  |
| Outlines | Special Context Menus | 10039 |  |
| Outlines | Special Context Menus | 10038 |  |
| Redefine with Current Settings | Special Context Menus | 10069 |  |
| Remove Marquee | Special Context Menus | 9985 |  |
| Reply All to Message | Special Context Menus | 2366 |  |
| Reply to Message | Special Context Menus | 2364 |  |
| Restore All Interior Elevations in Group | Special Context Menus | 10026 |  |
| Restore Interior Elevation | Special Context Menus | 10024 |  |
| Restore View | Special Context Menus | 10063 |  |
| Set as Linked Marker | Special Context Menus | 10022 |  |
| Set as Source Marker | Special Context Menus | 10021 |  |
| Show Selection in Energy Model Review | Special Context Menus | 10044 |  |
| Show as Trace Reference | Special Context Menus | 10030 |  |
| Temperature | Special Context Menus | 10041 |  |
| Temperature | Special Context Menus | 10040 |  |
| Unlink All Tabs | Special Context Menus | 10083 |  |
| Unlink Tab | Special Context Menus | 10081 |  |
| Unlock Layer | Special Context Menus | 9993 |  |
| Update Module and all related Hotlinks | Special Context Menus | 8197 |  |
| Wait for the next Background Conversion and log timer if created | Special Context Menus | 10062 |  |
| What's This? | Special Context Menus | 9999 |  |
| Zone List Data Type | Special Context Menus | 10033 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| 3D Document Settings... | 06 Document | 19462 | Tapir Get3DDocumentSettings, Tapir Set3DDocumentSettings |
| Create Independent Detail... | 06 Document | 1291 | Tapir CreateDetails, Tapir CreateWorksheets |
| Create Independent Elevation... | 06 Document | 1301 | Tapir CreateSections, Tapir CreateElevations |
| Create Independent Section... | 06 Document | 1300 | Tapir CreateSections, Tapir CreateElevations |
| Create Independent Worksheet... | 06 Document | 1299 | Tapir CreateDetails, Tapir CreateWorksheets |
| Delete Current Transmittal Set | 06 Document | 20753 | Tapir DeleteNavigatorItems |
| Fully Update the Drawing | 06 Document | 10087 | Tapir UpdateDrawings |
| Label Components of Selected Elements | 06 Document | 1312 | Tapir CreateLabels |
| Label Selected Elements | 06 Document | 1311 | Tapir CreateLabels |
| Layout Settings... | 06 Document | 20738 | Tapir CreateLayout, Tapir GetLayoutSettings, Tapir SetLayoutSettings |
| Link Drawing to... | 06 Document | 10003 | Tapir ChangeDrawingLink |
| New 3D Document... | 06 Document | 19461 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New Layout... | 06 Document | 529 | Tapir CreateLayout, Tapir GetLayoutSettings, Tapir SetLayoutSettings |
| Reset Renovation Status... | 06 Document | 26113 | Tapir SetRenovationStatusOfElements |
| Save View and Place on Layout | 06 Document | 531 | Tapir CreateViewsInViewMap, Tapir CreateDrawings |
| Update Drawing(s) | 06 Document | 20746 | Tapir UpdateDrawings |
| Update the drawing to frame | 06 Document | 10088 | Tapir UpdateDrawings |
| Keynotes | 28 Keynotes | 1026 | Tapir CreateKeynoteItems, Tapir ModifyKeynoteItems, Tapir CreateKeynoteLabels |
| Delete | Drawing Manager Palette Context Menus | 19204 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Link Drawing to... | Drawing Manager Palette Context Menus | 19212 | Tapir ChangeDrawingLink |
| Link to original Model View | Drawing Manager Palette Context Menus | 19214 | Tapir ChangeDrawingLink |
| Update | Drawing Manager Palette Context Menus | 19202 | Tapir UpdateDrawings |
| Camera Settings... | Navigator Context Menus | 13852 | Tapir ModifyCameras, Tapir ModifyCameraSets |
| Create New Story... | Navigator Context Menus | 13825 | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Create New Subset... | Navigator Context Menus | 13896 | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Delete | Navigator Context Menus | 13905 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Delete | Navigator Context Menus | 13880 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Delete 3D Document | Navigator Context Menus | 13946 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| Delete Camera | Navigator Context Menus | 13856 | Tapir DeleteNavigatorItems |
| Delete Detail | Navigator Context Menus | 13842 | Tapir DeleteNavigatorItems |
| Delete Elevation | Navigator Context Menus | 13936 | Tapir DeleteNavigatorItems |
| Delete Index | Navigator Context Menus | 13895 | Tapir DeleteNavigatorItems |
| Delete Interior Elevation Group | Navigator Context Menus | 13921 | Tapir DeleteNavigatorItems |
| Delete Item | Navigator Context Menus | 13998 | Tapir DeleteNavigatorItems |
| Delete Layout | Navigator Context Menus | 13886 | Tapir DeleteNavigatorItems |
| Delete Master | Navigator Context Menus | 13889 | Tapir DeleteNavigatorItems |
| Delete Path... | Navigator Context Menus | 13851 | Tapir DeleteNavigatorItems |
| Delete Publisher Set | Navigator Context Menus | 13965 | Tapir DeleteNavigatorItems |
| Delete Schedule | Navigator Context Menus | 13892 | Tapir DeleteNavigatorItems |
| Delete Section | Navigator Context Menus | 13832 | Tapir DeleteNavigatorItems |
| Delete Subset | Navigator Context Menus | 13910 | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Delete Worksheet | Navigator Context Menus | 13931 | Tapir DeleteNavigatorItems |
| Delete this Story | Navigator Context Menus | 13827 | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Detail Settings... | Navigator Context Menus | 13839 | Tapir ModifyDetailMarkers |
| Detail Settings... | Navigator Context Menus | 13915 | Tapir ModifyDetailMarkers |
| Elevation Settings... | Navigator Context Menus | 13916 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Elevation Settings... | Navigator Context Menus | 13934 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Interior Elevation Settings... | Navigator Context Menus | 13918 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Interior Elevation Settings... | Navigator Context Menus | 13919 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Layout Settings... | Navigator Context Menus | 13899 | Tapir CreateLayout, Tapir GetLayoutSettings, Tapir SetLayoutSettings |
| Modify this Camera to Current view | Navigator Context Menus | 13855 | Tapir ModifyCameras, Tapir ModifyCameraSets |
| New 3D Document from 3D... | Navigator Context Menus | 13942 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New 3D Document from Floor Plan... | Navigator Context Menus | 13980 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New Folder... | Navigator Context Menus | 13875 | Tapir CreateViewMapFolder |
| New Independent Detail... | Navigator Context Menus | 13838 | Tapir CreateDetails, Tapir CreateWorksheets |
| New Independent Elevation... | Navigator Context Menus | 13940 | Tapir CreateSections, Tapir CreateElevations |
| New Independent Section... | Navigator Context Menus | 13939 | Tapir CreateSections, Tapir CreateElevations |
| New Independent Worksheet... | Navigator Context Menus | 13927 | Tapir CreateDetails, Tapir CreateWorksheets |
| Path... | Navigator Context Menus | 13853 | Tapir ModifyCameras, Tapir ModifyCameraSets |
| Place on Layout | Navigator Context Menus | 13911 | Tapir CreateViewsInViewMap, Tapir CreateDrawings |
| Rebuild | Navigator Context Menus | 13833 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild from Model | Navigator Context Menus | 13835 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rebuild from Source View | Navigator Context Menus | 13843 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Rename 3D Document... | Navigator Context Menus | 13944 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| Rename Detail... | Navigator Context Menus | 13841 | Tapir RenameNavigatorItem |
| Rename Drawing... | Navigator Context Menus | 13990 | Tapir RenameNavigatorItem |
| Rename Elevation... | Navigator Context Menus | 13935 | Tapir RenameNavigatorItem |
| Rename Folder... | Navigator Context Menus | 13989 | Tapir RenameNavigatorItem |
| Rename Folders... | Navigator Context Menus | 13986 | Tapir RenameNavigatorItem |
| Rename Index... | Navigator Context Menus | 13894 | Tapir RenameNavigatorItem |
| Rename Interior Elevation... | Navigator Context Menus | 13920 | Tapir RenameNavigatorItem |
| Rename Item... | Navigator Context Menus | 13997 | Tapir RenameNavigatorItem |
| Rename Items... | Navigator Context Menus | 13987 | Tapir RenameNavigatorItem |
| Rename Layout... | Navigator Context Menus | 13885 | Tapir RenameNavigatorItem |
| Rename Master... | Navigator Context Menus | 13888 | Tapir RenameNavigatorItem |
| Rename Publisher Set... | Navigator Context Menus | 13964 | Tapir RenameNavigatorItem |
| Rename Schedule... | Navigator Context Menus | 13891 | Tapir RenameNavigatorItem |
| Rename Section... | Navigator Context Menus | 13831 | Tapir RenameNavigatorItem |
| Rename Story... | Navigator Context Menus | 13826 | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Rename Subset... | Navigator Context Menus | 13991 | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Rename Worksheet... | Navigator Context Menus | 13930 | Tapir RenameNavigatorItem |
| Section Settings... | Navigator Context Menus | 13829 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Section Settings... | Navigator Context Menus | 13830 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Subset Settings... | Navigator Context Menus | 13898 | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Update | Navigator Context Menus | 13907 | Tapir UpdateDrawings |
| View Settings... | Navigator Context Menus | 13879 | Tapir GetViewSettings, Tapir SetViewSettings |
| Worksheet Settings... | Navigator Context Menus | 13933 | Tapir ModifyDetailMarkers |
| Worksheet Settings... | Navigator Context Menus | 13928 | Tapir ModifyDetailMarkers |
| Delete Interior Elevation | Special Context Menus | 10025 | Tapir DeleteNavigatorItems |
| Delete Message | Special Context Menus | 2340 | Tapir DeleteNavigatorItems |
| Detail Settings... | Special Context Menus | 10057 | Tapir ModifyDetailMarkers |
| Drag a Copy Here | Special Context Menus | 9997 | Tapir CopyElements |
| Elevation Settings... | Special Context Menus | 10054 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Go to Story... | Special Context Menus | 10058 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Go to Story... | Special Context Menus | 10059 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Inject View Settings | Special Context Menus | 10075 | Tapir GetViewSettings, Tapir SetViewSettings |
| Interior Elevation Settings... | Special Context Menus | 10055 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| New 3D Document from 3D... | Special Context Menus | 19464 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New 3D Document from Floor Plan... | Special Context Menus | 19468 | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| Open Detail Drawing | Special Context Menus | 9991 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Detail Drawing in New Window | Special Context Menus | 10006 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Elevation | Special Context Menus | 10012 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Elevation in New Window | Special Context Menus | 10013 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Interior Elevation | Special Context Menus | 10014 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Interior Elevation in New Window | Special Context Menus | 10015 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Section | Special Context Menus | 9990 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Section in New Window | Special Context Menus | 10005 | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open with Current View Settings | Special Context Menus | 10074 | Tapir GetViewSettings, Tapir SetViewSettings |
| Open with Inherited View Settings | Special Context Menus | 10072 | Tapir GetViewSettings, Tapir SetViewSettings |
| Pick Up View Settings | Special Context Menus | 10073 | Tapir GetViewSettings, Tapir SetViewSettings |
| Save as View... | Special Context Menus | 10070 | Tapir SaveProject |
| Section Settings... | Special Context Menus | 10053 | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Update | Special Context Menus | 10000 | Tapir UpdateDrawings |
| View Settings... | Special Context Menus | 10064 | Tapir GetViewSettings, Tapir SetViewSettings |
| Worksheet Settings... | Special Context Menus | 10056 | Tapir ModifyDetailMarkers |

## avoid: never run by a test

| Command | Menu | Id | Functions |
|---|---|---|---|
| Release Selected Drawings | Drawing Manager Palette Context Menus | 19221 |  |
| Reserve Selected Drawings | Drawing Manager Palette Context Menus | 19218 |  |
| Update in Separate Archicad | Drawing Manager Palette Context Menus | 19210 |  |
| Open Graphisoft home page | Navigator Context Menus | 13869 |  |
| Open in New Archicad Session | Navigator Context Menus | 13883 |  |
| Release | Navigator Context Menus | 13971 |  |
| Release | Navigator Context Menus | 13954 |  |
| Release & Drop Changes | Navigator Context Menus | 13955 |  |
| Release Publisher Set | Navigator Context Menus | 13959 |  |
| Release Publisher Set & Drop Changes | Navigator Context Menus | 13960 |  |
| Release Publisher Set and Comment | Navigator Context Menus | 13961 |  |
| Release and Comment | Navigator Context Menus | 13956 |  |
| Release with All Items | Navigator Context Menus | 13974 |  |
| Reserve | Navigator Context Menus | 13952 |  |
| Reserve | Navigator Context Menus | 13969 |  |
| Reserve Publisher Set | Navigator Context Menus | 13957 |  |
| Reserve with Free Items | Navigator Context Menus | 13973 |  |
| Update in Separate Archicad | Navigator Context Menus | 13908 |  |
| Send Message... | Special Context Menus | 2355 |  |
