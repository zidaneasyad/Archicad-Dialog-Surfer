# Dialog or function?

**Rule: use the function whenever it does the whole job.** It needs no window, does not take over the screen, and does many
elements in one call. Use a dialog only for what no function does, and only for that part of the job.

Seen live: a function that answers "done" may still not keep the value (the texture of a surface). Read back; if it was not kept,
use the dialog.

## Use the function (134)

| Command | Segment | Function |
|---|---|---|
| Element ID Manager... | addons | Tapir SetDetailsOfElements |
| Exterior Dimensioning... | addons | Tapir CreateAssociativeDimensions, Tapir CreateWallThicknessDimensions |
| Grid System ... | addons | Tapir CreateGridElements |
| Interior Dimensioning... | addons | Tapir CreateAssociativeDimensions, Tapir CreateWallThicknessDimensions |
| Search & Replace Text... | addons | Tapir ChangeTextContent |
| Attribute Manager... | attributes | Tapir ImportAttributesFromProject, Tapir DeleteAndReplaceAttributes, Tapir ReindexAttributes, Tapir RenameAttributes |
| Building Materials... | attributes | Tapir CreateBuildingMaterials, Tapir GetBuildingMaterials |
| Composites... | attributes | Tapir CreateComposites, Tapir GetComposites |
| Fills... | attributes | Tapir CreateFills, Tapir GetFills, Tapir ConsolidateFills |
| Graphic Override Combinations... | attributes | Tapir CreateGraphicOverrideCombinations, Tapir ModifyGraphicOverrideCombinations |
| Graphic Override Rules... | attributes | Tapir CreateGraphicOverrideRules, Tapir ModifyGraphicOverrideRules, Tapir DeleteGraphicOverrideRules |
| Layers (Model Views)... | attributes | Tapir GetLayers, Tapir CreateLayers, Tapir ModifyLayers, Tapir CreateLayerCombinations, Tapir ActivateLayerCombination |
| Lines... | attributes | Tapir CreateLines, Tapir GetLines, Tapir ConsolidateLines |
| MEP Systems... | attributes | Tapir CreateMEPSystems, Tapir GetMEPSystems |
| Pens & Color (Model Views)... | attributes | Tapir CreatePenTables, Tapir ModifyPens, Tapir SetPens |
| Profile Manager... | attributes | Tapir CreateProfiles, Tapir GetProfiles |
| Zone Categories... | attributes | Tapir CreateZoneCategories, Tapir GetZoneCategories |
| Add to New Issue... | data | Tapir CreateIssue, Tapir DeleteIssue, Tapir AttachElementsToIssue |
| Calculation Rules... | data | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Calculation Units... | data | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Classification Manager... | data | Tapir CreateClassificationSystems, Tapir CreateClassificationItems, Tapir ImportClassificationsXml |
| Collision Detection... | data | Tapir GetCollisions |
| Delete Thermal Block... | data | Tapir DeleteNavigatorItems |
| Link Property Objects to Criteria... | data | Tapir SetLinkedPropertyObjectsOfElements |
| Physical Model Quality... | data | Tapir RunActionCenterChecks |
| Property Manager... | data | Tapir CreatePropertyDefinitions, Tapir UpdatePropertyDefinitions, Tapir ImportPropertiesXml |
| Rename Thermal Block... | data | Tapir RenameNavigatorItem |
| 3D Document Settings... | documents | Tapir Get3DDocumentSettings, Tapir Set3DDocumentSettings |
| Camera Settings... | documents | Tapir ModifyCameras, Tapir ModifyCameraSets |
| Create Independent Detail... | documents | Tapir CreateDetails, Tapir CreateWorksheets |
| Create Independent Elevation... | documents | Tapir CreateSections, Tapir CreateElevations |
| Create Independent Section... | documents | Tapir CreateSections, Tapir CreateElevations |
| Create Independent Worksheet... | documents | Tapir CreateDetails, Tapir CreateWorksheets |
| Create New Story... | documents | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Create New Subset... | documents | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Delete Path... | documents | Tapir DeleteNavigatorItems |
| Detail Settings... | documents | Tapir ModifyDetailMarkers |
| Elevation Settings... | documents | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Go to Story... | documents | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Interior Elevation Settings... | documents | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Layout Settings... | documents | Tapir CreateLayout, Tapir GetLayoutSettings, Tapir SetLayoutSettings |
| Link Drawing to... | documents | Tapir ChangeDrawingLink |
| New 3D Document from 3D... | documents | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New 3D Document from Floor Plan... | documents | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New 3D Document... | documents | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| New Folder... | documents | Tapir CreateViewMapFolder |
| New Independent Detail... | documents | Tapir CreateDetails, Tapir CreateWorksheets |
| New Independent Elevation... | documents | Tapir CreateSections, Tapir CreateElevations |
| New Independent Section... | documents | Tapir CreateSections, Tapir CreateElevations |
| New Independent Worksheet... | documents | Tapir CreateDetails, Tapir CreateWorksheets |
| New Layout... | documents | Tapir CreateLayout, Tapir GetLayoutSettings, Tapir SetLayoutSettings |
| Path... | documents | Tapir ModifyCameras, Tapir ModifyCameraSets |
| Rename 3D Document... | documents | Tapir Create3DDocuments, Tapir RenameNavigatorItem, Tapir DeleteNavigatorItems |
| Rename Detail... | documents | Tapir RenameNavigatorItem |
| Rename Drawing... | documents | Tapir RenameNavigatorItem |
| Rename Elevation... | documents | Tapir RenameNavigatorItem |
| Rename Folder... | documents | Tapir RenameNavigatorItem |
| Rename Folders... | documents | Tapir RenameNavigatorItem |
| Rename Index... | documents | Tapir RenameNavigatorItem |
| Rename Interior Elevation... | documents | Tapir RenameNavigatorItem |
| Rename Item... | documents | Tapir RenameNavigatorItem |
| Rename Items... | documents | Tapir RenameNavigatorItem |
| Rename Layout... | documents | Tapir RenameNavigatorItem |
| Rename Master... | documents | Tapir RenameNavigatorItem |
| Rename Publisher Set... | documents | Tapir RenameNavigatorItem |
| Rename Schedule... | documents | Tapir RenameNavigatorItem |
| Rename Section... | documents | Tapir RenameNavigatorItem |
| Rename Story... | documents | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Rename Subset... | documents | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| Rename Worksheet... | documents | Tapir RenameNavigatorItem |
| Reset Renovation Status... | documents | Tapir SetRenovationStatusOfElements |
| Save as View... | documents | Tapir SaveProject |
| Section Settings... | documents | Tapir SetSectionsAndElevationsDetails, Tapir SetInteriorElevationsDetails |
| Subset Settings... | documents | Tapir CreateLayoutSubset, Tapir ChangeLayoutSubsetSettings |
| View Settings... | documents | Tapir GetViewSettings, Tapir SetViewSettings |
| Worksheet Settings... | documents | Tapir ModifyDetailMarkers |
| Crop to Single-plane Roof... | edit | Tapir TrimElements |
| Edit Selected Composite/Profile... | edit | Tapir CreateProfiles, Tapir GetProfiles |
| Edit Selection Set... | edit | Tapir CreateElementSets |
| Element Transfer Settings... | edit | Tapir CreateFavoritesFromElements, Tapir ApplyFavoritesToElements |
| Elevate... | edit | Tapir ElevateElements |
| Fill Consolidation... | edit | Tapir CreateFills, Tapir GetFills, Tapir ConsolidateFills |
| Find & Select... | edit | Tapir GetElementsByCriteria, Tapir FilterElements, Tapir ChangeSelectionOfElements, MCP criteria_evaluator |
| Linework Consolidation... | edit | Tapir CreateLines, Tapir GetLines, Tapir ConsolidateLines |
| Modify Slab Reference Plane... | edit | Tapir ModifyWalls, Tapir ModifySlabs |
| Modify Wall Reference Line... | edit | Tapir ModifyWalls, Tapir ModifySlabs |
| Relink Home Story... | edit | Tapir SetElementFields |
| Resize... | edit | Tapir ScaleElements |
| Solid Element Operations... | edit | Tapir CreateSolidElementLinks, Tapir CreateSolidOperations |
| Story Settings... | edit | Tapir SetStories, Tapir InsertStory, Tapir DeleteStory, Tapir ModifyStory |
| Text Style... | edit | Tapir ModifyTexts |
| Update Zones... | edit | Tapir UpdateZones, Tapir GetZoneLabelingSettings, Tapir SetZoneLabelingSettings |
| Dimensions... | environment | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Legacy... | environment | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Model Rebuild Options... | environment | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Reference Levels... | environment | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Working Units... | environment | Tapir GetProjectPreferences, Tapir SetProjectPreferences |
| Zones... | environment | Tapir UpdateZones, Tapir GetZoneLabelingSettings, Tapir SetZoneLabelingSettings |
| Electrical Project Settings... | mep | Tapir ModifyElectricalProjectSettings |
| Load Categories... | mep | Tapir CreateAnalyticalLoadGroups, Tapir CreateAnalyticalLoadCases |
| Load Combinations... | mep | Tapir CreateAnalyticalLoadCombinations |
| Load Manager... | mep | Tapir CreateAnalyticalLoadGroups, Tapir CreateAnalyticalLoadCases |
| MEP Model Quality... | mep | Tapir RunActionCenterChecks |
| Route Specifications... | mep | Tapir GetMEPPreferenceTables, Tapir SetMEPPreferenceTableRows |
| Structural Analytical Model Generation Rules... | mep | Tapir UpdateAnalyticalModel, Tapir SetAnalyticalGenerationSettingsToNoRule |
| Create Container... | project | Tapir SaveProjectAsArchive |
| Hotlink Module Manager... | project | Tapir CreateHotlinkNodes, Tapir CreateHotlinkInstances, Tapir UpdateHotlinks, Tapir BreakHotlinkNodes |
| Library Manager... | project | Tapir SetLibraries, Tapir AddLibraries, Tapir ModifyLibraryList, Tapir CheckLibraries |
| Location Settings... | project | Tapir SetGeoLocation, Tapir SetPlaceSettings |
| Merge from File... | project | Tapir MergeFile |
| New... | project | Tapir NewProject |
| Open... | project | Tapir OpenProject |
| Place Hotlink... | project | Tapir CreateHotlinkNodes, Tapir CreateHotlinkInstances, Tapir UpdateHotlinks, Tapir BreakHotlinkNodes |
| Print... | project | Tapir PrintView |
| Project Info... | project | Tapir SetProjectInfoField, Tapir CreateProjectInfoFields |
| Replace Attributes... | project | Tapir ImportAttributesFromProject, Tapir DeleteAndReplaceAttributes, Tapir ReindexAttributes, Tapir RenameAttributes |
| Save Selection as Module... | project | Tapir SaveAsModuleFile |
| Save as... | project | Tapir SaveProject |
| 3D Projection Settings... | views | Tapir Get3DProjectionSettings, Tapir Set3DProjectionSettings |
| Filter and Cut Elements in 3D... | views | Tapir Get3DFilterAndCutSettings, Tapir Set3DFilterAndCutSettings |
| Floor Plan Cut Plane... | views | MCP get_floor_plan_cut_plane, MCP set_floor_plan_cut_plane |
| Floor Plan Scale... | views | Tapir SetCurrentWindowDrawingScale |
| Go to Layout... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Grids & Background... | views | Tapir GetGridSettings, Tapir SetGridSettings |
| Open 3D Documents... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Detail Drawing... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Elevation... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Interior Elevation... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Layout... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Master Layout... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Section... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Open Worksheets... | views | Tapir ChangeWindow, MCP switch_to_navigator_item |
| Partial Structure Display... | views | Tapir GetStructureDisplay, Tapir SetStructureDisplay |
| Set Window Size... | views | Tapir Get3DWindowSettings, Tapir Set3DWindowSettings |

