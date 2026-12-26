// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsViewportOverrides.h"
#include "ScooterUtilsSettings.h"
#include "Editor.h"
#include "LevelEditorViewport.h"
#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"
#include "Settings/LevelEditorViewportSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	float GetCameraSpeed(const ULevelEditorViewportSettings& Settings)
	{
#if UE_VERSION_OLDER_THAN(5, 7, 0)
		constexpr float Steps[] = {0.033f, 0.1f, 0.33f, 1.0f, 3.0f, 8.0f, 16.0f, 32.0f};
		return Steps[Settings.CameraSpeed - 1] * Settings.CameraSpeedScalar;
#else
		return Settings.CameraSpeedSettings.GetCurrentSpeed();
#endif
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsViewportOverridesProjectTest, "ScooterUtils.ViewportOverrides.ProjectSettings",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsViewportOverridesProjectTest::RunTest(const FString& Parameters)
{
	// A separate object, so the project's real viewport settings are never touched.
	ULevelEditorViewportSettings* Project = NewObject<ULevelEditorViewportSettings>();
	TArray<FName> Notified;
	Project->OnSettingChanged().AddLambda([&Notified](FName PropertyName)
										  { Notified.Add(PropertyName); });

	for (const bool bValue : {true, false})
	{
		Project->bPreviewSelectedCameras = bValue;
		Project->bAllowArcballRotate = bValue;
		Project->bAllowScreenRotate = bValue;
		const float SpeedBefore = GetCameraSpeed(*Project);
		Notified.Empty();

		FScooterUtilsViewportOverrides().ApplyTo(*Project);
		TestTrue("Without overrides, the project keeps its values", Project->bPreviewSelectedCameras == bValue && Project->bAllowArcballRotate == bValue && Project->bAllowScreenRotate == bValue);
		TestEqual("and its camera speed", GetCameraSpeed(*Project), SpeedBefore);
		TestEqual("and nothing is announced", Notified.Num(), 0);

		FScooterUtilsViewportOverrides Arcball;
		Arcball.ArcballRotate = !bValue;
		Arcball.ApplyTo(*Project);
		TestTrue("One override changes one setting", Project->bPreviewSelectedCameras == bValue && Project->bAllowArcballRotate != bValue && Project->bAllowScreenRotate == bValue);
		TestTrue("and announces it", Notified == TArray<FName>({"bAllowArcballRotate"}));

		Arcball.ApplyTo(*Project);
		TestEqual("Applying it again changes nothing", Notified.Num(), 1);

		FScooterUtilsViewportOverrides Rest;
		Rest.PreviewSelectedCameras = !bValue;
		Rest.ScreenRotate = !bValue;
		Rest.ApplyTo(*Project);
		TestTrue("The others apply too", Project->bPreviewSelectedCameras != bValue && Project->bAllowScreenRotate != bValue);
	}

	for (const float Speed : {0.05f, 0.33f, 1.0f, 2.5f, 32.0f, 100.0f})
	{
		FScooterUtilsViewportOverrides Overrides;
		Overrides.CameraSpeed = Speed;
		Overrides.ApplyTo(*Project);
		TestEqual(FString::Printf(TEXT("Camera speed %g"), Speed), GetCameraSpeed(*Project), Speed, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsViewportOverridesRealtimeTest, "ScooterUtils.ViewportOverrides.Realtime",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsViewportOverridesRealtimeTest::RunTest(const FString& Parameters)
{
	FLevelEditorViewportClient* Viewport = nullptr;
	for (FLevelEditorViewportClient* Client : GEditor->GetLevelViewportClients())
	{
		if (Client && Client->IsLevelEditorClient() && Client->IsPerspective())
		{
			Viewport = Client;
		}
	}
	if (!TestNotNull("A perspective level viewport is open", Viewport))
	{
		return false;
	}

	// The saved state is the viewport's own setting, without temporary overrides such as the editor being in the background.
	const auto IsRealtime = [Viewport]()
	{
		bool bRealtime = false;
		Viewport->SaveRealtimeStateToConfig(bRealtime);
		return bRealtime;
	};
	const bool bOriginal = IsRealtime();

	for (const bool bValue : {true, false})
	{
		Viewport->SetRealtime(!bValue);
		FScooterUtilsViewportOverrides().ApplyTo(*Viewport);
		TestEqual("Without an override, the viewport keeps its value", IsRealtime(), !bValue);

		FScooterUtilsViewportOverrides Overrides;
		Overrides.Realtime = bValue;
		Overrides.ApplyTo(*Viewport);
		TestEqual("With an override, it changes", IsRealtime(), bValue);
	}
	Viewport->SetRealtime(bOriginal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsViewportOverridesAspectRatioBarsTest, "ScooterUtils.ViewportOverrides.CameraAspectRatioBars",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsViewportOverridesAspectRatioBarsTest::RunTest(const FString& Parameters)
{
	FLevelEditorViewportClient Viewport(nullptr);
	for (const bool bValue : {true, false})
	{
		Viewport.SetGameView(false);
		Viewport.SetShowAspectRatioBarDisplay(!bValue);
		FScooterUtilsViewportOverrides().ApplyTo(Viewport);
		TestEqual("Without an override, the viewport keeps its value", Viewport.IsShowingAspectRatioBarDisplay(), !bValue);

		FScooterUtilsViewportOverrides Overrides;
		Overrides.CameraAspectRatioBars = bValue;
		Overrides.ApplyTo(Viewport);
		TestEqual("With an override, it changes", Viewport.IsShowingAspectRatioBarDisplay(), bValue);

		Viewport.SetGameView(true);
		TestEqual("It also applies in Game View", Viewport.IsShowingAspectRatioBarDisplay(), bValue);
		Viewport.SetGameView(false);
		TestEqual("and after leaving it", Viewport.IsShowingAspectRatioBarDisplay(), bValue);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsViewportOverridesOptInTest, "ScooterUtils.ViewportOverrides.OptIn",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsViewportOverridesOptInTest::RunTest(const FString& Parameters)
{
	UScooterUtilsSettings* Settings = GetMutableDefault<UScooterUtilsSettings>();
	const TGuardValue<bool> Preview(Settings->bOverridePreviewSelectedCameras, false);
	const TGuardValue<bool> Arcball(Settings->bOverrideArcballRotate, false);
	const TGuardValue<bool> Screen(Settings->bOverrideScreenRotate, false);
	const TGuardValue<bool> Realtime(Settings->bOverrideViewportRealtime, false);
	const TGuardValue<bool> Speed(Settings->bOverrideCameraSpeed, false);
	const TGuardValue<bool> Bars(Settings->bOverrideCameraAspectRatioBars, false);
	const TGuardValue<float> SpeedValue(Settings->CameraSpeed, 4.0f);

	FScooterUtilsViewportOverrides Overrides = FScooterUtilsViewportOverrides::FromSettings(*Settings);
	TestFalse("Nothing is overridden until it's switched on", Overrides.PreviewSelectedCameras.IsSet() || Overrides.ArcballRotate.IsSet() || Overrides.ScreenRotate.IsSet() || Overrides.Realtime.IsSet() || Overrides.CameraSpeed.IsSet() || Overrides.CameraAspectRatioBars.IsSet());

	Settings->bOverridePreviewSelectedCameras = Settings->bOverrideArcballRotate = Settings->bOverrideScreenRotate = Settings->bOverrideViewportRealtime = Settings->bOverrideCameraSpeed = Settings->bOverrideCameraAspectRatioBars = true;
	Overrides = FScooterUtilsViewportOverrides::FromSettings(*Settings);
	TestTrue("Preview", Overrides.PreviewSelectedCameras == TOptional<bool>(Settings->bPreviewSelectedCameras));
	TestTrue("Arcball", Overrides.ArcballRotate == TOptional<bool>(Settings->bEnableArcballRotate));
	TestTrue("Screen", Overrides.ScreenRotate == TOptional<bool>(Settings->bEnableScreenRotate));
	TestTrue("Realtime", Overrides.Realtime == TOptional<bool>(Settings->bViewportRealtime));
	TestTrue("Camera speed", Overrides.CameraSpeed == TOptional<float>(4.0f));
	TestTrue("Camera aspect ratio bars", Overrides.CameraAspectRatioBars == TOptional<bool>(Settings->bShowCameraAspectRatioBars));

	for (TFieldIterator<FProperty> It(Settings->GetClass()); It; ++It)
	{
		if (It->GetMetaData(TEXT("Category")) == TEXT("Viewport Defaults"))
		{
			TestTrue(FString::Printf(TEXT("Changing %s applies it"), *It->GetName()), FScooterUtilsViewportOverrides::IsOverrideProperty(It->GetFName()));
			TestTrue(FString::Printf(TEXT("%s is an override or needs one"), *It->GetName()), It->HasMetaData(TEXT("InlineEditConditionToggle")) || It->HasMetaData(TEXT("EditCondition")));
		}
	}
	return true;
}

#endif
