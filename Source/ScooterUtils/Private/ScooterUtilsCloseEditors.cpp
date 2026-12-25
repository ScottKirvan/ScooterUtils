// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCloseEditors.h"
#include "Editor.h"
#include "ScooterUtilsMenu.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsCloseEditors"

namespace
{
	const FName CloseEditorsOwner("ScooterUtilsCloseEditors");
}

bool FScooterUtilsCloseEditors::HasOpenEditors()
{
	return GEditor && GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->GetAllEditedAssets().Num() > 0;
}

void FScooterUtilsCloseEditors::CloseAll()
{
	GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllAssetEditors();
}

void FScooterUtilsCloseEditors::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(CloseEditorsOwner);
	UToolMenu *Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection &Section = Menu->FindOrAddSection("ScooterUtilsTools", LOCTEXT("ToolsSection", "Tools"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddMenuEntry(
		"CloseAllAssetEditors",
		LOCTEXT("CloseAllAssetEditors", "Close All Asset Editors"),
		LOCTEXT("CloseAllAssetEditorsTooltip", "Close every open asset editor. Unsaved changes stay in memory until you save them or close the project."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.X"),
		FUIAction(
			FExecuteAction::CreateStatic(&FScooterUtilsCloseEditors::CloseAll),
			FCanExecuteAction::CreateStatic(&FScooterUtilsCloseEditors::HasOpenEditors)));
}

void FScooterUtilsCloseEditors::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(CloseEditorsOwner);
}

#undef LOCTEXT_NAMESPACE
