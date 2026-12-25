// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsMenu.h"
#include "ScooterUtils.h"
#include "ScooterUtilsSettings.h"
#include "ScooterUtilsAboutDialog.h"
#include "Interfaces/IMainFrameModule.h"
#include "LevelEditor.h"
#include "UnrealEdMisc.h"
#include "ToolMenus.h"
#include "Widgets/Input/SComboButton.h"
#include "ISettingsModule.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsMenu"

const FName ScooterUtilsMenu::MenuName("ScooterUtils.Menu");

namespace
{
	const FName MenuOwner("ScooterUtilsMenu");
	const FName ToolbarOwner("ScooterUtilsToolbar");
}

class ScooterUtilsMenuCommands : public TCommands<ScooterUtilsMenuCommands>
{
public:
	ScooterUtilsMenuCommands()
		: TCommands<ScooterUtilsMenuCommands>(
			  TEXT("ScooterUtilsMenu"),				  // Context name for fast lookup
			  FText::FromString("Scooter Utils"), // Context name for displaying
			  NAME_None,							  // No parent context
			  FAppStyle::GetAppStyleSetName()		  // Icon Style Set
		  )
	{
	}

	virtual void RegisterCommands() override
	{
		// Get the hotkey from settings
		const UScooterUtilsSettings *Settings = GetDefault<UScooterUtilsSettings>();
		FInputChord RestartHotkey = Settings && Settings->bEnableRestartEditorHotkey
										? Settings->RestartEditorHotkey
										: FInputChord();

		UI_COMMAND(MenuRestartEditor, "Restart Editor...", "Restart the editor, re-opening the current project. - ScooterUtils", EUserInterfaceActionType::Button, RestartHotkey);
		UI_COMMAND(MenuShowExplorer, "Show Project in Explorer", "Find this project on disk. - ScooterUtils", EUserInterfaceActionType::Button, FInputChord());
	}

public:
	TSharedPtr<FUICommandInfo> MenuRestartEditor;
	TSharedPtr<FUICommandInfo> MenuShowExplorer;
};

void ScooterUtilsMenu::MapCommands()
{
	const auto &Commands = ScooterUtilsMenuCommands::Get();

	CommandList->MapAction(Commands.MenuRestartEditor, FExecuteAction::CreateSP(this, &ScooterUtilsMenu::MenuRestartEditor), FCanExecuteAction());
	CommandList->MapAction(Commands.MenuShowExplorer, FExecuteAction::CreateSP(this, &ScooterUtilsMenu::MenuShowExplorer), FCanExecuteAction());
}

void ScooterUtilsMenu::OnStartupModule()
{
	CommandList = MakeShareable(new FUICommandList);
	ScooterUtilsMenuCommands::Register();
	MapCommands();
	SettingsChangedHandle = GetMutableDefault<UScooterUtilsSettings>()->OnSettingChanged().AddRaw(this, &ScooterUtilsMenu::OnSettingsChanged);

	// The level editor handles its own key presses; the main frame handles any key press no other window used.
	FLevelEditorModule &LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");
	LevelEditorModule.GetGlobalLevelEditorActions()->Append(CommandList.ToSharedRef());
	IMainFrameModule::Get().GetMainFrameCommandBindings()->Append(CommandList.ToSharedRef());

	RegisterMenus();
	UpdateToolbarButton();
}

void ScooterUtilsMenu::OnShutdownModule()
{
	if (SettingsChangedHandle.IsValid())
	{
		GetMutableDefault<UScooterUtilsSettings>()->OnSettingChanged().Remove(SettingsChangedHandle);
		SettingsChangedHandle.Reset();
	}

	UToolMenus::UnregisterOwner(MenuOwner);
	UToolMenus::UnregisterOwner(ToolbarOwner);
	ScooterUtilsMenuCommands::Unregister();
}

void ScooterUtilsMenu::OnSettingsChanged(FName PropertyName)
{
	if (PropertyName != GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bEnableRestartEditorHotkey) &&
		PropertyName != GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, RestartEditorHotkey) &&
		PropertyName != GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bShowToolbarButton))
	{
		return;
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UScooterUtilsSettings, bShowToolbarButton))
	{
		UpdateToolbarButton();
		return;
	}

	const UScooterUtilsSettings *Settings = GetDefault<UScooterUtilsSettings>();
	const FInputChord RestartHotkey = Settings->bEnableRestartEditorHotkey
										  ? Settings->RestartEditorHotkey
										  : FInputChord();
	ScooterUtilsMenuCommands::Get().MenuRestartEditor->SetActiveChord(RestartHotkey, EMultipleKeyBindingIndex::Primary);
}

