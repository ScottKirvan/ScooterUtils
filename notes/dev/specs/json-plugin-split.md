# JSON and File IO Plugin Split — Spec

Status: **Proposal**.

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
| JSON | The shipped game | Moves |
| File IO | Mostly the shipped game: text file load, save and append, including Android paths | Moves |

JSON and File IO together make a coherent "data in and out" plugin.

## What Moves

Both are self-contained:

- **JSON**: `Source/ScooterUtilsBPLibrary/Public/JSONBlueprintLibrary.h` and
  `Private/JSONBlueprintLibrary.cpp` (about 630 lines, 17 UFUNCTIONs); `UJSONBlueprintLibrary`,
  `EJSONFieldType`, `EJSONArrayType`.
- **File IO**: `Public/FileIO.h` and `Private/FileIO.cpp` (3 UFUNCTIONs); `UFileIO`,
  `EFileLocation`. It logs to `LogTemp`; its include of `ScooterUtilsBPLibraryModule.h`
  appears unused and is dropped in the move.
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
; <NewPlugin>/Config/Default<NewPlugin>.ini
[CoreRedirects]
+ClassRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.JSONBlueprintLibrary", NewName="/Script/<NewModule>.JSONBlueprintLibrary")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EJSONFieldType", NewName="/Script/<NewModule>.EJSONFieldType")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EJSONArrayType", NewName="/Script/<NewModule>.EJSONArrayType")
+ClassRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.FileIO", NewName="/Script/<NewModule>.FileIO")
+EnumRedirects=(OldName="/Script/ScooterUtilsBPLibraryModule.EFileLocation", NewName="/Script/<NewModule>.EFileLocation")
```

Rules:

- Class, function, parameter and enum value names stay identical, so these five redirects
  are the only ones needed.
- Behavior stays byte-for-byte identical. The move is not combined with any fix or redesign.
- The redirects stay permanently; they cost nothing.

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
| Blueprint user who doesn't enable the new plugin | Update ScooterUtils only | JSON and File IO nodes fail to resolve; those Blueprints don't compile until the plugin is enabled. |
| C++ user | Add `<NewModule>` to `Build.cs` dependencies | `#include "JSONBlueprintLibrary.h"` and `#include "FileIO.h"` are unchanged if the headers keep their names. Breaking for C++, so released as a breaking change. |
| Packaged game | Repackage with the new plugin enabled | Unaffected until repackaged. |

## Closing the Gap

The case to handle is a user who updates ScooterUtils without enabling the new plugin.
Options:

1. **Plugin dependency.** ScooterUtils lists the new plugin under `Plugins` in its `.uplugin`,
   so enabling ScooterUtils enables it. ScooterUtils then fails to load if the new plugin
   isn't installed, so the two ship together.
2. **Startup notice.** ScooterUtils shows a one-time notification: "The JSON and File IO nodes
   moved to <NewPlugin>. Enable it to keep using them."
3. **Both.**

## Release

- ScooterUtils removes the moved code in a breaking release (`feat!:` or a `BREAKING CHANGE:`
  footer), since C++ callers must change.
- The new plugin's first release contains the unchanged code plus the redirects.
- The release notes and docs give the migration steps.
- The ScooterUtils JSON and File IO docs pages move to the new plugin's docs, leaving
  pointer pages.

## Relationship to the JSON Redesign

[json-node-redesign.md](json-node-redesign.md) (issues [#149](https://github.com/ScottKirvan/ScooterUtils/issues/149)–[#151](https://github.com/ScottKirvan/ScooterUtils/issues/151))
plans a consistency redesign inside ScooterUtils. After the split, it would happen in the new
plugin instead, which also removes the reason for a second class name: the new plugin is
free to name its node set cleanly.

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
- Given C++ code calling `UJSONBlueprintLibrary` or `UFileIO`, when `<NewModule>` is added to
  its `Build.cs`, then it compiles with no other changes.
- Given each supported engine version (UE 5.5–5.8), the first criterion holds.

## Testing

There's no automated harness. The criteria are checked by hand on the maintainer's
workstation in `ScooterUtils_base` (see `CONTRIBUTING.md`, "Building from the command
line"), with a fixture Blueprint saved against the current version before the split.

## Open Questions

1. Name of the new plugin and module.
2. Its own repo, or alongside ScooterUtils in this one.
3. How to close the gap: dependency, startup notice, or both.
4. Whether the redesign (#149–#151) moves to the new plugin's repo.
5. What happens on save to a Blueprint whose moved nodes don't resolve (to be tested).
