// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ScooterUtilsFavoriteProjects.h"
#include "ScooterUtilsMenu.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsFavoriteProjectEntriesTest, "ScooterUtils.FavoriteProjects.Entries",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsFavoriteProjectEntriesTest::RunTest(const FString& Parameters)
{
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir() / TEXT("ScooterUtilsProjects"));
	const FString Other = Folder / TEXT("Other.uproject");
	const FString NotAProject = Folder / TEXT("Notes.txt");
	ON_SCOPE_EXIT
	{
		IFileManager::Get().Delete(*Other);
		IFileManager::Get().Delete(*NotAProject);
	};
	FFileHelper::SaveStringToFile(TEXT("{}"), *Other);
	FFileHelper::SaveStringToFile(TEXT("notes"), *NotAProject);

	const FString Current = FPaths::GetProjectFilePath();
	const TArray<FFilePath> Projects = {{Other}, {FPaths::ConvertRelativePathToFull(Current)}, {TEXT("")}, {Folder / TEXT("Gone.uproject")}, {NotAProject}};
	const TArray<FScooterUtilsProjectEntry> Entries = FScooterUtilsFavoriteProjects::GetEntries(Projects, Current);
	if (!TestEqual("Empty rows are left out", Entries.Num(), 4))
	{
		return false;
	}

	TestTrue("A project on disk can be opened", Entries[0].State == EScooterUtilsProjectState::Available);
	TestEqual("It's named after the project", Entries[0].Label.ToString(), TEXT("Other"));
	TestTrue("The open project is recognized", Entries[1].State == EScooterUtilsProjectState::Current);
	TestTrue("A deleted project is missing", Entries[2].State == EScooterUtilsProjectState::Missing);
	TestEqual("The label says it's missing", Entries[2].Label.ToString(), TEXT("Gone (not found)"));
	TestTrue("A file that isn't a project can't be opened", Entries[3].State == EScooterUtilsProjectState::Missing);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsOtherEngineTest, "ScooterUtils.FavoriteProjects.OtherEngine",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsOtherEngineTest::RunTest(const FString& Parameters)
{
	const FString Project = FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir() / TEXT("ScooterUtilsProjects/Old.uproject"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().Delete(*Project);
	};

	FString Engine;
	FFileHelper::SaveStringToFile(TEXT("{\"FileVersion\": 3, \"EngineAssociation\": \"4.27\"}"), *Project);
	TestTrue("A project for another engine is noticed", FScooterUtilsFavoriteProjects::UsesOtherEngine(Project, Engine));
	TestTrue("The other engine is named", Engine.Contains(TEXT("4.27")));

	FFileHelper::SaveStringToFile(TEXT("{\"FileVersion\": 3, \"EngineAssociation\": \"\"}"), *Project);
	TestFalse("A project without an engine is fine", FScooterUtilsFavoriteProjects::UsesOtherEngine(Project, Engine));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsFavoriteProjectsMenuTest, "ScooterUtils.FavoriteProjects.Menu",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsFavoriteProjectsMenuTest::RunTest(const FString& Parameters)
{
	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Favorite Projects is in the menu", Menu->ContainsEntry("FavoriteProjects"));
	UToolMenu* SubMenu = UToolMenus::Get()->GenerateSubMenu(Menu, "FavoriteProjects");
	TestTrue("Favorite Projects leads to the settings", SubMenu && SubMenu->ContainsEntry("EditFavoriteProjects"));
	return true;
}

#endif
