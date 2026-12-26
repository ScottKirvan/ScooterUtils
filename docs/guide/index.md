# Scooter Utilities Overview

An overview of Scooter Utilities, a collection of quality-of-life editor tools and Blueprint nodes for Unreal Engine.

**Scooter Utilities** is an Unreal Engine plugin that bundles essential quality-of-life tools for artists and developers. Restart the editor or switch projects from a menu, copy Engine assets into your project, and carry your favorite editor settings into every project.

Think of it as a Swiss Army Knife of tools that make Unreal Engine a bit quicker to use, especially if you're creating and maintaining several projects. If there's something you find yourself turning on or resetting every time you open a project, it might be a good candidate for Scooter Utilities, so feel free to [make a suggestion](https://github.com/ScottKirvan/ScooterUtils/issues/new?labels=enhancement&title=%5BFEATURE+REQUEST%5D).

## Features

Most tools are in the **Scooter Utils** menu, under **File** in every editor window and in a [toolbar dropdown](./editor-menus#toolbar-dropdown) in the Level Editor. The **Content Browser** tools are in its right-click menus. Your settings apply to every project you open with the same engine version.

### Restarting and Switching Projects

* [Restart the editor](./editor-menus#restart-editor) from the menu or with a hotkey (default: **Ctrl + Shift + Alt + R**), with no hunting for your `.uproject` file.
* [Restart with different launch options](./editor-menus#restart-with-options), such as a log window or another graphics API.
* Reopen the editor in one of your [favorite projects](./editor-menus#favorite-projects).

### Settings That Follow You Into Every Project

* Set the [application scale](./editor-preferences#application-scale), [maximum FPS](./editor-preferences#max-fps), and [viewport FPS display](./editor-preferences#show-viewport-fps) once, and keep them across restarts.
* Carry your [viewport defaults](./editor-preferences#viewport-defaults-1), such as camera speed and realtime, into every project.
* Run your own [console commands](./editor-preferences#startup-console-commands) each time the editor starts.
* [Export and import](./editor-preferences#export-and-import) your settings to move them to another machine or engine version.

### Working with Assets

* [Compile and save a Blueprint](./editor-menus#compile-and-save-blueprint) with one hotkey (default: **Ctrl + Shift + Alt + F7**).
* [Copy Engine and plugin assets](./editor-menus#copy-to-project) into your project, with or without their dependencies.
* [Bookmark Content Browser folders](./editor-menus#content-browser-bookmarks) in every project.
* Close all asset editors at once.

### Shortcuts

* Open your [project folder](./editor-menus#show-project-in-explorer), [other common folders](./editor-menus#open-folder), or the log file with one click.
* [Run your own scripts](./editor-menus#run-script) from the menu.

### Blueprint Nodes

* Use [Blueprint nodes](./blueprint-nodes/) for config access, debug logging, Blueprint reflection, and placeholder text.

## Supported Engine Versions

Scooter Utilities supports **Unreal Engine 5.4 through 5.9** on Windows, macOS, and Linux. The Blueprint node library also runs on Android.

## Getting Started

<div class="card-grid">
  <a class="card" href="./installing.html">
    <strong>Installing and Enabling</strong>
    <span>Install Scooter Utilities and enable it in your project.</span>
  </a>
  <a class="card" href="./editor-menus.html">
    <strong>Menus and Toolbar</strong>
    <span>Restart, switch projects, copy assets, run scripts, and more.</span>
  </a>
  <a class="card" href="./editor-preferences.html">
    <strong>Editor Preferences</strong>
    <span>Settings that persist across restarts and projects.</span>
  </a>
  <a class="card" href="./blueprint-nodes/">
    <strong>Blueprint Nodes</strong>
    <span>Config, logging, reflection, and Lorem Ipsum nodes.</span>
  </a>
  <a class="card" href="./cpp/">
    <strong>C++ Reference</strong>
    <span>Call the runtime library from your own C++ modules.</span>
  </a>
</div>

## Contributing

Got a cool tool or feature idea? Found a bug? Want to help with documentation? Contributions are welcome.

You don't need to know GitHub to help. Just follow these links:

* [Report a bug](https://github.com/ScottKirvan/ScooterUtils/issues/new?labels=bug&title=%5BBUG%5D)
* [Request a feature](https://github.com/ScottKirvan/ScooterUtils/issues/new?labels=enhancement&title=%5BFEATURE+REQUEST%5D)

If you'd like to contribute code or documentation directly, check the [issues](https://github.com/ScottKirvan/ScooterUtils/issues) page for something to tackle, [grab a fork](https://github.com/ScottKirvan/ScooterUtils/fork), and submit a [pull request](https://github.com/ScottKirvan/ScooterUtils/pulls). See the [repository README](https://github.com/ScottKirvan/ScooterUtils#readme) for developer details.

To show your support, star the [GitHub repository](https://github.com/ScottKirvan/ScooterUtils) or sponsor development through [Ko-fi](https://ko-fi.com/ScottKirvan) or [GitHub Sponsors](https://github.com/sponsors/ScottKirvan).

## Support and Contact

* Find me on the [Unreal Slackers](https://discord.gg/unreal-slackers) Discord as **@Fragmanget_**. Tons of other Unreal programmers hang out there too.
* You can also reach me on my personal [Discord server](https://discord.gg/TN6XJSNK5Y) (**@cptvideo**), via [LinkedIn](https://www.linkedin.com/in/scottkirvan/), or by [email](mailto:ScooterUtils@skvfx.com).

## Credits

**Copyright © 2020-2026** [Scott Kirvan](https://github.com/ScottKirvan). Scooter Utilities is licensed under the [BSD 3-Clause License](https://github.com/ScottKirvan/ScooterUtils/blob/main/LICENSE.md).

See the [CHANGELOG](https://github.com/ScottKirvan/ScooterUtils/blob/main/notes/CHANGELOG.md) for release history.
