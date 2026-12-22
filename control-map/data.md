# Properties, schedules, model checks

43 commands: 23 api, 10 menu, 10 dialog. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Element Check... | 05 Design | 870 |  |
| Edit Database... | 16 Calculate | 2050 |  |
| Edit Property Objects... | 16 Calculate | 2052 |  |
| Last Selection's Property Objects... | 16 Calculate | 2053 |  |
| Set Up List Schemes... | 16 Calculate | 2049 |  |
| Add Thermal Bridge... | Context Menu Commands and Strings for Model Review Palette | 264 |  |
| Add Zones to Thermal Block... | Context Menu Commands and Strings for Model Review Palette | 260 |  |
| Opening Catalog... | Context Menu Commands and Strings for Model Review Palette | 265 |  |
| Show Solar Analysis... | Context Menu Commands and Strings for Model Review Palette | 259 |  |
| U-value Calculator... | Context Menu Commands and Strings for Model Review Palette | 263 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| Basic | 16 Calculate | 8705 |  |
| Basic | 16 Calculate | 9217 |  |
| Basic | 16 Calculate | 8961 |  |
| Criteria | 16 Calculate | 16385 |  |
| Edit Database | 16 Calculate | 2823 |  |
| Last Selection's Property Objects | 16 Calculate | 2824 |  |
| New Property Objects | 16 Calculate | 2051 |  |
| Help | Context Menu Commands and Strings for Model Review Palette | 266 |  |
| Highlight | Issue Management | 30467 |  |
| Issue tags | Issue Management | 30471 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| Collision Detection... | 05 Design | 864 | Tapir GetCollisions |
| Calculation Rules... | 07 Options | 6159 | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Calculation Units... | 07 Options | 6147 | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Classification Manager... | 07 Options | 1565 | Tapir CreateClassificationSystems, Tapir CreateClassificationItems, Tapir ImportClassificationsXml |
| Property Manager... | 07 Options | 1562 | Tapir CreatePropertyDefinitions, Tapir UpdatePropertyDefinitions, Tapir ImportPropertiesXml |
| Link Property Objects to Criteria... | 16 Calculate | 2054 | Tapir SetLinkedPropertyObjectsOfElements |
| Open Component List | 16 Calculate | 2821 | Tapir GetQuantitiesOfElements, Tapir GetElementTable |
| Open Element List | 16 Calculate | 2820 | Tapir GetQuantitiesOfElements, Tapir GetElementTable |
| Open Link Property Objects | 16 Calculate | 16386 | Tapir SetLinkedPropertyObjectsOfElements |
| Open Zone List | 16 Calculate | 2822 | Tapir GetQuantitiesOfElements, Tapir GetElementTable |
| Model Check Report | 23 Model Check | 1025 | Tapir RunActionCenterChecks |
| Physical Model Quality... | 23 Model Check | 1026 | Tapir RunActionCenterChecks |
| Design Option Manager | 27 Design Options | 1025 | Tapir CreateDesignOptions, Tapir CreateDesignOptionCombinations |
| Design Options | 27 Design Options | 1026 | Tapir CreateDesignOptions, Tapir CreateDesignOptionCombinations |
| Delete Thermal Block... | Context Menu Commands and Strings for Model Review Palette | 262 | Tapir DeleteNavigatorItems |
| Rename Thermal Block... | Context Menu Commands and Strings for Model Review Palette | 261 | Tapir RenameNavigatorItem |
| Show Selection in 3D | Context Menu Commands and Strings for Model Review Palette | 257 | Tapir ShowElementsIn3D |
| Zoom to Selection | Context Menu Commands and Strings for Model Review Palette | 258 | Tapir ZoomToElements |
| Add to New Issue... | Issue Management | 30465 | Tapir CreateIssue, Tapir DeleteIssue, Tapir AttachElementsToIssue |
| Delete | Issue Management | 30470 | Tapir DeleteElements, Tapir DeleteNavigatorItems |
| Modify | Issue Management | 30469 | Tapir CreateIssue, Tapir DeleteIssue, Tapir AttachElementsToIssue |
| New | Issue Management | 30468 | Tapir CreateIssue, Tapir DeleteIssue, Tapir AttachElementsToIssue |
| Show Containing Issue | Issue Management | 30466 | Tapir CreateIssue, Tapir DeleteIssue, Tapir AttachElementsToIssue |
