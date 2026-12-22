# Project, files, libraries, teamwork

107 commands: 18 api, 20 menu, 30 dialog, 39 avoid. A route is a lead until a test proves it.

## dialog: needs Dialog Surfer

| Command | Menu | Id | Functions |
|---|---|---|---|
| Door... | 01 File | 14349 |  |
| Drawing Title... | 01 File | 14342 |  |
| Extract a Container... | 01 File | 18178 |  |
| Import BIM Content... | 01 File | 543 |  |
| Label... | 01 File | 14355 |  |
| MEP Part... | 01 File | 14343 |  |
| New Object... | 01 File | 14337 |  |
| Object... | 01 File | 14348 |  |
| Open Object by Subtype... | 01 File | 14339 |  |
| Open Object... | 01 File | 14338 |  |
| Page Setup... | 01 File | 526 |  |
| Place External Drawing from BIMcloud ... | 01 File | 534 |  |
| Place External Drawing... | 01 File | 532 |  |
| Plot Setup... | 01 File | 524 |  |
| Plot... | 01 File | 525 |  |
| Publish... | 01 File | 14593 | Tapir PublishPublisherSet, Tapir GetPublisherSets (partly: sets cannot be created or changed) |
| Railing Panel... | 01 File | 14353 |  |
| Railing Post... | 01 File | 14354 |  |
| Save Hotlink as File... | 01 File | 8199 |  |
| Stair Riser... | 01 File | 14351 |  |
| Stair Tread... | 01 File | 14352 |  |
| Window... | 01 File | 14350 |  |
| Add Teamwork Comment... | 08 Teamwork | 2351 |  |
| New Message... | 08 Teamwork | 2352 |  |
| Review Selected Elements... | 08 Teamwork | 2357 |  |
| Set User Color... | 08 Teamwork | 2353 |  |
| Teamwork Comments & Log... | 08 Teamwork | 2350 |  |
| User Settings... | 08 Teamwork | 2354 |  |
| About Archicad®... | 10 Help | 3330 |  |
| License Information... | 10 Help | 3341 |  |

## menu: no dialog, runs as a menu command

| Command | Menu | Id | Functions |
|---|---|---|---|
| Archicad Home | 00 Home Screen | 1025 |  |
| Edit Module in separate Archicad | 01 File | 538 |  |
| Session Report | 01 File | 2829 |  |
| Show in Library Manager | 01 File | 541 |  |
| Update Graphical Overrides for Use in Start Edition | 01 File | 549 |  |
| Create Travel Pack | 08 Teamwork | 2360 |  |
| Grant To | 08 Teamwork | 2342 |  |
| Import Travel Pack | 08 Teamwork | 2361 |  |
| Local Data Manager | 08 Teamwork | 2362 |  |
| Reload Teamwork Project from Server | 08 Teamwork | 2343 |  |
| Reservation Results | 08 Teamwork | 2349 |  |
| Hide Learning Content | 10 Help | 3352 |  |
| Open SSA Site Link | 10 Help | 3347 |  |
| Show Tool Tips | 10 Help | 3329 |  |
| Suspend saving to Recovery File while this Project is open | Saving to Recovery File Statusbar Panel | 28674 |  |
| Suspend saving to Recovery Filefor an hour | Saving to Recovery File Statusbar Panel | 28673 |  |
| Run Network Diagnostic | Teamwork Statusbar Panel | 26882 |  |
| Show New Message Alert | Teamwork Statusbar Panel | 26883 |  |
| Stop uploading archive | Teamwork Statusbar Panel | 28929 |  |
| Work Offline | Teamwork Statusbar Panel | 26881 |  |

## api: a function gives the same result