## Function first, dialog for the rest (16)

| Command | Segment | Function | Only by dialog |
|---|---|---|---|
| IFC Project Manager... | addons | Tapir GetIFCExportTranslators, Tapir IFCFileOperation | translators cannot be changed |
| IFC Translators... | addons | Tapir GetIFCExportTranslators, Tapir IFCFileOperation | translators cannot be changed |
| Scheme Settings... | addons | Tapir GetSchedules | read only |
| Surfaces... | attributes | Tapir CreateSurfaces, Tapir GetSurfaces | a texture cannot be removed |
| Create New Transmittal Set... | documents | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues | not worked out yet |
| Drawing Settings... | documents | Tapir CreateDrawings, Tapir GetDrawingContentBoxes | not worked out yet |
| Master Layout Settings... | documents | Tapir GetLayoutSettings, Tapir SetLayoutSettings | no function creates a master layout |
| New Schedule... | documents | Tapir GetSchedules | read only |
| Transmittal History... | documents | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues | not worked out yet |
| Transmittal Set Details... | documents | Tapir GetDocumentRevisions, Tapir GetRevisionIssues, Tapir ModifyRevisionIssues | not worked out yet |
| Publish... | project | Tapir PublishPublisherSet, Tapir GetPublisherSets | sets cannot be created or changed |
| 3D Styles... | views | Tapir Create3DStyles, Tapir Change3DStyles, Tapir Get3DStyleDetails | SetCurrent3DStyle always refuses |
| Model View Options... | views | Tapir GetModelViewOptionDetails, Tapir SetViewOptions | no function creates, renames or changes a stored combination |
| Open Schedule... | views | Tapir GetSchedules | read only |
| Renovation Filter Options... | views | Tapir GetRenovationFilters, Tapir SetActiveRenovationFilter | no function creates or changes a filter |
| Select and Manage Scenes... | views | Tapir GetRenderingScenes, Tapir SetCurrentRenderingScene, Tapir PhotoRender | scene settings not writable |
