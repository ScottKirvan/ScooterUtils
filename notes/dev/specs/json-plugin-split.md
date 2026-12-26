# JSON and File IO Plugin Split — Spec

Status: **Implemented**. The new plugin is [UE_ScooterJSON](https://github.com/ScottKirvan/UE_ScooterJSON)
(descriptor `ScooterJSON.uplugin`, module `ScooterJSON`). Items marked `[Proposed — unconfirmed]`
are implementation choices awaiting maintainer sign-off.

## Goal

Move the JSON and File IO Blueprint nodes out of ScooterUtils into a new, separate data
plugin, without breaking existing projects. A Blueprint user's only steps are to update
ScooterUtils and install and enable the new plugin.

ScooterUtils then focuses on tools for the person working in the editor (see
[../roadmap.md](../roadmap.md)).

## What Stays and What Moves

The test is who a feature serves: the developer working in the editor stays in ScooterUtils;
features that mainly run in a shipped game move.

| Feature | Serves | Outcome |
|---------|--------|---------|
| Global Config | The developer: User Global scope persists values across projects in `EditorSettings.ini`; editor-only | Stays |
| Debug Print | The developer: timestamped logging to the Output Log and log files | Stays |
| Blueprint Reflection | The developer: identifies the calling Blueprint for logging and debugging | Stays |
| Lorem Ipsum | The developer: placeholder text for UI mockups | Stays |
| JSON | The shipped game | Moved |
| File IO | Mostly the shipped game: text file load, save and append, including Android paths | Moved |

JSON and File IO together make a coherent "data in and out" plugin.

## What Moved

Both were self-contained, at these paths in this repo before the split:

- **JSON**: `Source/ScooterUtilsBPLibrary/Public/JSONBlueprintLibrary.h` and
  `Private/JSONBlueprintLibrary.cpp` (about 630 lines, 17 UFUNCTIONs); `UJSONBlueprintLibrary`,
  `EJSONFieldType`, `EJSONArrayType`.
- **File IO**: `Public/FileIO.h` and `Private/FileIO.cpp` (3 UFUNCTIONs); `UFileIO`,
  `EFileLocation`. It logs to `LogTemp`; its include of `ScooterUtilsBPLibraryModule.h`
  appears unused and was dropped in the move.
- Dependencies: engine modules only (`Core`, `CoreUObject`, `Engine`, `Json`,
  `JsonUtilities`). Nothing else in ScooterUtils calls either. The editor module's `.uplugin`
  editing in `ScooterUtilsSettings.cpp` uses the engine JSON classes directly and stays.
- Docs: `docs/guide/blueprint-nodes/json/` (index, creation, parsing, examples),
  `docs/guide/blueprint-nodes/file-io.md`, `docs/guide/cpp/json.md` and
  `docs/guide/cpp/file-io.md`.

## Why Not Keep the Module Name

The code lives in `ScooterUtilsBPLibraryModule`, alongside Debug Print, Global Config,
Blueprint Reflection and Lorem Ipsum, which stay. Two enabled plugins can't both contain a
module with the same name, so the moved code needs a new module.

## Approach: Core Redirects

Blueprints reference classes by script path (for example
`/Script/ScooterUtilsBPLibraryModule.JSONBlueprintLibrary`) and enum pins by enum path. The
new plugin maps the old paths to the new module in its own config file:

```ini
; ScooterJSON/Config/DefaultScooterJSON.ini
[CoreRedirects]
+ClassRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.JSONBlueprintLibrary", NewName="/Script/ScooterJSON.JSONBlueprintLibrary")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EJSONFieldType", NewName="/Script/ScooterJSON.EJSONFieldType")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EJSONArrayType", NewName="/Script/ScooterJSON.EJSONArrayType")
+ClassRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.FileIO", NewName="/Script/ScooterJSON.FileIO")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EFileLocation", NewName="/Script/ScooterJSON.EFileLocation")
```

Rules:

- Class, function, parameter and enum value names stay identical, so these five redirects
  are the only ones needed.
- Behavior stays byte-for-byte identical. The move is not combined with any fix or redesign.
- The redirects stay permanently; they cost nothing.
- `RunUAT BuildPlugin` leaves `Config` out of the package by default, so
  `Config/FilterPlugin.ini` lists the redirects file. Without it, packaged builds of the plugin
  can't load old Blueprints.

Engine evidence (UE 5.8 source):

- `InitUObject` (`Runtime/CoreUObject/Private/UObject/Obj.cpp`) reads `[CoreRedirects]` from
  every loaded config file at startup, which includes enabled plugins' config.
- Epic's BlendStack plugin moved classes out of PoseSearch into its own plugin the same way,
  including a Blueprint function library, with redirects in `DefaultBlendStack.ini`:
  `ClassRedirects=(OldName="/Script/PoseSearch.BlendStackAnimNodeLibrary",NewName="/Script/BlendStack.BlendStackAnimNodeLibrary")`.
- 116 engine plugins ship `[CoreRedirects]` in their config.

## User Impact

| User | Steps | Result |
|------|-------|--------|
| Blueprint user | Update ScooterUtils; install and enable the new plugin | Graphs load and compile with connections intact. Saving a Blueprint records the new paths. |
| Blueprint user who doesn't enable the new plugin | Update ScooterUtils only | JSON and File IO nodes fail to resolve; those Blueprints don't compile until the plugin is enabled, and must not be saved before then (see [Without the New Plugin](#without-the-new-plugin)). |
| Blueprint user who adds the new plugin but keeps the old ScooterUtils | Update ScooterUtils too | Both contain the same classes and headers. Building from source fails with "Two headers with the same name is not allowed". |
| C++ user | Add `ScooterJSON` to `Build.cs` dependencies | `#include "JSONBlueprintLibrary.h"` and `#include "FileIO.h"` are unchanged if the headers keep their names. Breaking for C++, so released as a breaking change. |
| Packaged game | Repackage with the new plugin enabled | Unaffected until repackaged. |

## Closing the Gap

The case to handle is a user who updates ScooterUtils without enabling the new plugin.
`ScooterUtils.uplugin` lists ScooterJSON under `Plugins` with `"Optional": true`, so
ScooterUtils still loads when it isn't installed. `[Proposed — unconfirmed]`

**The optional reference doesn't enable ScooterJSON in every project.** Outside Shipping
builds, the engine only follows an optional reference to a plugin that the running target was
built with (`AllowedOptionalDependencies` in `PluginManager.cpp`, read from `BuildPlugins` in
the target receipt; present in UE 5.4–5.8). Checked in UE 5.8:

| Project | ScooterJSON installed in | Enabled? |
|---------|--------------------------|----------|
| Any | The project's `Plugins` folder | Yes, because project plugins are on by default |
| Blueprint-only | The engine | **No.** The engine's own receipt doesn't list it, so the reference is ignored without a message |
| C++, after building the editor target | The engine | Yes. The project's receipt lists it once UnrealBuildTool has followed the reference |
| Any | Nowhere | ScooterUtils loads normally |

The engine-installed rows were simulated with `"EnabledByDefault": false` in a project copy,
which gives the same default. A Blueprint-only user who installs both plugins from Fab must
therefore enable ScooterJSON by hand. Ways to close that, undecided unless noted:

1. `"EnabledByDefault": true` in `ScooterJSON.uplugin`. `BuildPlugin` strips it from packaged
   plugins, so it wouldn't help a Fab install.
2. A required dependency. It does enable ScooterJSON in that project, but ScooterUtils then
   fails to load when ScooterJSON isn't installed.
3. A startup notice in ScooterUtils when ScooterJSON isn't enabled. Decided against.

### Without the New Plugin

Recorded in UE 5.8 with a fixture Blueprint using all 20 nodes, variables of the three enum
types, an array of one, a function parameter, and a **Switch** on one. Results are the same
whether ScooterJSON is disabled or not installed:

- The Blueprint opens with every node, link and pin value still visible, but in an error
  state. Compiling gives 108 errors and 20 warnings: `Could not find a function named
  "AddField" in 'BP_MovedNodes'` for each node, and `In use pin <name> no longer exists on
  node <node>` for its pins.
- Enabling ScooterJSON without having saved restores everything.
- **Saving in that state loses data.** The function nodes recover once ScooterJSON is enabled,
  because the engine finds a missing function by name in any function library. Enum types
  don't: variables, function parameters and arrays of the three enums become plain bytes and
  their values reset, the engine inserts **Byte to Enum** nodes to keep the links, and a
  **Switch** on one of the enums fails to compile (`Switch on (bad enum) must have a valid
  enum`).

## Release

- ScooterUtils removes the moved code in a breaking release (`feat!:` or a `BREAKING CHANGE:`
  footer), since C++ callers must change.
- The new plugin's first release contains the unchanged code plus the redirects.
- The release notes and docs give the migration steps.
- The ScooterUtils JSON and File IO docs pages move to the new plugin's docs, leaving
  pointer pages.

## Relationship to the JSON Redesign

The [redesign spec](https://github.com/ScottKirvan/UE_ScooterJSON/blob/main/notes/dev/specs/json-node-redesign.md)
planned a consistency redesign inside ScooterUtils. The spec and its issues are now in the new
plugin's repo ([#4](https://github.com/ScottKirvan/UE_ScooterJSON/issues/4), [#5](https://github.com/ScottKirvan/UE_ScooterJSON/issues/5) and [#6](https://github.com/ScottKirvan/UE_ScooterJSON/issues/6)). The move also removes the reason
for a second class name: the new plugin is free to name its node set cleanly.

## Acceptance Criteria

- Given a Blueprint saved with the current ScooterUtils that uses every JSON and File IO node
  and has variables of `EJSONFieldType`, `EJSONArrayType` and `EFileLocation`, when it's
  opened with the split ScooterUtils and the new plugin enabled, then it compiles with every
  connection intact, no new warnings, and identical outputs.
- Given the same Blueprint, when it's opened with the split ScooterUtils and the new plugin
  **not** enabled, then the failure is recorded exactly (messages, node state), including
  whether saving it in that state loses the node references.
- Given a Blueprint using Debug Print, Global Config, Blueprint Reflection and Lorem Ipsum,
  when it's opened with the split ScooterUtils, then it compiles unchanged.
- Given C++ code calling `UJSONBlueprintLibrary` or `UFileIO`, when `ScooterJSON` is added to
  its `Build.cs`, then it compiles with no other changes.
- Given each supported engine version (UE 5.4–5.8), the first criterion holds.

## Testing

UE_ScooterJSON has automation tests (`ScooterJSON.*`) for the nodes' behavior, the names saved
Blueprints depend on, and the redirects. Opening a Blueprint saved by the old version was
checked with a temporary commandlet that built the fixture with the pre-split code, then
compared every node, pin, link and output after the split. It isn't part of either plugin.

Checked in UE 5.8: 20 nodes, 60 graph nodes and 105 links load and compile with no errors,
warnings or lost connections, and every output is identical.

## Open Questions

Both are now in UE_ScooterJSON's `notes/TODO.md`:

1. How to enable ScooterJSON for Blueprint-only users who install it in the engine (see
   [Closing the Gap](#closing-the-gap)).
2. Whether the nodes keep the **Scooter Utilities** Blueprint category in their new home. They
   do for now. `[Proposed — unconfirmed]`
