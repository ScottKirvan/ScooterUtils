// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"
#include "Misc/Optional.h"

class FLevelEditorViewportClient;
class ULevelEditorViewportSettings;
class UScooterUtilsSettings;

/** The viewport settings the user carries into every project. An unset value leaves the project's own setting alone. */
struct FScooterUtilsViewportOverrides
{
	TOptional<bool> PreviewSelectedCameras;
	TOptional<bool> ArcballRotate;
	TOptional<bool> ScreenRotate;
	TOptional<bool> Realtime;
	TOptional<float> CameraSpeed;
	TOptional<bool> CameraAspectRatioBars;

	static FScooterUtilsViewportOverrides FromSettings(const UScooterUtilsSettings &Settings);
	static bool IsOverrideProperty(FName PropertyName);

	/** Applies everything the engine keeps in one place for the whole project. */
	void ApplyTo(ULevelEditorViewportSettings &ViewportSettings) const;

	/** Applies everything the engine keeps per viewport. */
	void ApplyTo(FLevelEditorViewportClient &Viewport) const;
};

/** Applies the overrides when the editor starts, when they change, and to viewports opened later. */
class FScooterUtilsViewportOverridesListener : public IScooterUtilsModuleListenerInterface, public TSharedFromThis<FScooterUtilsViewportOverridesListener>
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

private:
	void OnSettingChanged(FName PropertyName);
	void OnEndFrame();
	void OnViewportsChanged();

	/** Level viewports that already have the overrides. Only compared, never dereferenced. */
	TSet<const FLevelEditorViewportClient *> SeenViewports;
	bool bApplyToProject = true;
	bool bViewportsChanged = true;
	bool bWatchingViewports = false;
};
