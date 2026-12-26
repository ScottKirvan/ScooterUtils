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

UScooterUtilsSettings::UScooterUtilsSettings(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bOverrideUEApplicationScale = false;
	ApplicationScale = 1.0f;
	MaxFPS = 0;
	bShowViewportFPS = false;
	ScooterUtilsVersion = FString::Printf(TEXT("v%d.%d.%d"), SCOOTER_UTILS_VERSION_MAJOR, SCOOTER_UTILS_VERSION_MINOR, SCOOTER_UTILS_VERSION_PATCH);

	// Initialize hotkey settings
	bEnableRestartEditorHotkey = true;
	RestartEditorHotkey = FInputChord(EModifierKey::Control | EModifierKey::Shift | EModifierKey::Alt, EKeys::R);
	bEnableCompileAndSaveHotkey = true;
	CompileAndSaveHotkey = FInputChord(EModifierKey::Control | EModifierKey::Shift | EModifierKey::Alt, EKeys::F7);

	// Initialize UI settings
	bShowToolbarButton = true;
}

bool UScooterUtilsSettings::RenameConfigKey(const FString& Filename, const FString& Section, const FString& OldKey, const FString& NewKey)
{
	FString Value;
	if (!GConfig->GetString(*Section, *OldKey, Value, Filename))
	{
		return false;
	}

	FString NewValue;
	if (!GConfig->GetString(*Section, *NewKey, NewValue, Filename))
	{
		GConfig->SetString(*Section, *NewKey, *Value, Filename);
	}
	GConfig->RemoveKey(*Section, *OldKey, Filename);
	return true;
}

void UScooterUtilsSettings::PostInitProperties()
{
	Super::PostInitProperties();

	if (HasAnyFlags(RF_ClassDefaultObject) && RenameConfigKey(GEditorSettingsIni, GetClass()->GetPathName(), TEXT("ShowViewportFPS"), GET_MEMBER_NAME_STRING_CHECKED(UScooterUtilsSettings, bShowViewportFPS)))
	{
		LoadConfig();
		SaveConfig();
	}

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

#if WITH_EDITOR

void UScooterUtilsSettings::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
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

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bShowViewportFPS))
	{
		SetShowViewportFPS(bShowViewportFPS);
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
	bShowViewportFPS = show;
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
	return bShowViewportFPS;
}

void UScooterUtilsSettings::UpdateApplicationScale()
{
	if (bOverrideUEApplicationScale && FSlateApplication::IsInitialized() && ApplicationScale >= 0.5f && ApplicationScale <= 3.0f)
	{
		FSlateApplication::Get().SetApplicationScale(ApplicationScale);
	}
}

void UScooterUtilsSettings::UpdateMaxFPS()
{
	GEngine->SetMaxFPS(MaxFPS);
	MaxFPS = GEngine->GetMaxFPS();
}

void UScooterUtilsSettings::UpdateViewportFPS()
{
	if (FCommonViewportClient* Viewport = ScooterUtilsStartupCommands::GetTargetViewport())
	{
		ScooterUtilsStartupCommands::SetStatShown(ScooterUtilsStartupCommands::GetTargetWorld(), Viewport, TEXT("FPS"), bShowViewportFPS);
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
