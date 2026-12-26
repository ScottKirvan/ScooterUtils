# Scooter Utilities Menus and Toolbar

The menu items and toolbar button Scooter Utilities adds to the Unreal Editor.

Scooter Utilities adds a **Scooter Utils** section to the **File** menu of every editor window and a dropdown button to the Level Editor's Play toolbar.

> [!NOTE]
> Make sure you've [enabled the plugin](./installing#enabling-the-plugin) via **Edit** > **Plugins** before looking for these menu items.

The toolbar dropdown and **File** > **Scooter Utils** show the same menu, called the **Scooter Utils** menu on this page. The **File** menu version is available in every editor window.

## Menu and Toolbar Reference

| Name                         | Location                        | Description                                                                                 |
| ---------------------------- | ------------------------------- | ------------------------------------------------------------------------------------------- |
| **Restart Editor...**        | **File** menu, toolbar dropdown | Shuts down and restarts the editor, re-opening the current project.                         |
| **Show Project in Explorer** | **File** menu, toolbar dropdown | Opens your project folder (where the `.uproject` file lives) in your system's file browser. |
| **Open Folder**              | **Scooter Utils** menu          | Opens a [commonly used folder](#open-folder) in your system's file browser.                 |
| **Open Log File**            | **Scooter Utils** menu          | Opens this session's log file in your default text editor.                                  |
| **ScooterUtils Documentation** | **Scooter Utils** menu        | Opens this documentation in your browser.                                                   |
| **Restart with Options**     | **Scooter Utils** menu          | Restarts the editor with [different launch options](#restart-with-options).                 |
| **Compile and Save Blueprint** | **Scooter Utils** menu        | Compiles the Blueprint you're editing, and [saves it if it compiles](#compile-and-save-blueprint). |
| **Favorite Projects**        | **Scooter Utils** menu          | Reopens the editor in one of your [favorite projects](#favorite-projects).                  |
| **Run Script**               | **Scooter Utils** menu          | Runs one of [your own scripts](#run-script).                                                |
| **Close All Asset Editors**  | **Scooter Utils** menu          | Closes every open asset editor. Unsaved changes aren't lost; you can still save them.       |
| **Scooter Utils Settings...**       | **Scooter Utils** menu          | Opens the Scooter Utilities page in **Editor Preferences**.                                 |
| **Run Startup Console Commands** | **Scooter Utils** menu            | Runs your [startup console commands](./editor-preferences#startup-console-commands) now.    |
| **Export Settings...**       | **Scooter Utils** menu          | Saves your Scooter Utilities settings [to a file](./editor-preferences#export-and-import).  |
| **Import Settings...**       | **Scooter Utils** menu          | Loads Scooter Utilities settings [from a file](./editor-preferences#export-and-import).     |
| **About ScooterUtils...**    | **Scooter Utils** menu, **Editor Preferences** | Opens the [About dialog](#about-scooterutils).                                     |
| **Copy to Project...**       | **Content Browser** asset context menu | [Copies Engine or plugin assets](#copy-to-project) into your project.                |
| **Copy to Project with Dependencies...** | **Content Browser** asset context menu | Copies the assets and everything they use.                               |
| **Content Browser Bookmarks** | **Scooter Utils** menu | Opens a folder you [bookmarked](#content-browser-bookmarks), in any project.       |
| **Add Global Bookmark**      | **Content Browser** folder context menu | Adds the folder to your [bookmarks](#content-browser-bookmarks).                    |

## Toolbar Dropdown

The **Scooter Utils** dropdown button appears in the Level Editor's Play toolbar. It groups the plugin's actions in one place:

* **Actions**
  * **Restart Editor...**
  * **Show Project in Explorer**
* **Content Browser**
  * **Content Browser Bookmarks**
* **Open**
  * **Open Folder**
  * **Open Log File**
* **Session**
  * **Restart with Options**
  * **Favorite Projects**
* **Tools**
  * **Compile and Save Blueprint**
  * **Run Script**
  * **Close All Asset Editors**
* **Help**
  * **ScooterUtils Documentation**
* **Console**
  * **Run Startup Console Commands**
* **Export and Import**
  * **Export Settings...**
  * **Import Settings...**
* **Settings**
  * **Scooter Utils Settings...**
  * **About ScooterUtils...**

The toolbar button is shown by default. To hide it, go to **Edit** > **Editor Preferences** > **Plugins** > **Scooter Utilities** and disable **Show Toolbar Button** in the **UI** section.

## Restart Editor

**File** > **Restart Editor...** shuts down and restarts Unreal Engine, prompting you to save any unsaved changes before reloading your project. This is the same behavior you see when enabling or disabling a plugin.

**Hotkey:** **Ctrl + Shift + Alt + R**. You can change or disable the hotkey in the [Editor Preferences](./editor-preferences#hotkeys).

Restarting is handy when you're frequently testing code changes, clearing the undo stack, or refreshing the editor. It's also great when the editor starts feeling sluggish: hit **Restart Editor...** and you're back in action without going through the launcher or hunting for your `.uproject` file.

## Restart with Options

**Scooter Utils** > **Restart with Options** restarts the editor with a change to its command line. You're prompted to save any unsaved changes first, as with **Restart Editor...**.

| Name                    | Description                                                                                             |
| ----------------------- | ------------------------------------------------------------------------------------------------------- |
| **With Log Window**     | Adds `-log`, which opens a separate window showing the log.                                              |
| **On DirectX 11**, **On DirectX 12**, **On Vulkan** | Adds `-dx11`, `-dx12`, or `-vulkan`, replacing any graphics API and shader model options already in use. Windows only. |
| **Without Live Coding** | Adds `-LiveCoding=false`. Your Live Coding preference doesn't change. Windows only.                      |
| **Edit Favorites...**   | Opens Editor Preferences, where you can set up your own [launch options](./editor-preferences#restart).  |

The editor keeps all its other command line options. It also keeps the new option for later restarts, until you close the editor and open it normally. To undo an option sooner, open the menu again: it then offers items such as **Without Log Window** and **On the Project's Default RHI**.

## Show Project in Explorer

**File** > **Show Project in Explorer** opens your system's file browser (File Explorer on Windows, Finder on macOS) focused on your main project folder, the one that contains your `.uproject` file.

This is handy when you've opened a project from the Epic Games Launcher and need to know where it actually lives on disk. While you can **Right-click** assets in the **Content Browser** to open the content folder, this menu item takes you directly to the project root.

## Copy to Project

Copies assets from Engine or plugin content into your project's **Content** folder. The originals are never moved or changed, and an existing asset is never overwritten: if the name is taken, the copy gets a number, such as `Cube1`.

1. In the **Content Browser**, select one or more Engine or plugin assets.
2. **Right-click** the selection and choose one of the following:
   * **Copy to Project...** copies only the selected assets. The copies still use the original textures, materials, and other assets.
   * **Copy to Project with Dependencies...** also copies every Engine or plugin asset they use, and points the copies at each other. A copied material uses the copied textures.
3. Choose a folder under **Content** and click **OK**.
4. If dependencies add assets to your selection, a dialog shows how many assets will be copied in total, and to which folder. Click **OK** to copy them, or **Cancel** to copy nothing. With revision control on, the dialog also reminds you that the copies are saved immediately.

The **Content Browser** then shows the copies. Like the engine's **Duplicate**, the copies are unsaved until you save them, unless revision control is on, in which case they're saved right away.

All copies go directly into the folder you choose, so pick an empty one when copying dependencies. Assets that are already in your project and C++ classes are not copied.

If something can't be copied, or a copy still uses an original, a notification says so, with a link to the details in the **Message Log**.

> [!NOTE]
> Maps that keep their actors in separate files, such as World Partition maps, can only be copied without dependencies.

> [!TIP]
> Can't see Engine or plugin content? Turn on **Show Engine Content** and **Show Plugin Content** in the **Content Browser**'s **Settings** menu.

## Content Browser Bookmarks

The **Content Browser**'s own **Favorites** are saved per project. Bookmarks are kept in every project you open with the same engine version, which is handy for Engine and plugin folders such as `/Engine/BasicShapes`.

* To add a bookmark, **right-click** a folder in the **Content Browser** and choose **Add Global Bookmark**. To remove it, choose **Remove Global Bookmark** in the same place.
* To open one, choose it from **Content Browser Bookmarks** in the Scooter Utils menu.
* To reorder or edit them, choose **Content Browser Bookmarks** > **Manage Bookmarks...**.

Bookmarked folders that don't exist in the current project, such as those of a plugin that isn't enabled, are grayed out.

## Open Folder

**Scooter Utils** > **Open Folder** opens the folders you'd otherwise have to dig for:

| Name                    | Description                                                                          |
| ----------------------- | ------------------------------------------------------------------------------------ |
| **Logs**                | The project's log files.                                                             |
| **Project Config**      | The project's `Config` folder, with files such as `DefaultEngine.ini`.               |
| **Saved Config**        | The config files the editor writes for this project, under `Saved/Config`.           |
| **Crash Reports**       | Reports from editor crashes. This folder doesn't exist until the first crash.        |
| **ScooterUtils Plugin** | The folder this copy of Scooter Utilities is installed in.                           |
| **Engine Install**      | The root folder of the engine you're running.                                        |

Hover over an item to see the full path. To open the current log file itself, use **Scooter Utils** > **Open Log File**.

## Compile and Save Blueprint

**Scooter Utils** > **Compile and Save Blueprint** compiles the Blueprint you're editing, then saves it. If it doesn't compile, it isn't saved, and a notification tells you so.

**Hotkey:** **Ctrl + Shift + Alt + F7**. You can change or disable the hotkey in the [Editor Preferences](./editor-preferences#hotkeys).

The action is available while you're working in a Blueprint editor. For a Level Blueprint, it saves the level.

## Favorite Projects

**Scooter Utils** > **Favorite Projects** closes the current project and opens another one from your own list. The editor asks you to confirm, then prompts you to save any unsaved changes.

To set up the list, click **Edit Favorites...** and add `.uproject` files to **Favorite Projects** in the [Editor Preferences](./editor-preferences#projects).

A project that has been moved or deleted is shown as **(not found)** and can't be selected. If a project is set to open with a different engine version, the editor warns you before opening it.

> [!TIP]
> For projects you opened lately, use the engine's own **File** > **Recent Projects**.

## Run Script

**Scooter Utils** > **Run Script** runs a script from your own list, such as a build script. Scripts only run when you select them.

To set up the list, click **Edit Scripts...** and add entries to **Scripts** in the [Editor Preferences](./editor-preferences#scripts). The list is shared by all your projects, so script paths and arguments can use these placeholders:

| Placeholder     | Value                                       |
| --------------- | ------------------------------------------- |
| `{ProjectDir}`  | The current project's folder.               |
| `{ProjectFile}` | The full path of the `.uproject` file.      |
| `{ProjectName}` | The project's name.                         |
| `{EngineDir}`   | The `Engine` folder of the running engine.  |

Put quotes around a placeholder in the arguments if its value might contain spaces, for example `-project="{ProjectFile}"`.

Each script starts in its own folder. On Windows, `.bat`, `.cmd`, and `.ps1` scripts run in a console window that stays open so you can read the result. Any other file type opens in the application your system uses for it.

> [!NOTE]
> PowerShell scripts follow your system's execution policy, which may block them.

## About ScooterUtils

**About ScooterUtils...** opens a dialog with the plugin's version and links to help and support. Press **Escape** or click **Close** to dismiss it.

| Name                 | Description                                                              |
| -------------------- | ------------------------------------------------------------------------ |
| **Documentation**    | Opens this documentation.                                                |
| **Discord**          | Opens the Discord community, where you can get help.                     |
| **Report a problem** | Opens GitHub, where you can report a bug or suggest an idea.             |
| **Buy me a coffee**  | Opens the author's support page.                                         |

The icons at the bottom open **What's new** (the release notes), **Credits**, and the **GitHub** repository. The credits roll on their own; scroll, click, or press the **Down Arrow** to stop them.

You can open it from the **Scooter Utils** toolbar dropdown, or from the **About ScooterUtils...** button in **Edit** > **Editor Preferences** > **Plugins** > **Scooter Utilities** > **About Scooter Utilities**.

The line under the version shows the Git branch the plugin was built from, if it's known, and the build date and time (UTC).

> [!TIP]
> Reporting a problem? Click the version to copy it, along with your Unreal Engine and operating system versions, then paste it into your report.
