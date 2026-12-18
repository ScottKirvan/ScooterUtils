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
- **Runtime Blueprint library**: JSON, File IO, Global Config, Debug Print, Blueprint
  Reflection, Lorem Ipsum.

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

## Focus: Moving Features Out

### JSON nodes to their own plugin

Move the JSON Blueprint nodes into a new plugin without breaking existing projects, using
Core Redirects. See [specs/json-plugin-split.md](specs/json-plugin-split.md). The
consistency redesign ([specs/json-node-redesign.md](specs/json-node-redesign.md), issues
[#149](https://github.com/ScottKirvan/ScooterUtils/issues/149)–[#151](https://github.com/ScottKirvan/ScooterUtils/issues/151))
would then happen in the new plugin.

### Screencast keys to StageHand

Screencast keys for presentations ([#23](https://github.com/ScottKirvan/ScooterUtils/issues/23))
is StageHand's Live Key Overlay; StageHand is the home for presenter tools.

## Relationship to StageHand

UI scaling exists in both plugins. ScooterUtils sets the persistent everyday state;
StageHand profiles switch away from it temporarily and restore it on exit. To work out:
behavior when both are installed, e.g. ScooterUtils re-applying its scale while a StageHand
profile is active.

## Distribution

A clear pitch, "make Unreal remember your preferences", could justify a free Fab listing
that builds attention ahead of StageHand and Cambriana. The `.uplugin` `FabURL` is currently
a placeholder (`TODO TODO TODO TODO`).