| Command | Menu | Id | Functions |
|---|---|---|---|
| Break Hotlink (Embed Elements) | 01 File | 8198 | Tapir CreateHotlinkNodes, Tapir CreateHotlinkInstances, Tapir UpdateHotlinks, Tapir BreakHotlinkNodes |
| Create Container... | 01 File | 18177 | Tapir SaveProjectAsArchive |
| Hotlink Module Manager... | 01 File | 8194 | Tapir CreateHotlinkNodes, Tapir CreateHotlinkInstances, Tapir UpdateHotlinks, Tapir BreakHotlinkNodes |
| Library Manager... | 01 File | 523 | Tapir SetLibraries, Tapir AddLibraries, Tapir ModifyLibraryList, Tapir CheckLibraries |
| Location Settings... | 01 File | 517 | Tapir SetGeoLocation, Tapir SetPlaceSettings |
| Merge from File... | 01 File | 516 | Tapir MergeFile |
| New... | 01 File | 513 | Tapir NewProject |
| Open... | 01 File | 515 | Tapir OpenProject |
| Place Hotlink... | 01 File | 8193 | Tapir CreateHotlinkNodes, Tapir CreateHotlinkInstances, Tapir UpdateHotlinks, Tapir BreakHotlinkNodes |
| Print... | 01 File | 527 | Tapir PrintView |
| Project Info... | 01 File | 521 | Tapir SetProjectInfoField, Tapir CreateProjectInfoFields |
| Project Notes | 01 File | 2827 | Tapir GetProjectNotes, Tapir SetProjectNotes |
| Reload Libraries | 01 File | 14344 | Tapir ReloadLibraries |
| Replace Attributes... | 01 File | 540 | Tapir ImportAttributesFromProject, Tapir DeleteAndReplaceAttributes, Tapir ReindexAttributes, Tapir RenameAttributes |
| Save | 01 File | 518 | Tapir SaveProject |
| Save Selection as Module... | 01 File | 8195 | Tapir SaveAsModuleFile |
| Save as... | 01 File | 519 | Tapir SaveProject |
| Set Project North | 01 File | 520 | Tapir SetGeoLocation, Tapir SetPlaceSettings |

## avoid: never run by a test

| Command | Menu | Id | Functions |
|---|---|---|---|
| Check for Updates... | 00 Home Screen | 1026 |  |
| Close Project | 01 File | 537 |  |
| Download & Open from BIMcloud... | 01 File | 547 |  |
| Download BIM Content... | 01 File | 544 |  |
| Exit | 01 File | 528 |  |
| Export to BIMcloud... | 01 File | 546 |  |
| Manage BIMcloud Libraries... | 01 File | 535 |  |
| Merge from BIMcloud... | 01 File | 545 |  |
| New & Reset All | 01 File | 514 |  |
| Open/Join Teamwork Project... | 01 File | 533 |  |
| Project Preview & Architect Credits in BIMx | 01 File | 2828 |  |
| Publish BIMx Hyper-model... | 01 File | 14594 |  |
| Rollback All Library Packages... | 01 File | 553 |  |
| Share Object... | 01 File | 539 |  |
| Force User to Leave Project | 08 Teamwork | 2346 |  |
| Leave Teamwork Project | 08 Teamwork | 2333 |  |
| Migrate Prepared Teamwork Projects... | 08 Teamwork | 536 |  |
| Open BIMcloud Manager... | 08 Teamwork | 2348 |  |
| Prepare for Migration... | 08 Teamwork | 2363 |  |
| Receive & Visualize | 08 Teamwork | 2367 |  |
| Receive Changes | 08 Teamwork | 2328 |  |
| Receive, then Compare | 08 Teamwork | 2369 |  |
| Release | 08 Teamwork | 2373 |  |
| Release All | 08 Teamwork | 2335 |  |
| Release All Unmodified Elements | 08 Teamwork | 2337 |  |
| Release All and Comment | 08 Teamwork | 2371 |  |
| Reserve | 08 Teamwork | 2372 |  |
| Reserve All | 08 Teamwork | 2359 |  |
| Reserve Elements... | 08 Teamwork | 2334 |  |
| Send & Receive | 08 Teamwork | 2329 |  |
| Send & Receive, then Compare | 08 Teamwork | 2370 |  |
| Send Changes | 08 Teamwork | 2327 |  |
| Send Changes & Comment | 08 Teamwork | 2356 |  |
| Share... | 08 Teamwork | 2325 |  |
| Archicad Help | 10 Help | 3334 |  |
| Create Support Package... | 10 Help | 3342 |  |
| Learning Center | 10 Help | 3355 |  |
| Sign Out | 10 Help | 3349 |  |
| Upload Software Key | 10 Help | 3350 |  |
