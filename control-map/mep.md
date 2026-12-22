# MEP and structural analysis

39 commands: 8 api, 23 menu, 8 dialog. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Create Structural Links... | 25 Structural Analytical Model | 1025 |  |
| Create Structural Supports... | 25 Structural Analytical Model | 1026 |  |
| Create/Update Loads... | 25 Structural Analytical Model | 1029 |  |
| Load Mapping... | 25 Structural Analytical Model | 1031 |  |
| Structural Analytical Model Quality... | 25 Structural Analytical Model | 1037 |  |
| Structural Analytical Model Representation... | 25 Structural Analytical Model | 1078 |  |
| Structural Analytical Model Units... | 25 Structural Analytical Model | 1076 |  |
| Structural Load Units... | 25 Structural Analytical Model | 1077 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| End/Edge Releases | 25 Structural Analytical Model | 27139 |  |
| Generate self-weight loads (core components) | 25 Structural Analytical Model | 1027 |  |
| Load Case Palette | 25 Structural Analytical Model | 1036 |  |
| Local Coordinate Systems | 25 Structural Analytical Model | 27141 |  |
| Nodes | 25 Structural Analytical Model | 27138 |  |
| Profiles of Load-Bearing Cores | 25 Structural Analytical Model | 27140 |  |
| Replacement Profiles of Varying Members | 25 Structural Analytical Model | 27145 |  |
| Structural Analytical Model | 25 Structural Analytical Model | 27137 |  |
| Transparent 2D Members | 25 Structural Analytical Model | 27143 |  |
| Transparent Physical Model | 25 Structural Analytical Model | 27142 |  |
| Transparent Symbols | 25 Structural Analytical Model | 27144 |  |
| Update self-weight loads (core components) | 25 Structural Analytical Model | 1028 |  |
| Convert Selection to Equipment | 30 MEP PLUGIN | 1134 |  |
| Convert Selection to Object(s) | 30 MEP PLUGIN | 1144 |  |
| MEP Reference Lines | 30 MEP PLUGIN | 1164 |  |
| MEP Slopes | 30 MEP PLUGIN | 1174 |  |
| MEP System Browser | 30 MEP PLUGIN | 1025 |  |
| Open MEP Connections | 30 MEP PLUGIN | 1154 |  |
| Purge Unused MEP Nodes | 30 MEP PLUGIN | 1028 |  |
| Resolve MEP Connections | 30 MEP PLUGIN | 1194 |  |
| Select Connected Horizontal Routes | 30 MEP PLUGIN | 1027 |  |
| Select Connected MEP Elements | 30 MEP PLUGIN | 1026 |  |
| Set up default libparts in MEP Elements | 30 MEP PLUGIN | 1025 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| Load Categories... | 25 Structural Analytical Model | 1030 | Tapir CreateAnalyticalLoadGroups, Tapir CreateAnalyticalLoadCases |
| Load Combinations... | 25 Structural Analytical Model | 1034 | Tapir CreateAnalyticalLoadCombinations |
| Load Manager... | 25 Structural Analytical Model | 1033 | Tapir CreateAnalyticalLoadGroups, Tapir CreateAnalyticalLoadCases |
| Structural Analytical Model Generation Rules... | 25 Structural Analytical Model | 1032 | Tapir UpdateAnalyticalModel, Tapir SetAnalyticalGenerationSettingsToNoRule |
| Electrical Project Settings... | 30 MEP PLUGIN | 1188 | Tapir ModifyElectricalProjectSettings |
| MEP Model Quality... | 30 MEP PLUGIN | 1184 | Tapir RunActionCenterChecks |
| Rebuild MEP Properties | 30 MEP PLUGIN | 1026 | Tapir RebuildView, Tapir RebuildCurrentDatabase |
| Route Specifications... | 30 MEP PLUGIN | 1124 | Tapir GetMEPPreferenceTables, Tapir SetMEPPreferenceTableRows |
