// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsViewportOverrides.h"
#include "ScooterUtilsSettings.h"
#include "Editor.h"
#include "LevelEditorViewport.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersionComparison.h"
#include "Settings/LevelEditorViewportSettings.h"

namespace
{
	void SetCameraSpeed(ULevelEditorViewportSettings &ViewportSettings, float Speed)
	{
#if UE_VERSION_OLDER_THAN(5, 7, 0)
		// Before 5.7 the speed is one of eight steps times a scalar of at least 1.
		constexpr float Steps[] = {0.033f, 0.1f, 0.33f, 1.0f, 3.0f, 8.0f, 16.0f, 32.0f};
		int32 Step = 0;
		while (Step + 1 < UE_ARRAY_COUNT(Steps) && Steps[Step + 1] <= Speed)
		{
			++Step;
		}
		ViewportSettings.CameraSpeed = Step + 1;
		ViewportSettings.CameraSpeedScalar = FMath::Max(1.0f, Speed / Steps[Step]);
#else
		ViewportSettings.CameraSpeedSettings.SetCurrentSpeed(Speed);
#endif
	}
}

FScooterUtilsViewportOverrides FScooterUtilsViewportOverrides::FromSettings(const UScooterUtilsSettings &Settings)
{
	FScooterUtilsViewportOverrides Overrides;
	if (Settings.bOverridePreviewSelectedCameras)
	{
		Overrides.PreviewSelectedCameras = Settings.bPreviewSelectedCameras;
	}
	if (Settings.bOverrideArcballRotate)
	{
		Overrides.ArcballRotate = Settings.bEnableArcballRotate;
	}
	if (Settings.bOverrideScreenRotate)
	{
		Overrides.ScreenRotate = Settings.bEnableScreenRotate;
	}
	if (Settings.bOverrideViewportRealtime)
	{
		Overrides.Realtime = Settings.bViewportRealtime;
	}
	if (Settings.bOverrideCameraSpeed)
	{
		Overrides.CameraSpeed = Settings.CameraSpeed;
	}
	if (Settings.bOverrideCameraAspectRatioBars)
	{
		Overrides.CameraAspectRatioBars = Settings.bShowCameraAspectRatioBars;
	}
	return Overrides;
}

bool FScooterUtilsViewportOverrides::IsOverrideProperty(FName PropertyName)
{
	static const TSet<FName> Names = {
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverridePreviewSelectedCameras),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bPreviewSelectedCameras),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverrideArcballRotate),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bEnableArcballRotate),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverrideScreenRotate),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bEnableScreenRotate),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverrideViewportRealtime),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bViewportRealtime),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverrideCameraSpeed),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, CameraSpeed),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bOverrideCameraAspectRatioBars),
		GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bShowCameraAspectRatioBars)};
	return Names.Contains(PropertyName);
}

void FScooterUtilsViewportOverrides::ApplyTo(ULevelEditorViewportSettings &ViewportSettings) const
{
	// The level viewport and the 5.8 gizmo settings keep up through this event.
	const auto Notify = [&ViewportSettings](FName PropertyName)
	{
		ViewportSettings.OnSettingChanged().Broadcast(PropertyName);
	};

	if (PreviewSelectedCameras.IsSet() && ViewportSettings.bPreviewSelectedCameras != PreviewSelectedCameras.GetValue())
	{
		ViewportSettings.bPreviewSelectedCameras = PreviewSelectedCameras.GetValue();
		Notify(GET_MEMBER_NAME_CHECKED(ULevelEditorViewportSettings, bPreviewSelectedCameras));
	}
	if (ArcballRotate.IsSet() && ViewportSettings.bAllowArcballRotate != ArcballRotate.GetValue())
	{
		ViewportSettings.bAllowArcballRotate = ArcballRotate.GetValue();
		Notify(GET_MEMBER_NAME_CHECKED(ULevelEditorViewportSettings, bAllowArcballRotate));
	}
	if (ScreenRotate.IsSet() && ViewportSettings.bAllowScreenRotate != ScreenRotate.GetValue())
	{
		ViewportSettings.bAllowScreenRotate = ScreenRotate.GetValue();
		Notify(GET_MEMBER_NAME_CHECKED(ULevelEditorViewportSettings, bAllowScreenRotate));
	}
	if (CameraSpeed.IsSet())
	{
		SetCameraSpeed(ViewportSettings, CameraSpeed.GetValue());
	}
}

void FScooterUtilsViewportOverrides::ApplyTo(FLevelEditorViewportClient &Viewport) const
{
	if (Realtime.IsSet() && Viewport.IsPerspective())
	{
		Viewport.SetRealtime(Realtime.GetValue());
	}
	if (CameraAspectRatioBars.IsSet())
	{
		Viewport.SetShowAspectRatioBarDisplay(CameraAspectRatioBars.GetValue());
		// Entering or leaving Game View swaps these in.
		Viewport.LastEngineShowFlags.SetCameraAspectRatioBars(CameraAspectRatioBars.GetValue());
	}
}

void FScooterUtilsViewportOverridesListener::OnStartupModule()
{
	GetMutableDefault<UScooterUtilsSettings>()->OnSettingChanged().AddSP(this, &FScooterUtilsViewportOverridesListener::OnSettingChanged);
	FCoreDelegates::OnEndFrame.AddSP(this, &FScooterUtilsViewportOverridesListener::OnEndFrame);
}

void FScooterUtilsViewportOverridesListener::OnShutdownModule()
{
	GetMutableDefault<UScooterUtilsSettings>()->OnSettingChanged().RemoveAll(this);
	FCoreDelegates::OnEndFrame.RemoveAll(this);
	if (GEditor)
	{
		GEditor->OnLevelViewportClientListChanged().RemoveAll(this);
	}
}

void FScooterUtilsViewportOverridesListener::OnSettingChanged(FName PropertyName)
{
	if (FScooterUtilsViewportOverrides::IsOverrideProperty(PropertyName))
	{
		SeenViewports.Reset();
		bApplyToProject = true;
		bViewportsChanged = true;
	}
}

void FScooterUtilsViewportOverridesListener::OnViewportsChanged()
{
	bViewportsChanged = true;
}

// A viewport announces itself before it loads its own saved settings, so the overrides wait for the end of the frame.
void FScooterUtilsViewportOverridesListener::OnEndFrame()
{
	if (!GEditor)
	{
		return;
	}
	if (!bWatchingViewports)
	{
		GEditor->OnLevelViewportClientListChanged().AddSP(this, &FScooterUtilsViewportOverridesListener::OnViewportsChanged);
		bWatchingViewports = true;
	}
	if (!bApplyToProject && !bViewportsChanged)
	{
		return;
	}

	const FScooterUtilsViewportOverrides Overrides = FScooterUtilsViewportOverrides::FromSettings(*GetDefault<UScooterUtilsSettings>());
	if (bApplyToProject)
	{
		Overrides.ApplyTo(*GetMutableDefault<ULevelEditorViewportSettings>());
	}

	TSet<const FLevelEditorViewportClient *> OpenViewports;
	for (FLevelEditorViewportClient *Viewport : GEditor->GetLevelViewportClients())
	{
		// Camera previews are level viewport clients too, but without a level editor.
		if (Viewport && Viewport->IsLevelEditorClient())
		{
			OpenViewports.Add(Viewport);
			if (!SeenViewports.Contains(Viewport))
			{
				Overrides.ApplyTo(*Viewport);
			}
		}
	}
	SeenViewports = MoveTemp(OpenViewports);
	bApplyToProject = false;
	bViewportsChanged = false;
}
