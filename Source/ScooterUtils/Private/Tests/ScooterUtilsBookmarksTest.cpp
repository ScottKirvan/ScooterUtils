// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ScooterUtilsBookmarks.h"
#include "ScooterUtilsMenu.h"
#include "ContentBrowserMenuContexts.h"
#include "ToolMenus.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterBookmarksListTest, "ScooterUtils.Bookmarks.AddAndRemove",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterBookmarksListTest::RunTest(const FString &Parameters)
{
	TArray<FString> Bookmarks;
	TestTrue("A folder is added", ScooterUtilsBookmarks::Add(Bookmarks, "/Engine/BasicShapes"));
	TestFalse("The same folder isn't added twice", ScooterUtilsBookmarks::Add(Bookmarks, " /Engine/BasicShapes/ "));
	TestFalse("An empty path isn't added", ScooterUtilsBookmarks::Add(Bookmarks, " "));
	TestEqual("Bookmarks", Bookmarks, TArray<FString>{"/Engine/BasicShapes"});

	TestFalse("Removing an unknown folder changes nothing", ScooterUtilsBookmarks::Remove(Bookmarks, "/Engine"));
	TestTrue("The folder is removed", ScooterUtilsBookmarks::Remove(Bookmarks, "/Engine/BasicShapes/"));
	TestEqual("No bookmarks are left", Bookmarks.Num(), 0);

	TArray<FString> Typed = {" /Engine/BasicShapes/ "};
	TestTrue("A path typed in Editor Preferences is recognized", ScooterUtilsBookmarks::Contains(Typed, "/Engine/BasicShapes"));
	TestTrue("It can be removed", ScooterUtilsBookmarks::Remove(Typed, "/Engine/BasicShapes"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterBookmarksMenuTest, "ScooterUtils.Bookmarks.MissingFolders",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterBookmarksMenuTest::RunTest(const FString &Parameters)
{
	const TArray<FString> Bookmarks = {"/Engine/BasicShapes", "/Game/__ScooterUtilsNoSuchFolder", "/ScooterUtilsNoSuchPlugin/Meshes", ""};
	const TArray<ScooterUtilsBookmarks::FItem> Items = ScooterUtilsBookmarks::GetItems(Bookmarks);
	if (!TestEqual("The empty bookmark is left out", Items.Num(), 3))
	{
		return false;
	}
	TestTrue("A folder that exists can be opened", Items[0].bExists);
	TestFalse("A folder missing from this project can't", Items[1].bExists);
	TestFalse("A folder of a missing plugin can't", Items[2].bExists);

	const FName MenuName("ScooterUtilsTest.Bookmarks");
	UToolMenu *Menu = UToolMenus::Get()->RegisterMenu(MenuName);
	FScooterUtilsBookmarksMenu::AddBookmarkEntries(Menu, Bookmarks);
	TestEqual("Missing folders are still listed", Menu->FindSection("Bookmarks")->Blocks.Num(), 3);
	UToolMenus::Get()->RemoveMenu(MenuName);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterBookmarksRegisteredTest, "ScooterUtils.Bookmarks.Menus",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterBookmarksRegisteredTest::RunTest(const FString &Parameters)
{
	UToolMenu *Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("The Scooter Utils menu has the bookmarks", Menu->ContainsEntry("ContentBrowserBookmarks"));

	TestNotNull("The folder context menu is extended", UToolMenus::Get()->ExtendMenu("ContentBrowser.FolderContextMenu")->FindSection("ScooterUtilsBookmarksDynamic"));

	const auto HasFolderEntry = [](const FString &Folder, const TArray<FString> &Bookmarks, FName Entry)
	{
		UContentBrowserFolderContext *Context = NewObject<UContentBrowserFolderContext>();
		Context->SelectedPackagePaths = {Folder};
		const FName MenuName("ScooterUtilsTest.FolderContextMenu");
		UToolMenu *FolderMenu = UToolMenus::Get()->RegisterMenu(MenuName);
		FolderMenu->Context = FToolMenuContext(Context);
		FScooterUtilsBookmarksMenu::AddFolderContextEntry(FolderMenu, Bookmarks);
		const bool bHasEntry = FolderMenu->ContainsEntry(Entry);
		UToolMenus::Get()->RemoveMenu(MenuName);
		return bHasEntry;
	};
	TestTrue("A folder can be bookmarked", HasFolderEntry("/Engine/BasicShapes", {}, "ScooterUtilsAddBookmark"));
	TestTrue("A bookmarked folder can be removed", HasFolderEntry("/Engine/BasicShapes", {"/Engine/BasicShapes"}, "ScooterUtilsRemoveBookmark"));
	TestFalse("A bookmarked folder can't be added again", HasFolderEntry("/Engine/BasicShapes", {"/Engine/BasicShapes"}, "ScooterUtilsAddBookmark"));
	TestFalse("A C++ class folder can't be bookmarked", HasFolderEntry("/Classes_Engine/Nothing", {}, "ScooterUtilsAddBookmark"));
	return true;
}

#endif
