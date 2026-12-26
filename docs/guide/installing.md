# Installing and Enabling Scooter Utilities

How to install Scooter Utilities and enable it in your Unreal Engine project.

> [!WARNING]
> Upgrading from 1.x? The JSON and File IO nodes moved to another plugin in 2.0. If your Blueprints use them, read [JSON and File IO Moved](./blueprint-nodes/json/) before you save those Blueprints.

## Installing a Release

Each release has a ready-built Windows package for every supported engine version.

1. Download the zip for your engine version, such as `ScooterUtils-UE5.8-Win64.zip`, from the [Releases](https://github.com/ScottKirvan/ScooterUtils/releases) page.

2. Close the editor. If you're upgrading, delete the old `Plugins/ScooterUtils` folder from your project.

3. Create a `Plugins/ScooterUtils` folder in your project folder, then extract the zip into it. `ScooterUtils.uplugin` should be directly inside that folder.

4. Open the project, then [check that the plugin is enabled](#enabling-the-plugin).

On macOS and Linux, or to build the plugin yourself, follow the source instructions in the [repository README](https://github.com/ScottKirvan/ScooterUtils#installation).

## Installing from Fab

> [!WARNING]
> Scooter Utilities isn't available on Fab yet. These steps describe the expected process once it's listed.

If you've gotten Scooter Utilities through Fab, downloading and installing is handled by fab.com and the Epic Games Launcher:

1. On fab.com, after purchase, click the **Download** link on the Scooter Utilities product listing.

2. A pop-up appears with a link to the Epic Games Launcher. Click the link to open the launcher.

3. In the launcher, scroll down to your **Fab Library**, find **Scooter Utilities**, and click **Install to Engine**.

4. If prompted, select the engine version you want the plugin installed to.

## Enabling the Plugin

1. In the **Main Menu**, go to **Edit** > **Plugins**.

2. Search for **Scooter Utilities**, then enable the checkbox next to it.

   ![The Plugins window with the Scooter Utilities checkbox enabled](/images/enable-plugin.png)

3. Click **Restart Now** when prompted to restart the editor.

> [!TIP]
> The plugin is enabled by default for new projects. You can change this with **Enable Plugin By Default For New Projects** in the [Editor Preferences](./editor-preferences#plugin-settings).
