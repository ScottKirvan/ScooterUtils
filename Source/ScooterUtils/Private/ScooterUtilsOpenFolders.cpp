// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsOpenFolders.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformOutputDevices.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "ScooterUtilsEditorUI.h"
#include "ScooterUtilsMenu.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsOpenFolders"

namespace
{
	const FName OpenFoldersOwner("ScooterUtilsOpenFolders");

	FString GetCrashReportsFolder()
	{
#if PLATFORM_MAC
		return FPaths::GameAgnosticSavedDir() / TEXT("Crashes");
#else
		return FPaths::ProjectSavedDir() / TEXT("Crashes");
#endif
	}

	void OpenFolder(FString Path)
	{
		if (!IFileManager::Get().DirectoryExists(*Path))
		{
			ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("FolderMissing", "This folder doesn't exist yet:\n{0}"), FText::FromString(Path)));
			return;
		}
		FPlatformProcess::ExploreFolder(*Path);
	}

	void OpenLogFile()
	{
		const FString LogFile = FScooterUtilsOpenFolders::GetLogFile();
		if (!IFileManager::Get().FileExists(*LogFile))
		{
			ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("LogFileMissing", "The editor isn't writing a log file at:\n{0}"), FText::FromString(LogFile)));
			return;
		}
		FPlatformProcess::LaunchFileInDefaultExternalApplication(*LogFile, nullptr, ELaunchVerb::Open);
	}

	void PopulateFolderMenu(UToolMenu* Menu)
	{
		FToolMenuSection& Section = Menu->AddSection("ScooterUtilsFolders");
		for (const FScooterUtilsFolder& Folder : FScooterUtilsOpenFolders::GetFolders())
		{
			Section.AddMenuEntry(
				Folder.Name,
				Folder.Label,
				FText::FromString(Folder.Path),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.FolderOpen"),
				FUIAction(FExecuteAction::CreateStatic(&OpenFolder, Folder.Path)));
		}
	}
}

TArray<FScooterUtilsFolder> FScooterUtilsOpenFolders::GetFolders()
{
	TArray<FScooterUtilsFolder> Folders = {
		{"OpenLogsFolder", LOCTEXT("LogsFolder", "Logs"), FPaths::ProjectLogDir()},
		{"OpenProjectConfigFolder", LOCTEXT("ProjectConfigFolder", "Project Config"), FPaths::ProjectConfigDir()},
		{"OpenSavedConfigFolder", LOCTEXT("SavedConfigFolder", "Saved Config"), FPaths::GeneratedConfigDir()},
		{"OpenCrashReportsFolder", LOCTEXT("CrashReportsFolder", "Crash Reports"), GetCrashReportsFolder()},
	};
	if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("ScooterUtils")))
	{
		Folders.Add({"OpenPluginFolder", LOCTEXT("PluginFolder", "ScooterUtils Plugin"), Plugin->GetBaseDir()});
	}
	Folders.Add({"OpenEngineFolder", LOCTEXT("EngineFolder", "Engine Install"), FPaths::RootDir()});

	for (FScooterUtilsFolder& Folder : Folders)
	{
		Folder.Path = FPaths::ConvertRelativePathToFull(Folder.Path);
	}
	return Folders;
}

FString FScooterUtilsOpenFolders::GetLogFile()
{
	return FPaths::ConvertRelativePathToFull(FPlatformOutputDevices::GetAbsoluteLogFilename());
}

void FScooterUtilsOpenFolders::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(OpenFoldersOwner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection& Section = Menu->AddSection("ScooterUtilsOpen", LOCTEXT("OpenSection", "Open"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddSubMenu(
		"OpenFolder",
		LOCTEXT("OpenFolder", "Open Folder"),
		LOCTEXT("OpenFolderTooltip", "Open a commonly used folder in your file browser"),
		FNewToolMenuDelegate::CreateStatic(&PopulateFolderMenu),
		false,
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.FolderOpen"));
	Section.AddMenuEntry(
		"OpenLogFile",
		LOCTEXT("OpenLogFile", "Open Log File"),
		LOCTEXT("OpenLogFileTooltip", "Open this session's log file in your default text editor"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"),
		FUIAction(FExecuteAction::CreateStatic(&OpenLogFile)));
}

void FScooterUtilsOpenFolders::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(OpenFoldersOwner);
}

#undef LOCTEXT_NAMESPACE
