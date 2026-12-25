// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtils.h"
#include "ISettingsModule.h"
#include "ScooterUtilsSettings.h"
#include "ISettingsSection.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsBookmarks.h"
#include "ScooterUtilsCopyToProjectMenu.h"
#include "ScooterUtilsCloseEditors.h"
#include "ScooterUtilsCompileAndSave.h"
#include "ScooterUtilsDocsLink.h"
#include "ScooterUtilsFavoriteProjects.h"
#include "ScooterUtilsOpenFolders.h"
#include "ScooterUtilsRestartOptions.h"
#include "ScooterUtilsRunScript.h"
#include "ScooterUtilsStartupCommands.h"
#include "ScooterUtilsSettingsTransferMenu.h"
#include "ScooterUtilsViewportOverrides.h"
#include "ScooterUtilsStyle.h"
#include "ScooterUtilsSettingsCustomization.h"
#include "PropertyEditorModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Editor/UnrealEdEngine.h"
#include "UnrealEdGlobals.h"

#define LOCTEXT_NAMESPACE "FScooterUtilsModule"

void FScooterUtilsModule::AddModuleListeners()
{
	ModuleListeners.Add(MakeShareable(new ScooterUtilsMenu));
	ModuleListeners.Add(MakeShareable(new FScooterUtilsCopyToProjectMenu));
	ModuleListeners.Add(MakeShareable(new FScooterUtilsBookmarksMenu));
	ModuleListeners.Add(MakeShared<FScooterUtilsOpenFolders>());
	ModuleListeners.Add(MakeShared<FScooterUtilsRestartOptions>());
	ModuleListeners.Add(MakeShared<FScooterUtilsCompileAndSave>());
	ModuleListeners.Add(MakeShared<FScooterUtilsFavoriteProjects>());
	ModuleListeners.Add(MakeShared<FScooterUtilsRunScript>());
	ModuleListeners.Add(MakeShared<FScooterUtilsCloseEditors>());
	ModuleListeners.Add(MakeShared<FScooterUtilsDocsLink>());
	ModuleListeners.Add(MakeShareable(new FScooterUtilsStartupCommands));
	ModuleListeners.Add(MakeShareable(new FScooterUtilsSettingsTransferMenu));
	ModuleListeners.Add(MakeShareable(new FScooterUtilsViewportOverridesListener));
}

void FScooterUtilsModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	MyHandle = FCoreDelegates::OnEndFrame.AddRaw(this, &FScooterUtilsModule::EditorIsFullyLoaded);

	if (FSlateApplication::IsInitialized())
	{
		FScooterUtilsStyle::Initialize();

		FPropertyEditorModule &PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.RegisterCustomClassLayout(
			UScooterUtilsSettings::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FScooterUtilsSettingsCustomization::MakeInstance));
	}

	ISettingsModule *SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings");

	if (SettingsModule != nullptr)
	{
		TSharedPtr<ISettingsSection> SettingsSection =
			SettingsModule->RegisterSettings("Editor", "Plugins", SettingsSectionName, // Editor Preferences->Plugins->Scooter Utilities...
											 FText::FromString("Scooter Utilities"),
											 FText::FromString("Persistent settings for Unreal Editor"),
											 GetMutableDefault<UScooterUtilsSettings>());

		if (SettingsSection.IsValid())
		{
			GetMutableDefault<UScooterUtilsSettings>()->LoadConfig();
			GetMutableDefault<UScooterUtilsSettings>()->UpdateApplicationScale();
			GetMutableDefault<UScooterUtilsSettings>()->UpdateMaxFPS();
			// GetMutableDefault<UScooterUtilsSettings>()->UpdateShowFPS();

			SettingsSection->OnModified().BindLambda(
				[]()
				{
					GetMutableDefault<UScooterUtilsSettings>()->SaveConfig();
					return true;
				});
		}
	}

	if (!IsRunningCommandlet())
	{
		AddModuleListeners();
		for (int32 i = 0; i < ModuleListeners.Num(); ++i)
		{
			ModuleListeners[i]->OnStartupModule();
		}
	}
	/* for future reference when I get to working on plugin management -
	   from: PluginBrowserModule.cpp

	// Find all the plugins that are installed
	for(const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetDiscoveredPlugins())
	{
		if(Plugin->GetDescriptor().bInstalled)
		{
			InstalledPlugins.Add(Plugin->GetName());
		}
	}
	*/
}

void FScooterUtilsModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	FScooterUtilsStyle::Shutdown();

	if (FPropertyEditorModule *PropertyModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
	{
		PropertyModule->UnregisterCustomClassLayout(UScooterUtilsSettings::StaticClass()->GetFName());
	}

	ISettingsModule *SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings");

	if (SettingsModule != nullptr)
	{
		SettingsModule->UnregisterSettings("Editor", "Plugins", SettingsSectionName);
	}
}

void FScooterUtilsModule::EditorIsFullyLoaded() const
{
	if (GEngine && GUnrealEd)
	{
		FCoreDelegates::OnEndFrame.Remove(MyHandle);
		if (GetMutableDefault<UScooterUtilsSettings>()->GetShowViewportFPS())
		{
			ShowViewportFPS();
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("FPS in Viewport: GEngine or GUnrealEd is still do not exist for whatever reason..."));
	}
}
void FScooterUtilsModule::ShowViewportFPS()
{
	const FString FPS = "FPS";
	GEngine->ExecEngineStat(GUnrealEd->GetWorld(), GUnrealEd->GetWorld()->GetGameViewport(), *FPS);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FScooterUtilsModule, ScooterUtils)
