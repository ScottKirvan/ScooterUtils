// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsSettings.h"
#include "ScooterUtils.h"
#include "ScooterUtilsPluginDefault.h"
#include "ScooterUtilsStartupCommands.h"
#include "ScooterUtilsVersion.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/MessageDialog.h"

UScooterUtilsSettings::UScooterUtilsSettings(const FObjectInitializer &ObjectInitializer) : Super(ObjectInitializer)
{
	bOverrideUEApplicationScale = false;
	ApplicationScale = 1.0f;
	MaxFPS = 0;
	ShowViewportFPS = false;
	ScooterUtilsVersion = FString::Printf(TEXT("v%d.%d.%d"), SCOOTER_UTILS_VERSION_MAJOR, SCOOTER_UTILS_VERSION_MINOR, SCOOTER_UTILS_VERSION_PATCH);

	// Initialize hotkey settings
	bEnableRestartEditorHotkey = true;
	RestartEditorHotkey = FInputChord(EModifierKey::Control | EModifierKey::Shift | EModifierKey::Alt, EKeys::R);
	bEnableCompileAndSaveHotkey = true;
	CompileAndSaveHotkey = FInputChord(EModifierKey::Control | EModifierKey::Shift | EModifierKey::Alt, EKeys::F7);

	// Initialize UI settings
	bShowToolbarButton = true;
}

void UScooterUtilsSettings::PostInitProperties()
{
	Super::PostInitProperties();

	// The plugin's descriptor decides, not the saved value, which can be from another copy of the plugin.
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("ScooterUtils"));
	if (HasAnyFlags(RF_ClassDefaultObject) && Plugin.IsValid())
	{
		const bool bActualState = ScooterUtilsPluginDefault::Read(*Plugin);
		if (bPluginEnabledByDefault != bActualState)
		{
			bPluginEnabledByDefault = bActualState;
			SaveConfig();
		}
	}
}

void UScooterUtilsSettings::Init()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	UE_LOG(LogTemp, Warning, TEXT("We're unexpectedly in UScooterUtilsSettings::Init()"));
	// I don't think this method ever executes - this may be more for things that are instantiated like actors - hopefully this UObject is safe to use this way - it appears to get constructed early on
}

#if WITH_EDITOR

void UScooterUtilsSettings::PostEditChangeProperty(struct FPropertyChangedEvent &PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetMemberPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, ApplicationScale))
	{
		if (bOverrideUEApplicationScale)
		{
			FSlateApplication::Get().SetApplicationScale(ApplicationScale);
		}
		else
		{
			FSlateApplication::Get().SetApplicationScale(1.0f);
		}
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, MaxFPS))
	{
		GEngine->SetMaxFPS(MaxFPS);
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, ShowViewportFPS))
	{
		SetShowViewportFPS(ShowViewportFPS);
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bEnableRestartEditorHotkey) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, RestartEditorHotkey))
	{
		UE_LOG(LogTemp, Log, TEXT("ScooterUtils: Restart Editor hotkey settings updated."));
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bShowToolbarButton))
	{
		UE_LOG(LogTemp, Log, TEXT("ScooterUtils: Toolbar button visibility updated."));
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bPluginEnabledByDefault))
	{
		UpdatePluginEnabledByDefault(bPluginEnabledByDefault);
	}

	SaveConfig();

	SettingChangedEvent.Broadcast(PropertyName);
}

#endif // WITH_EDITOR

void UScooterUtilsSettings::SetApplicationScale(float f)
{
	ApplicationScale = f;
	UpdateApplicationScale();
}

void UScooterUtilsSettings::SetMaxFPS(int fps)
{
	MaxFPS = fps;
	UpdateMaxFPS();
}

void UScooterUtilsSettings::SetShowViewportFPS(bool show)
{
	ShowViewportFPS = show;
	UpdateViewportFPS();
}

float UScooterUtilsSettings::GetApplicationScale()
{
	return ApplicationScale;
}

int UScooterUtilsSettings::GetMaxFPS()
{
	return MaxFPS;
}

bool UScooterUtilsSettings::GetShowViewportFPS()
{
	return ShowViewportFPS;
}

void UScooterUtilsSettings::UpdateApplicationScale()
{
	if (bOverrideUEApplicationScale && FSlateApplication::IsInitialized() && ApplicationScale >= 0.5f && ApplicationScale <= 3.0f)
	{
		FSlateApplication::Get().SetApplicationScale(ApplicationScale);
	}
	// TODO - maybe put in a .ini file only flag that would let a power user use a scale outside this range by editing the ini directly
}

void UScooterUtilsSettings::UpdateMaxFPS()
{
	// UE_LOG(LogTemp, Log, TEXT("UpdateMaxFPS1:  %d"), MaxFPS);
	GEngine->SetMaxFPS(MaxFPS);
	MaxFPS = GEngine->GetMaxFPS();
}

void UScooterUtilsSettings::UpdateViewportFPS()
{
	if (FCommonViewportClient *Viewport = ScooterUtilsStartupCommands::GetTargetViewport())
	{
		ScooterUtilsStartupCommands::SetStatShown(ScooterUtilsStartupCommands::GetTargetWorld(), Viewport, TEXT("FPS"), ShowViewportFPS);
	}
}

void UScooterUtilsSettings::UpdatePluginEnabledByDefault(bool bEnabled)
{
	FText Error;
	if (!ScooterUtilsPluginDefault::Write(ScooterUtilsPluginDefault::GetDescriptorPath(), bEnabled, Error))
	{
		bPluginEnabledByDefault = !bEnabled;
		UE_LOG(LogScooterUtils, Error, TEXT("%s"), *Error.ToString());
		FMessageDialog::Open(EAppMsgType::Ok, Error);
	}
}