void ScooterUtilsMenu::UpdateToolbarButton()
{
	UToolMenus *ToolMenus = UToolMenus::Get();
	UToolMenus::UnregisterOwner(ToolbarOwner);

	const UScooterUtilsSettings *Settings = GetDefault<UScooterUtilsSettings>();
	if (Settings->bShowToolbarButton)
	{
		FToolMenuOwnerScoped Owner(ToolbarOwner);
		if (UToolMenu *ToolbarMenu = ToolMenus->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar"))
		{
			FToolMenuSection &Section = ToolbarMenu->FindOrAddSection("ScooterUtils", FText::FromString("Scooter Utils"));
			Section.AddEntry(FToolMenuEntry::InitComboButton(
				"ScooterUtilsCombo",
				FUIAction(),
				FOnGetContent::CreateStatic(&ScooterUtilsMenu::GenerateMenuWidget),
				LOCTEXT("ScooterUtilsToolbarLabel", "Scooter Utils"),
				LOCTEXT("ScooterUtilsToolbarTooltip", "Scooter Utilities tools and settings"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings")));
		}
	}

	ToolMenus->RefreshMenuWidget("LevelEditor.LevelEditorToolBar.PlayToolBar");
}

void ScooterUtilsMenu::RegisterMenus()
{
	const ScooterUtilsMenuCommands &Commands = ScooterUtilsMenuCommands::Get();
	FToolMenuOwnerScoped Owner(MenuOwner);

	UToolMenu *Menu = UToolMenus::Get()->RegisterMenu(MenuName);
	FToolMenuSection &Actions = Menu->AddSection("ScooterUtilsActions", LOCTEXT("ActionsSection", "Actions"));
	Actions.AddMenuEntryWithCommandList(Commands.MenuRestartEditor, CommandList);
	Actions.AddMenuEntryWithCommandList(Commands.MenuShowExplorer, CommandList);

	FToolMenuSection &Settings = Menu->AddSection("ScooterUtilsSettings", LOCTEXT("SettingsSection", "Settings"));
	Settings.AddMenuEntry(
		"OpenPluginSettings",
		LOCTEXT("OpenPluginSettings", "Scooter Utils Settings..."),
		LOCTEXT("OpenPluginSettingsTooltip", "Open Scooter Utilities settings in Editor Preferences"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings.Small"),
		FUIAction(FExecuteAction::CreateLambda([]()
											   { FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer("Editor", "Plugins", FScooterUtilsModule::SettingsSectionName); })));
	Settings.AddMenuEntry(
		"AboutScooterUtils",
		LOCTEXT("AboutScooterUtils", "About ScooterUtils..."),
		LOCTEXT("AboutScooterUtilsTooltip", "Show version, build information, and links for Scooter Utilities"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Help"),
		FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsAbout::Show)));

	// Every editor window's File menu inherits from this one.
	UToolMenu *FileMenu = UToolMenus::Get()->ExtendMenu("MainFrame.MainMenu.File");
	FToolMenuSection &FileSection = FileMenu->AddSection("ScooterUtils", LOCTEXT("FileMenuSection", "Scooter Utils"), FToolMenuInsert("FileSave", EToolMenuInsertType::After));
	FileSection.AddMenuEntryWithCommandList(Commands.MenuRestartEditor, CommandList);
	FileSection.AddMenuEntryWithCommandList(Commands.MenuShowExplorer, CommandList);
	FileSection.AddSubMenu(
		"ScooterUtilsSubMenu",
		LOCTEXT("ScooterUtilsSubMenu", "Scooter Utils"),
		LOCTEXT("ScooterUtilsToolbarTooltip", "Scooter Utilities tools and settings"),
		FNewToolMenuChoice(FOnGetContent::CreateStatic(&ScooterUtilsMenu::GenerateMenuWidget)));
}

// Restarts the editor, re-opening the current project
void ScooterUtilsMenu::MenuRestartEditor()
{
	FUnrealEdMisc::Get().RestartEditor(false);
}

// Shows the project folder in explorer/finder
void ScooterUtilsMenu::MenuShowExplorer()
{
	FString ProjectFolder = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
	FPlatformProcess::ExploreFolder(*ProjectFolder);
}

TSharedRef<SWidget> ScooterUtilsMenu::GenerateMenuWidget()
{
	return UToolMenus::Get()->GenerateWidget(MenuName, FToolMenuContext());
}

#undef LOCTEXT_NAMESPACE
