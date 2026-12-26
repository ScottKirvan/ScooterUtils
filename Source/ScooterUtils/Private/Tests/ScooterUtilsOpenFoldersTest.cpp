// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsOpenFolders.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsFolderPathsTest, "ScooterUtils.OpenFolders.Paths",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsFolderPathsTest::RunTest(const FString& Parameters)
{
	TMap<FName, FString> Paths;
	for (const FScooterUtilsFolder& Folder : FScooterUtilsOpenFolders::GetFolders())
	{
		TestFalse(Folder.Name.ToString() + " is absolute", FPaths::IsRelative(Folder.Path));
		Paths.Add(Folder.Name, Folder.Path);
	}

	TestTrue("Plugin folder holds the plugin", FPaths::FileExists(Paths.FindRef("OpenPluginFolder") / TEXT("ScooterUtils.uplugin")));
	TestTrue("Engine folder holds the engine", FPaths::FileExists(Paths.FindRef("OpenEngineFolder") / TEXT("Engine/Build/Build.version")));
	TestTrue("Project config folder holds DefaultEngine.ini", FPaths::FileExists(Paths.FindRef("OpenProjectConfigFolder") / TEXT("DefaultEngine.ini")));
	TestTrue("Saved config folder exists", FPaths::DirectoryExists(Paths.FindRef("OpenSavedConfigFolder")));
	TestTrue("There is a logs folder", Paths.FindRef("OpenLogsFolder").Contains(TEXT("Logs")));
	TestTrue("There is a crash reports folder", Paths.FindRef("OpenCrashReportsFolder").EndsWith(TEXT("Crashes")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsLogFileTest, "ScooterUtils.OpenFolders.LogFile",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsLogFileTest::RunTest(const FString& Parameters)
{
	return TestTrue("This session's log file exists", IFileManager::Get().FileExists(*FScooterUtilsOpenFolders::GetLogFile()));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsOpenMenuTest, "ScooterUtils.OpenFolders.Menu",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsOpenMenuTest::RunTest(const FString& Parameters)
{
	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Open Folder is in the menu", Menu->ContainsEntry("OpenFolder"));
	UToolMenu* SubMenu = UToolMenus::Get()->GenerateSubMenu(Menu, "OpenFolder");
	TestTrue("Open Folder lists the folders", SubMenu && SubMenu->ContainsEntry("OpenLogsFolder"));
	TestTrue("Open Log File is in the menu", Menu->ContainsEntry("OpenLogFile"));
	TestTrue("The documentation link is in the menu", Menu->ContainsEntry("OpenUserDocs"));
	return true;
}

#endif
