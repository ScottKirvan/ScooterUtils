// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandList.h"
#include "Interfaces/IMainFrameModule.h"
#include "Misc/AutomationTest.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsMenuInEveryWindowTest, "ScooterUtils.Menu.FileMenuOfEveryWindow",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsMenuInEveryWindowTest::RunTest(const FString& Parameters)
{
	// Asset editor windows register their File menus with this same parent.
	const FName WindowMenu("ScooterUtilsTest.MainMenu.File");
	UToolMenus::Get()->RegisterMenu(WindowMenu, "MainFrame.MainMenu.File");
	UToolMenu* Generated = UToolMenus::Get()->GenerateMenu(WindowMenu, FToolMenuContext());

	TestTrue("Restart Editor is in the menu", Generated->ContainsEntry("MenuRestartEditor"));
	TestTrue("Show Project in Explorer is in the menu", Generated->ContainsEntry("MenuShowExplorer"));
	TestTrue("The Scooter Utils submenu is in the menu", Generated->ContainsEntry("ScooterUtilsSubMenu"));

	UToolMenus::Get()->RemoveMenu(WindowMenu);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsHotkeyInEveryWindowTest, "ScooterUtils.Menu.HotkeyInEveryWindow",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsHotkeyInEveryWindowTest::RunTest(const FString& Parameters)
{
	const TSharedPtr<FUICommandInfo> Restart = FInputBindingManager::Get().FindCommandInContext("ScooterUtilsMenu", "MenuRestartEditor");
	if (!TestTrue("Restart Editor command is registered", Restart.IsValid()))
	{
		return false;
	}

	const FUIAction* Action = IMainFrameModule::Get().GetMainFrameCommandBindings()->GetActionForCommand(Restart);
	return TestNotNull("Restart Editor is bound in the editor-wide command list", Action);
}

#endif
