# ScooterUtils — Product Roadmap

## Vision

Your editor, the same in every project, after every restart.

Unreal keeps much of what feels like personal preference per project, and console settings
such as `stat fps` or `t.MaxFPS` last only one session. That suits studios, which standardize
a project's setup through config in source control. It frustrates anyone who moves between
many projects — freelancers, tutorial makers, hobbyists, R&D — and wants one consistent
interface to work in. ScooterUtils is for them: daily-use editor consistency, plus the
Restart Editor command the engine doesn't expose.

Outside demand exists: Persistent FPS display ([#11](https://github.com/ScottKirvan/ScooterUtils/issues/11))
was requested by a user.

## What Exists Today

- **Persistent Editor Preferences**, global across projects for the same engine version:
  Application Scale (0.5–3.0), Show Viewport FPS, Max FPS, toolbar button visibility, and
  enabled-by-default for new projects.
- **Restart Editor**, from the menu or a configurable hotkey (default **Ctrl + Shift + Alt +
  R**), reopening the current project.
- **Show Project in Explorer** and the **About ScooterUtils** dialog.
- **Runtime Blueprint library**: Global Config, Debug Print, Blueprint Reflection, Lorem
  Ipsum. JSON and File IO are in [UE_ScooterJSON](https://github.com/ScottKirvan/UE_ScooterJSON).

## Engine Support

Targeting **UE 5.4 and later** on `main`; release builds cover 5.4–5.8. Older engines are
served by the frozen `UE-5.3-to-5.4`, `UE-5.1-to-5.2` and `All-Versions-Prior-to-5.1`
branches, which don't get new features. Extending `main` back to 5.3 (the likely version for
a project that locked its engine in late 2023) is worth trying later; it needs UE 5.3
installed for a test build.

Platforms: the README lists Windows, macOS and Linux, but release builds are Windows only.
macOS and Linux need building and testing before they're claimed.

## Persistent Interface

### Persistent console commands

A user-defined list of console commands run at every editor start, generalizing the FPS
settings to anything (`stat unit`, `r.ScreenPercentage`, ...).

### Carry engine preferences across projects

Choose engine Editor Preferences that should follow you into every project, and apply them
when a project opens. Which engine settings are stored per project versus per user needs
checking against the engine source (e.g. `EditorPerProjectUserSettings.ini`).

### Viewport defaults

- Realtime, camera speed, show flags, field of view.
- Letterbox settings ([#12](https://github.com/ScottKirvan/ScooterUtils/issues/12)).
- Show camera viewport when selected ([#13](https://github.com/ScottKirvan/ScooterUtils/issues/13)).
- Arcball and screen rotate ([#17](https://github.com/ScottKirvan/ScooterUtils/issues/17)).

### Global default editor layout

Apply a chosen layout in every project. Loading a layout rebuilds the editor UI
(`EditorReinit()`); see the layout findings in UE_StageHand `notes/dev/roadmap.md`.

### Settings that move with you

- Export and import ScooterUtils settings, e.g. between machines.
- Carry settings across engine versions. Today they're per engine version, so an engine
  upgrade starts from scratch.

## Daily-Use Editor Tools

- **Compile and save hotkey** for Blueprints ([#81](https://github.com/ScottKirvan/ScooterUtils/issues/81)).
- **Run Script**: a user-configured list of scripts triggered from the menu ([#82](https://github.com/ScottKirvan/ScooterUtils/issues/82)).
- **Toolbar link to the user docs** ([#73](https://github.com/ScottKirvan/ScooterUtils/issues/73)).
- **Text, Markdown and JSON assets** ([#77](https://github.com/ScottKirvan/ScooterUtils/issues/77), [#79](https://github.com/ScottKirvan/ScooterUtils/issues/79), [#78](https://github.com/ScottKirvan/ScooterUtils/issues/78)).

### Restart and session controls

Engine functionality with little or no UI, in the same spirit as Restart Editor (which calls
`FUnrealEdMisc::RestartEditor(false)` today). The first five have public UE 5.8 APIs:

- **Restart with options**: `FUnrealEdMisc::RestartEditor` takes an optional new command
  line. Relaunch with `-log`, on DX11, DX12 or Vulkan, without Live Coding, or from a
  user-defined list of favourite launch options. To check: whether the new command line
  replaces or extends the current one.
- **Quick project switch**: `FUnrealEdMisc::SwitchProject` reopens the editor in another
  project. A menu of favourite or recent projects makes it one click.
- **Restart with fresh preferences**: `FUnrealEdMisc::ForceDeletePreferences` resets editor
  preferences on the next restart. Needs a clear confirmation.
- **Restart without saving the layout**: `FUnrealEdMisc::AllowSavingLayoutOnClose(false)`.
- **Close all asset editors**: `UAssetEditorSubsystem::CloseAllAssetEditors`. To check:
  whether the engine already has a menu item for it.
- **Clean restart**: delete `Intermediate/`, `Saved/` or the project's derived data cache,
  then restart. Deletes files, so it needs careful confirmation and clear scoping.
- **Open common folders**: logs, config, crash dumps, the plugin folder and the engine
  install, alongside the existing Show Project in Explorer.
- **Open the current log file** in an external text editor.

### Available in every editor window

Restart Editor and the other ScooterUtils actions should work from asset editor windows
(Blueprint, material, Niagara, Sequencer, ...), not only the main editor.

Today ([ScooterUtilsMenu.cpp](../../Source/ScooterUtils/Private/ScooterUtilsMenu.cpp)):

- The menu entry is added to the Level Editor's File menu only, through the older
  `FExtender` system at the `FileProject` hook.
- The toolbar dropdown is on the Level Editor toolbar only (`UToolMenus`).
- The hotkey is registered on the Level Editor's command list (`GetGlobalLevelEditorActions`),
  so it likely fires only when the main window has focus. First check: open a Blueprint in its
  own window and press **Ctrl + Shift + Alt + R**.

Findings from the UE 5.8 source:

- **Menus**: the Level Editor menu (`LevelEditor.MainMenu`), standalone asset editor menus
  (`AssetEditor.<Editor>.MainMenu`, `SStandaloneAssetEditorToolkitHost.cpp`) and separate tab
  windows' menus all register with `MainFrame.MainMenu` as their parent. Extending that parent
  through `UToolMenus` should add the entries to every window's menu bar at once. To check: the
  name of its File submenu.
- **Hotkeys**: `IMainFrameModule::GetMainFrameCommandBindings()` is the command list the editor
  checks for any key press no window handled (`OnUnhandledKeyDownEvent`,
  `MainFrameActions.cpp`); it's how **Ctrl + Shift + W** opens Widget Reflector from anywhere.
  Registering ScooterUtils' commands there should make its hotkeys work in every window.
- **Toolbars**: asset editor toolbars share `AssetEditor.DefaultToolBar`, so the dropdown could
  go there too. Optional: toolbars are crowded, and the menu plus a hotkey may be enough.

Moving the menu entries from `FExtender` to `UToolMenus` on `MainFrame.MainMenu` also makes the
menu and toolbar code consistent, and every later menu item (restart options, quick project
switch, Copy to Project) then appears in all windows automatically. Verified by opening several
different editor windows.

## Content Browser

Navigation and asset create, rename and delete. Many of these need confirming against the
engine before they're treated as missing features; each "To check" says what.

### Copying engine and plugin content into the project

- **Copy to Project…**: a right-click action on Engine and plugin content that always copies,
  never moves, into a destination chosen in a dialog — no drag-and-drop, no copy/move prompt.
  The asset context menu is extensible through `UToolMenus`; duplicating is
  `UEditorAssetLibrary::DuplicateAsset`.
- **Copy with dependencies**: copying a material brings its textures and points the copy at
  the new copies, not the originals. To check: the engine's **Advanced Copy** does this; does
  it work on `/Engine` content in 5.4+? If so, ScooterUtils may only need to put it one click
  away.
- **Default drag-and-drop action**: e.g. always copy when dragging from Engine or plugin
  content. To check: whether plugins can change the Content Browser's drop behaviour.

### Navigation

- **Global bookmarks**: Content Browser folders such as `/Engine/BasicShapes` or
  `/Engine/EngineMaterials`, kept across every project. To check: whether the engine's
  favourites are stored per project.
- **Persistent view settings**: Show Engine Content, Show Plugin Content, thumbnail size and
  view mode, carried across projects. To check: where the engine stores them.
- **Quick asset finder**: one hotkey, type part of a name, jump to or open the asset.
  Overlaps with the command palette and could be the same feature.
- **Recent folders and assets**, like recent files.

### Bulk create, rename and delete

- **Batch rename**: prefix, suffix, find/replace or pattern.
- **Naming-convention prefixes** (`BP_`, `M_`, `T_`, ...) applied automatically, following
  common Unreal style guides.
- **Automatic redirector cleanup** after a move or rename, instead of a separate manual step.
- **Find unused assets** (nothing references them) and **find duplicates**, with safe bulk
  delete.
- **Personal asset templates**: "New from template" for things created often, such as a base
  Blueprint or a material setup.

### Edit source in…

A `.uasset` can't be opened externally, but imported assets (textures, meshes, audio) record
the source file they came from. Open that source in an external app (Photoshop, Blender, an
audio editor), then reimport on save — the real "open with" for Unreal assets. To check: the
engine's auto-reimport for watched folders, and whether an "edit source externally" action
already exists.

## Thinking Big

Taking "your editor, the same everywhere" all the way.

### Dotfiles for Unreal

Your whole editor setup as one readable text file, like VS Code's `settings.json`: scale,
persistent console commands, viewport defaults, layout, keybindings, startup behaviour.
Version it, share it, diff it, and apply it to a fresh install in seconds. Studios get a team
baseline with personal settings layered on top, which opens a studio market as well as
individual developers.

Keybindings belong in it too: import and export across projects and machines. To check: the
engine's own keyboard-shortcut export, which this may only need to fold in.

### The same on every machine and engine version

- **Sync**: point ScooterUtils at a synced folder (OneDrive, Dropbox, a git repo) and every
  machine shares one setup.
- **Engine-upgrade migration**: moving from one engine version to the next brings your setup
  with it, instead of starting from scratch.

These two and dotfiles are the headline pitch: "your editor setup, on every machine, project
and engine version." Whether anything comparable exists on Fab needs checking.

### Session restore

Per project, "pick up where I left off": the map, open assets, camera position, and content
browser folder and selection, restored after any restart or crash. Pairs with Restart
Editor and clean restart. The engine already restores open asset editors in some cases, so
the gap needs mapping first.

### Command palette

One hotkey, type to search, and run any editor command, ScooterUtils action, script or
favourite-project switch. Whether recent engine versions have something similar needs
checking.

### Editor doctor

Clean restart, cache sizes, log cleanup, checks for "why is my editor slow or odd", and a
reset that's safer than deleting folders by hand.

### Everything scriptable

Every ScooterUtils setting and action available from Blueprints and Python, building on
Global Config and Run Script ([#82](https://github.com/ScottKirvan/ScooterUtils/issues/82)),
so power users can automate their own setup.

## What Stays and What Moves

The test is who a feature serves. Tools for the developer working in the editor stay in
ScooterUtils; features that mainly run in a shipped game move.

| Feature | Serves | Outcome |
|---------|--------|---------|
| Global Config | The developer: User Global scope persists values across projects; editor-only | Stays, and becomes central: it's cross-project persistence for Blueprints and scripts, the scripting face of the persistent interface |
| Debug Print | The developer: timestamped logging | Stays |
| Blueprint Reflection | The developer: identifies the calling Blueprint | Stays, paired with Debug Print, which could fill its Context with the calling Blueprint automatically |
| Lorem Ipsum | The developer: placeholder text for UI mockups | Stays |
| JSON | The shipped game | Moved to [UE_ScooterJSON](https://github.com/ScottKirvan/UE_ScooterJSON) |
| File IO | Mostly the shipped game: text file load, save and append | Moved with JSON |

### JSON and File IO to a data plugin

Done: the JSON and File IO nodes are in UE_ScooterJSON, with Core Redirects so existing
Blueprints keep working. See [specs/json-plugin-split.md](specs/json-plugin-split.md). The JSON
consistency redesign ([specs/json-node-redesign.md](specs/json-node-redesign.md), issues
[#149](https://github.com/ScottKirvan/ScooterUtils/issues/149)–[#151](https://github.com/ScottKirvan/ScooterUtils/issues/151))
would happen in that plugin.

### Screencast keys to StageHand

Screencast keys for presentations ([#23](https://github.com/ScottKirvan/ScooterUtils/issues/23))
is StageHand's Live Key Overlay; StageHand is the home for presenter tools.

## Relationship to StageHand

UI scaling exists in both plugins. ScooterUtils sets the persistent everyday state;
StageHand profiles switch away from it temporarily and restore it on exit. To work out:
behavior when both are installed, e.g. ScooterUtils re-applying its scale while a StageHand
profile is active.

## Distribution

A clear pitch, "make Unreal remember your preferences" or "dotfiles for Unreal", could justify a free Fab listing
that builds attention ahead of StageHand and Cambriana. The `.uplugin` `FabURL` is currently
a placeholder (`TODO TODO TODO TODO`).

A first-run experience — showing new users what ScooterUtils does right after install —
matters for a Fab listing.
