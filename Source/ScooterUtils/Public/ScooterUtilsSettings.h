// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "Engine/EngineTypes.h"
#include "ScooterUtilsLaunchOption.h"
#include "ScooterUtilsScript.h"
#include "ScooterUtilsSettings.generated.h"

UCLASS(config = EditorSettings)
class UScooterUtilsSettings : public UObject
{
public:
	GENERATED_UCLASS_BODY()

	virtual void PostInitProperties() override;

	void SetApplicationScale(float f);
	float GetApplicationScale();
	void UpdateApplicationScale();
	void SetMaxFPS(int f);
	int GetMaxFPS();
	void UpdateMaxFPS();
	void SetShowViewportFPS(bool f);
	bool GetShowViewportFPS();
	void UpdateViewportFPS();

	/** Moves a setting saved under an old name to its new one. Returns whether there was an old one. A value already saved under the new name wins. */
	static bool RenameConfigKey(const FString& Filename, const FString& Section, const FString& OldKey, const FString& NewKey);

private:
	void UpdatePluginEnabledByDefault(bool bEnabled);

protected:
	// UObject overrides

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif // WITH_EDITOR

public:
	UPROPERTY(config)
	bool bOverrideUEApplicationScale;
	/**
	 * Controls the scale of text and widgets in the editor, giving you the ability
	 * to work with more comfortable default sizes.  This setting persists system-wide
	 * between editing sessions and all projects launched under the same version of Unreal.
	 *
	 * NOTE: Disabling this setting will default back to the system default scale, you may
	 * need to restart the editor to get the system to recognize the settings in Editor Preferences.
	 *
	 * C:\Users\<username>\AppData\Local\UnrealEngine\<EngineVersion>\Saved\Config\WindowsEditor\EditorSettings.ini
	 *
	 * [/Script/ScooterUtils.ScooterUtilsSettings]
	 * ApplicationScale=0.800000
	 */
	UPROPERTY(EditAnywhere, config, Category = "Screen Real Estate", meta = (EditCondition = "bOverrideUEApplicationScale", DisplayName = "Application Scale", ClampMin = 0.5, ClampMax = 3.0))
	float ApplicationScale;

	/**
	 * Controls whether or not, by default, the FPS is shown in the editor viewport.
	 *
	 * C:\Users\<username>\AppData\Local\UnrealEngine\<EngineVersion>\Saved\Config\WindowsEditor\EditorSettings.ini
	 *
	 * [/Script/ScooterUtils.ScooterUtilsSettings]
	 * bShowViewportFPS=True
	 */
	UPROPERTY(EditAnywhere, config, Category = "FPS", meta = (DisplayName = "Show Viewport FPS"))
	bool bShowViewportFPS;

	/**
	 * Controls the Maximum FPS the system can run at.  By default, when you start up, this is set
	 * to 60 or 120 fps.  By running with this unclamped, you can spot performance impacts early on.
	 *  In the system, you can set this in the console by typing "t.MaxFPS #".  By default, the value is
	 * set to 0, which leaves the decision up to the system.
	 *
	 * C:\Users\<username>\AppData\Local\UnrealEngine\<EngineVersion>\Saved\Config\WindowsEditor\EditorSettings.ini
	 *
	 * [/Script/ScooterUtils.ScooterUtilsSettings]
	 * MaxFPS=1000
	 */
	UPROPERTY(EditAnywhere, config, Category = "FPS", meta = (DisplayName = "Max FPS (Console default:  t.MaxFPS 0)"))
	int MaxFPS;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverridePreviewSelectedCameras = false;

	/** Show a preview in the viewport when a camera is selected. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverridePreviewSelectedCameras", DisplayName = "Preview Selected Cameras"))
	bool bPreviewSelectedCameras = true;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverrideArcballRotate = false;

	/** Allow arcball rotation with the rotate gizmo. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverrideArcballRotate", DisplayName = "Enable Arcball Rotate"))
	bool bEnableArcballRotate = false;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverrideScreenRotate = false;

	/** Allow screen-space rotation with the rotate gizmo. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverrideScreenRotate", DisplayName = "Enable Screen Rotate"))
	bool bEnableScreenRotate = false;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverrideViewportRealtime = false;

	/** Whether perspective level viewports open in realtime mode. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverrideViewportRealtime", DisplayName = "Realtime"))
	bool bViewportRealtime = true;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverrideCameraSpeed = false;

	/** Speed of the level viewport camera. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverrideCameraSpeed", DisplayName = "Camera Speed", ClampMin = 0.033, ClampMax = 10000.0, UIMax = 32.0))
	float CameraSpeed = 1.0f;

	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (InlineEditConditionToggle))
	bool bOverrideCameraAspectRatioBars = false;

	/** Letterbox level viewports while you look through a camera with a constrained aspect ratio. Enable the checkbox to use this in every project instead of the project's own setting. */
	UPROPERTY(EditAnywhere, config, Category = "Viewport Defaults", meta = (EditCondition = "bOverrideCameraAspectRatioBars", DisplayName = "Camera Aspect Ratio Bars"))
	bool bShowCameraAspectRatioBars = true;

