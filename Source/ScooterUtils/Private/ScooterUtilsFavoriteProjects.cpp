// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsFavoriteProjects.h"
#include "DesktopPlatformModule.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "ScooterUtilsCommandLine.h"
#include "ScooterUtilsEditorUI.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "ToolMenus.h"
#include "UnrealEdMisc.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsFavoriteProjects"

namespace
{
	const FName FavoriteProjectsOwner("ScooterUtilsFavoriteProjects");

	void SwitchToProject(FString ProjectFile)
	{
		if (!IFileManager::Get().FileExists(*ProjectFile))
		{
			ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("ProjectMissing", "This project no longer exists:\n{0}"), FText::FromString(ProjectFile)));
			return;
		}

		bool bConfirm = true;
		FString OtherEngine;
		if (FScooterUtilsFavoriteProjects::UsesOtherEngine(ProjectFile, OtherEngine))
		{
			const FText Message = FText::Format(
				LOCTEXT("OtherEngine", "{0} is set to open with a different Unreal Engine: {1}.\n\nAssets saved in this engine version may not open in that one. Open the project in this engine anyway?"),
				FText::FromString(FPaths::GetBaseFilename(ProjectFile)), FText::FromString(OtherEngine));
			if (FMessageDialog::Open(EAppMsgType::YesNo, EAppReturnType::No, Message) != EAppReturnType::Yes)
			{
				return;
			}
			bConfirm = false;
		}

		FUnrealEdMisc::Get().SwitchProject(ProjectFile, bConfirm, ScooterUtilsCommandLine::RemoveProjectAndMap(FCommandLine::Get(), FApp::GetProjectName()));
	}

	void PopulateProjectMenu(UToolMenu* Menu)
	{
		FToolMenuSection& Section = Menu->AddSection("ScooterUtilsFavoriteProjects", LOCTEXT("ProjectsSection", "Favorite Projects"));
		const FString CurrentProject = FPaths::IsProjectFilePathSet() ? FPaths::GetProjectFilePath() : FString();
		for (const FScooterUtilsProjectEntry& Entry : FScooterUtilsFavoriteProjects::GetEntries(GetDefault<UScooterUtilsSettings>()->FavoriteProjects, CurrentProject))
		{
			const bool bAvailable = Entry.State == EScooterUtilsProjectState::Available;
			Section.AddMenuEntry(
				Entry.Name,
				Entry.Label,
				FText::FromString(Entry.ProjectFile),
				FSlateIcon(),
				FUIAction(
					FExecuteAction::CreateStatic(&SwitchToProject, Entry.ProjectFile),
					FCanExecuteAction::CreateLambda([bAvailable]()
													{ return bAvailable; })));
		}

		// clang-format off
		Menu->AddSection("ScooterUtilsEditFavoriteProjects").AddMenuEntry(
			"EditFavoriteProjects",
			LOCTEXT("EditFavoriteProjects", "Edit Favorites..."),
			LOCTEXT("EditFavoriteProjectsTooltip", "Choose your favorite projects in Editor Preferences"),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"),
			FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsEditorUI::OpenSettings)));
		// clang-format on
	}
}

TArray<FScooterUtilsProjectEntry> FScooterUtilsFavoriteProjects::GetEntries(const TArray<FFilePath>& Projects, const FString& CurrentProjectFile)
{
	const FString Current = CurrentProjectFile.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(CurrentProjectFile);

	TArray<FScooterUtilsProjectEntry> Entries;
	for (int32 Index = 0; Index < Projects.Num(); ++Index)
	{
		const FString Path = Projects[Index].FilePath.TrimStartAndEnd();
		if (Path.IsEmpty())
		{
			continue;
		}

		FScooterUtilsProjectEntry Entry;
		Entry.Name = FName("FavoriteProject", Index + 1);
		Entry.ProjectFile = FPaths::ConvertRelativePathToFull(Path);
		const FText ProjectName = FText::FromString(FPaths::GetBaseFilename(Entry.ProjectFile));
		if (FPaths::GetExtension(Entry.ProjectFile) != TEXT("uproject") || !IFileManager::Get().FileExists(*Entry.ProjectFile))
		{
			Entry.State = EScooterUtilsProjectState::Missing;
			Entry.Label = FText::Format(LOCTEXT("MissingProject", "{0} (not found)"), ProjectName);
		}
		else if (FPaths::IsSamePath(Entry.ProjectFile, Current))
		{
			Entry.State = EScooterUtilsProjectState::Current;
			Entry.Label = FText::Format(LOCTEXT("CurrentProject", "{0} (current)"), ProjectName);
		}
		else
		{
			Entry.State = EScooterUtilsProjectState::Available;
			Entry.Label = ProjectName;
		}
		Entries.Add(MoveTemp(Entry));
	}
	return Entries;
}

bool FScooterUtilsFavoriteProjects::UsesOtherEngine(const FString& ProjectFile, FString& OutEngine)
{
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	FString Identifier;
	if (!DesktopPlatform || !DesktopPlatform->GetEngineIdentifierForProject(ProjectFile, Identifier) || Identifier.IsEmpty())
	{
		return false;
	}
	if (Identifier == DesktopPlatform->GetCurrentEngineIdentifier())
	{
		return false;
	}
	OutEngine = DesktopPlatform->GetEngineDescription(Identifier);
	return true;
}

void FScooterUtilsFavoriteProjects::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(FavoriteProjectsOwner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection& Section = Menu->FindOrAddSection("ScooterUtilsSession", LOCTEXT("SessionSection", "Session"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddSubMenu(
		"FavoriteProjects",
		LOCTEXT("FavoriteProjects", "Favorite Projects"),
		LOCTEXT("FavoriteProjectsTooltip", "Reopen the editor in one of your favorite projects"),
		FNewToolMenuDelegate::CreateStatic(&PopulateProjectMenu));
}

void FScooterUtilsFavoriteProjects::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(FavoriteProjectsOwner);
}

#undef LOCTEXT_NAMESPACE
