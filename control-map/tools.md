# Element tools and their settings

129 commands: 76 api, 42 menu, 1 dialog, 6 hand, 4 avoid. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Join Wall(s) to Curtain Wall... | 19 Curtain Wall | 810 |  |

## hand: needs clicks in the drawing, no function known

| Command | Menu | Id | Functions |
|---|---|---|---|
| Extract Boundary to Fill | 19 Curtain Wall | 814 |  |
| Redefine Boundary from Fill | 19 Curtain Wall | 815 |  |
| Split Curtain Wall | 19 Curtain Wall | 26632 |  |
| Subtract Fill from Boundary | 19 Curtain Wall | 817 |  |
| Split Stair Structure | 21 Stair | 29445 |  |
| Unify Stair Structures | 21 Stair | 29446 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| Accessory | 12 ToolBox Tools | 17192 |  |
| Arrow | 12 ToolBox Tools | 17153 |  |
| Balusters | 12 ToolBox Tools | 17209 |  |
| Beam Segment | 12 ToolBox Tools | 17226 |  |
| Column Segment | 12 ToolBox Tools | 17227 |  |
| Frame | 12 ToolBox Tools | 17189 |  |
| Handrail | 12 ToolBox Tools | 17205 |  |
| Handrail End | 12 ToolBox Tools | 17218 |  |
| Inner Post | 12 ToolBox Tools | 17208 |  |
| Junction | 12 ToolBox Tools | 17191 |  |
| Node | 12 ToolBox Tools | 1086 |  |
| Node | 12 ToolBox Tools | 1096 |  |
| Node | 12 ToolBox Tools | 1076 |  |
| Panel | 12 ToolBox Tools | 17190 |  |
| Panel | 12 ToolBox Tools | 17211 |  |
| Post | 12 ToolBox Tools | 17214 |  |
| Rail | 12 ToolBox Tools | 17206 |  |
| Rail End | 12 ToolBox Tools | 17219 |  |
| Railing Node | 12 ToolBox Tools | 17213 |  |
| Railing Segment | 12 ToolBox Tools | 17203 |  |
| Riser | 12 ToolBox Tools | 17200 |  |
| Scheme | 12 ToolBox Tools | 17193 |  |
| Segment | 12 ToolBox Tools | 1085 |  |
| Segment | 12 ToolBox Tools | 1075 |  |
| Segment | 12 ToolBox Tools | 1095 |  |
| Structure | 12 ToolBox Tools | 17201 |  |
| Toprail | 12 ToolBox Tools | 17204 |  |
| Toprail End | 12 ToolBox Tools | 17217 |  |
| Tread | 12 ToolBox Tools | 17199 |  |
| Add Fill to Boundary | 19 Curtain Wall | 816 |  |
| Copy Cell Pattern | 19 Curtain Wall | 26629 |  |
| Create Common Frames | 19 Curtain Wall | 26631 |  |
| Disconnect All Elements | 19 Curtain Wall | 811 |  |
| Enter System Edit Mode | 19 Curtain Wall | 26625 |  |
| Railing Settings | 19 Curtain Wall | 26630 |  |
| Select Connected Walls | 19 Curtain Wall | 813 |  |
| Cancel Cell Editing | 20 IES Cell Editor | 26371 |  |
| Edit Preview | 20 IES Cell Editor | 26369 |  |
| Finish Cell Editing | 20 IES Cell Editor | 26370 |  |
| Convert Pattern to Segment Length | 22 Railing | 29701 |  |
| Create Independent Segments and Nodes | 22 Railing | 29700 |  |
| Flip Railing on Reference Line | 22 Railing | 29702 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| Angle Dimension | 12 ToolBox Tools | 17170 | Tapir CreateAssociativeDimensions, Tapir CreateLevelDimensions, Tapir CreateAngleDimensions, Tapir CreateRadialDimensions |
| Arc/Circle | 12 ToolBox Tools | 17176 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Beam | 12 ToolBox Tools | 17158 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Cable Carrier Branch | 12 ToolBox Tools | 1056 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Cable Carrier Elbow | 12 ToolBox Tools | 1055 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Cable Carrier Fitting | 12 ToolBox Tools | 1058 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Cable Carrier Rigid Segment | 12 ToolBox Tools | 1054 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Cable Carrier Route | 12 ToolBox Tools | 1094 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Cable Carrier Transition | 12 ToolBox Tools | 1057 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Camera | 12 ToolBox Tools | 17183 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Change | 12 ToolBox Tools | 17197 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Column | 12 ToolBox Tools | 17157 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Corner-Window | 12 ToolBox Tools | 17159 | MCP place_corner_window |
| Curtain Wall | 12 ToolBox Tools | 17188 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Detail | 12 ToolBox Tools | 17182 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Dimension | 12 ToolBox Tools | 17167 | Tapir CreateAssociativeDimensions, Tapir CreateLevelDimensions, Tapir CreateAngleDimensions, Tapir CreateRadialDimensions |
| Door | 12 ToolBox Tools | 17160 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Drawing | 12 ToolBox Tools | 17184 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Duct Accessory | 12 ToolBox Tools | 1039 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Branch | 12 ToolBox Tools | 1036 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Elbow | 12 ToolBox Tools | 1035 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Fitting | 12 ToolBox Tools | 1040 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Flexible Segment | 12 ToolBox Tools | 1077 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Rigid Segment | 12 ToolBox Tools | 1034 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Route | 12 ToolBox Tools | 1074 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Take-Off | 12 ToolBox Tools | 1041 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Terminal | 12 ToolBox Tools | 1037 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Duct Transition | 12 ToolBox Tools | 1038 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Electrical Device | 12 ToolBox Tools | 1061 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Electrical Panel | 12 ToolBox Tools | 1060 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Elevation | 12 ToolBox Tools | 17186 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Equipment | 12 ToolBox Tools | 1059 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Figure | 12 ToolBox Tools | 17179 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Fill | 12 ToolBox Tools | 17174 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Grid Element | 12 ToolBox Tools | 17161 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Hotspot | 12 ToolBox Tools | 17180 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Interior Elevation | 12 ToolBox Tools | 17187 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Label | 12 ToolBox Tools | 17172 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Lamp | 12 ToolBox Tools | 17162 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Level Dimension | 12 ToolBox Tools | 17169 | Tapir CreateAssociativeDimensions, Tapir CreateLevelDimensions, Tapir CreateAngleDimensions, Tapir CreateRadialDimensions |
| Line | 12 ToolBox Tools | 17175 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Marquee | 12 ToolBox Tools | 17154 | Tapir GetMarquee, Tapir SetMarquee |
| Mesh | 12 ToolBox Tools | 17166 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Morph | 12 ToolBox Tools | 17196 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Object | 12 ToolBox Tools | 17161 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Opening | 12 ToolBox Tools | 17223 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Pipe Accessory | 12 ToolBox Tools | 1049 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Branch | 12 ToolBox Tools | 1046 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Elbow | 12 ToolBox Tools | 1045 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Fitting | 12 ToolBox Tools | 1050 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Flexible Segment | 12 ToolBox Tools | 1078 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Rigid Segment | 12 ToolBox Tools | 1044 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Route | 12 ToolBox Tools | 1084 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Terminal | 12 ToolBox Tools | 1047 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Pipe Transition | 12 ToolBox Tools | 1048 | Tapir CreateMEPElements, Tapir CreateMEPRoutingElements, Tapir CreateElectricalDevices, Tapir CreateElectricalPanels |
| Polyline | 12 ToolBox Tools | 17177 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Radial Dimension | 12 ToolBox Tools | 17168 | Tapir CreateAssociativeDimensions, Tapir CreateLevelDimensions, Tapir CreateAngleDimensions, Tapir CreateRadialDimensions |
| Railing | 12 ToolBox Tools | 17202 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Roof | 12 ToolBox Tools | 17165 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Section | 12 ToolBox Tools | 17181 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Shell | 12 ToolBox Tools | 17194 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Skylight | 12 ToolBox Tools | 17195 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Slab | 12 ToolBox Tools | 17164 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Spline | 12 ToolBox Tools | 17178 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Stair | 12 ToolBox Tools | 17198 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Structural Line Load | 12 ToolBox Tools | 1127 | Tapir CreateAnalyticalLoads, Tapir CreateAnalyticalLinks, Tapir CreateAnalyticalSupports |
| Structural Link | 12 ToolBox Tools | 1124 | Tapir CreateAnalyticalLoads, Tapir CreateAnalyticalLinks, Tapir CreateAnalyticalSupports |
| Structural Point Load | 12 ToolBox Tools | 1126 | Tapir CreateAnalyticalLoads, Tapir CreateAnalyticalLinks, Tapir CreateAnalyticalSupports |
| Structural Support | 12 ToolBox Tools | 1125 | Tapir CreateAnalyticalLoads, Tapir CreateAnalyticalLinks, Tapir CreateAnalyticalSupports |
| Structural Surface Load | 12 ToolBox Tools | 1128 | Tapir CreateAnalyticalLoads, Tapir CreateAnalyticalLinks, Tapir CreateAnalyticalSupports |
| Text | 12 ToolBox Tools | 17171 | Tapir CreateLineElements, Tapir CreatePolylines, Tapir CreateArcs, Tapir CreateSplines, Tapir CreateHatches, Tapir CreateTexts, Tapir CreateLabels |
| Wall | 12 ToolBox Tools | 17155 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Wall End | 12 ToolBox Tools | 17156 | MCP place_wall_end |
| Window | 12 ToolBox Tools | 17159 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |
| Worksheet | 12 ToolBox Tools | 17185 | Tapir CreateSections, Tapir CreateElevations, Tapir CreateInteriorElevations, Tapir CreateDetailMarkers, Tapir CreateWorksheetMarkers, Tapir CreateCameras, Tapir CreateDrawings, Tapir CreateChangeMarkers, Tapir CreateGridElements |
| Zone | 12 ToolBox Tools | 17173 | Tapir CreateWalls, Tapir CreateSlabs, Tapir CreateColumns, Tapir CreateObjects, MCP place_wall, MCP place_stair, MCP place_railing |

## avoid: never run by a test

| Command | Menu | Id | Functions |
|---|---|---|---|
| Handrail Connection | 12 ToolBox Tools | 17221 |  |
| Rail Connection | 12 ToolBox Tools | 17222 |  |
| Toprail Connection | 12 ToolBox Tools | 17220 |  |
| Break Connection | 19 Curtain Wall | 812 |  |