	/**
	 * Console commands to run once each time the editor starts, in order. Listed stats always end up on.
	 * Start the editor with -NoScooterStartupCommands to skip them for one session.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Startup", meta = (DisplayName = "Startup Console Commands", ScooterUtilsConfirmImport))
	TArray<FString> StartupConsoleCommands;

	/**
	 * Enable hotkey for restarting the editor.
	 * When enabled, you can press the configured hotkey to quickly restart the editor.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Hotkeys", meta = (DisplayName = "Enable Restart Editor Hotkey"))
	bool bEnableRestartEditorHotkey;

	/**
	 * Hotkey to restart the editor.
	 * Default: Ctrl+Shift+Alt+R
	 */
	UPROPERTY(EditAnywhere, config, Category = "Hotkeys", meta = (EditCondition = "bEnableRestartEditorHotkey", DisplayName = "Restart Editor Hotkey"))
	FInputChord RestartEditorHotkey;

	/**
	 * Enable hotkey for compiling and saving the Blueprint you're editing.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Hotkeys", meta = (DisplayName = "Enable Compile and Save Hotkey"))
	bool bEnableCompileAndSaveHotkey;

	/**
	 * Hotkey to compile the Blueprint you're editing, and save it if it compiles.
	 * Default: Ctrl+Shift+Alt+F7
	 */
	UPROPERTY(EditAnywhere, config, Category = "Hotkeys", meta = (EditCondition = "bEnableCompileAndSaveHotkey", DisplayName = "Compile and Save Hotkey"))
	FInputChord CompileAndSaveHotkey;

	/**
	 * Launch options you use often, shown in Scooter Utils > Restart with Options.
	 * They are added to the options the editor is already running with.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Restart", meta = (DisplayName = "Favorite Launch Options", TitleProperty = "Name", ScooterUtilsConfirmImport))
	TArray<FScooterUtilsLaunchOption> FavoriteLaunchOptions;

	/**
	 * Projects shown in Scooter Utils > Favorite Projects.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Projects", meta = (DisplayName = "Favorite Projects", FilePathFilter = "Unreal project (*.uproject)|*.uproject"))
	TArray<FFilePath> FavoriteProjects;

	/**
	 * Scripts shown in Scooter Utils > Run Script. They only run when you select them there.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Scripts", meta = (DisplayName = "Scripts", TitleProperty = "Name", ScooterUtilsConfirmImport))
	TArray<FScooterUtilsScript> Scripts;

	/**
	 * Show the Scooter Utils toolbar button in the Level Editor.
	 * When enabled, a dropdown button will appear in the Play toolbar providing quick access to plugin tools.
	 */
	UPROPERTY(EditAnywhere, config, Category = "UI", meta = (DisplayName = "Show Toolbar Button"))
	bool bShowToolbarButton;

	/**
	 * Content Browser folders, such as /Engine/BasicShapes, listed in the Scooter Utils menu of every project.
	 * To add a folder, right-click it in the Content Browser and choose Add Global Bookmark.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Content Browser", meta = (DisplayName = "Global Bookmarks"))
	TArray<FString> ContentBrowserBookmarks;

	/**
	 * Controls whether this plugin is enabled by default for new projects.
	 * When true, the plugin will be automatically enabled in all new projects without requiring manual activation.
	 * When false, you'll need to enable the plugin manually in each project's plugin settings.
	 *
	 * NOTE: Changes to this setting are applied immediately to the .uplugin file.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Plugin Settings", meta = (DisplayName = "Enable Plugin By Default For New Projects", ScooterUtilsNoTransfer))
	bool bPluginEnabledByDefault;

	UPROPERTY(VisibleAnywhere, Category = "About Scooter Utilities", meta = (DisplayName = "Version"))
	FString ScooterUtilsVersion = "v11.0.0";
	UPROPERTY(VisibleAnywhere, Category = "About Scooter Utilities", meta = (DisplayName = "Copyright"))
	FString ScooterUtilsCopyright = "Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved";

	// UPROPERTY(VisibleAnywhere, config, Category = "About", meta = (DisplayName = "Scooter Utilities Version"))
	// FString ScooterUtilsVersion = "1.0.0";

	/**
	 * Returns an event delegate that is executed when a setting has changed.
	 *
	 * @return The delegate.
	 */
	DECLARE_EVENT_OneParam(UEditorStyleSettings, FSettingChangedEvent, FName /*PropertyName*/);
	FSettingChangedEvent& OnSettingChanged() { return SettingChangedEvent; }

	// Holds an event delegate that is executed when a setting has changed.
	FSettingChangedEvent SettingChangedEvent;
};