// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCompileAndSave.h"
#include "BlueprintEditor.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Commands/Commands.h"
#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandList.h"
#include "Framework/Docking/TabManager.h"
#include "Interfaces/IMainFrameModule.h"
#include "ScooterUtilsEditorUI.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsCompileAndSave"

namespace
{
	const FName CompileAndSaveOwner("ScooterUtilsCompileAndSave");

	FInputChord GetCompileAndSaveChord()
	{
		const UScooterUtilsSettings *Settings = GetDefault<UScooterUtilsSettings>();
		return Settings->bEnableCompileAndSaveHotkey ? Settings->CompileAndSaveHotkey : FInputChord();
	}
}

class FScooterUtilsBlueprintCommands : public TCommands<FScooterUtilsBlueprintCommands>
{
public:
	FScooterUtilsBlueprintCommands()
		: TCommands<FScooterUtilsBlueprintCommands>(
			  TEXT("ScooterUtilsBlueprint"),
			  LOCTEXT("CommandContext", "Scooter Utils Blueprints"),
			  NAME_None,
			  FAppStyle::GetAppStyleSetName())
	{
	}

	virtual void RegisterCommands() override
	{
		UI_COMMAND(CompileAndSave, "Compile and Save Blueprint", "Compile the Blueprint you're editing, and save it if it compiles. - ScooterUtils", EUserInterfaceActionType::Button, GetCompileAndSaveChord());
	}

	TSharedPtr<FUICommandInfo> CompileAndSave;
};

EScooterUtilsCompileAndSaveResult FScooterUtilsCompileAndSave::CompileAndSave(const UBlueprint &Blueprint, TFunctionRef<void()> Compile, TFunctionRef<void()> Save)
{
	Compile();
	if (!Blueprint.IsUpToDate())
	{
		return EScooterUtilsCompileAndSaveResult::CompileFailed;
	}

	Save();
	return Blueprint.GetOutermost()->IsDirty() ? EScooterUtilsCompileAndSaveResult::SaveFailed : EScooterUtilsCompileAndSaveResult::Saved;
}

EScooterUtilsCompileAndSaveResult FScooterUtilsCompileAndSave::CompileAndSave(FBlueprintEditor &Editor)
{
	return CompileAndSave(
		*Editor.GetBlueprintObj(),
		[&Editor]()
		{ Editor.Compile(); },
		[&Editor]()
		{
			// The engine doesn't expose its asset editor commands, except by name.
			const TSharedPtr<FUICommandInfo> SaveAsset = FInputBindingManager::Get().FindCommandInContext("AssetEditor", "SaveAsset");
			if (SaveAsset.IsValid() && Editor.GetToolkitCommands()->CanExecuteAction(SaveAsset.ToSharedRef()))
			{
				Editor.GetToolkitCommands()->ExecuteAction(SaveAsset.ToSharedRef());
			}
		});
}

FBlueprintEditor *FScooterUtilsCompileAndSave::FindActiveEditor()
{
	UAssetEditorSubsystem *AssetEditors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	if (!AssetEditors)
	{
		return nullptr;
	}

	const TSharedPtr<SDockTab> ActiveTab = FGlobalTabmanager::Get()->GetActiveTab();
	const TSharedPtr<FTabManager> ActiveTabManager = ActiveTab.IsValid() ? ActiveTab->GetTabManagerPtr() : nullptr;
	const TSharedPtr<SWindow> ActiveWindow = FSlateApplication::Get().GetActiveTopLevelRegularWindow();

	FBlueprintEditor *InActiveWindow = nullptr;
	for (UObject *Asset : AssetEditors->GetAllEditedAssets())
	{
		if (!Cast<UBlueprint>(Asset))
		{
			continue;
		}
		FAssetEditorToolkit *Toolkit = static_cast<FAssetEditorToolkit *>(AssetEditors->FindEditorForAsset(Asset, false));
		if (!Toolkit || !Toolkit->IsBlueprintEditor())
		{
			continue;
		}

		const TSharedPtr<FTabManager> TabManager = Toolkit->GetAssociatedTabManager();
		const TSharedPtr<SDockTab> OwnerTab = TabManager.IsValid() ? TabManager->GetOwnerTab() : nullptr;
		if (!OwnerTab.IsValid() || !OwnerTab->IsForeground())
		{
			continue;
		}

		FBlueprintEditor *Editor = static_cast<FBlueprintEditor *>(Toolkit);
		if (TabManager == ActiveTabManager)
		{
			return Editor;
		}
		if (ActiveWindow.IsValid() && OwnerTab->GetParentWindow() == ActiveWindow)
		{
			InActiveWindow = Editor;
		}
	}
	return InActiveWindow;
}

bool FScooterUtilsCompileAndSave::CanExecute()
{
	const FBlueprintEditor *Editor = FindActiveEditor();
	return Editor && Editor->IsCompilingEnabled();
}

void FScooterUtilsCompileAndSave::Execute()
{
	FBlueprintEditor *Editor = FindActiveEditor();
	if (!Editor)
	{
		return;
	}

	const FText BlueprintName = FText::FromString(Editor->GetBlueprintObj()->GetName());
	switch (CompileAndSave(*Editor))
	{
	case EScooterUtilsCompileAndSaveResult::CompileFailed:
		ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("CompileFailed", "{0} was not saved because it didn't compile."), BlueprintName));
		break;
	case EScooterUtilsCompileAndSaveResult::SaveFailed:
		ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("SaveFailed", "{0} compiled but was not saved."), BlueprintName));
		break;
	default:
		break;
	}
}

void FScooterUtilsCompileAndSave::OnStartupModule()
{
	FScooterUtilsBlueprintCommands::Register();
	const TSharedPtr<FUICommandInfo> Command = FScooterUtilsBlueprintCommands::Get().CompileAndSave;

	CommandList = MakeShared<FUICommandList>();
	CommandList->MapAction(
		Command,
		FExecuteAction::CreateStatic(&FScooterUtilsCompileAndSave::Execute),
		FCanExecuteAction::CreateStatic(&FScooterUtilsCompileAndSave::CanExecute));
	IMainFrameModule::Get().GetMainFrameCommandBindings()->Append(CommandList.ToSharedRef());

	GetMutableDefault<UScooterUtilsSettings>()->OnSettingChanged().AddSP(this, &FScooterUtilsCompileAndSave::OnSettingsChanged);

	FToolMenuOwnerScoped Owner(CompileAndSaveOwner);
	UToolMenu *Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection &Section = Menu->FindOrAddSection("ScooterUtilsTools", LOCTEXT("ToolsSection", "Tools"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddMenuEntryWithCommandList(Command, CommandList);
}

void FScooterUtilsCompileAndSave::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(CompileAndSaveOwner);
	FScooterUtilsBlueprintCommands::Unregister();
}

void FScooterUtilsCompileAndSave::OnSettingsChanged(FName PropertyName)
{
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bEnableCompileAndSaveHotkey) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, CompileAndSaveHotkey))
	{
		FScooterUtilsBlueprintCommands::Get().CompileAndSave->SetActiveChord(GetCompileAndSaveChord(), EMultipleKeyBindingIndex::Primary);
	}
}

#undef LOCTEXT_NAMESPACE
