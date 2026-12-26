// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsBookmarks.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "ContentBrowserMenuContexts.h"
#include "ContentBrowserModule.h"
#include "HAL/FileManager.h"
#include "IContentBrowserSingleton.h"
#include "ISettingsModule.h"
#include "Misc/PackageName.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsBookmarks"

namespace ScooterUtilsBookmarks
{
	const FName Owner("ScooterUtilsBookmarks");

	FString Normalize(const FString& FolderPath)
	{
		FString Path = FolderPath.TrimStartAndEnd();
		while (Path.EndsWith(TEXT("/")))
		{
			Path.LeftChopInline(1);
		}
		return Path;
	}

	bool Contains(const TArray<FString>& Bookmarks, const FString& FolderPath)
	{
		const FString Path = Normalize(FolderPath);
		return Bookmarks.ContainsByPredicate([&Path](const FString& Bookmark)
											 { return Normalize(Bookmark) == Path; });
	}

	bool Add(TArray<FString>& Bookmarks, const FString& FolderPath)
	{
		const FString Path = Normalize(FolderPath);
		if (Path.IsEmpty() || Contains(Bookmarks, Path))
		{
			return false;
		}
		Bookmarks.Add(Path);
		return true;
	}

	bool Remove(TArray<FString>& Bookmarks, const FString& FolderPath)
	{
		const FString Path = Normalize(FolderPath);
		return Bookmarks.RemoveAll([&Path](const FString& Bookmark)
								   { return Normalize(Bookmark) == Path; })
			> 0;
	}

	bool FolderExists(const FString& FolderPath)
	{
		const FString Path = Normalize(FolderPath);
		if (Path.IsEmpty())
		{
			return false;
		}
		if (IAssetRegistry::GetChecked().PathExists(Path))
		{
			return true;
		}
		// The asset registry is still filling up when the editor has just started.
		FString Directory;
		return FPackageName::TryConvertLongPackageNameToFilename(Path + TEXT("/"), Directory) && IFileManager::Get().DirectoryExists(*Directory);
	}

	TArray<FItem> GetItems(const TArray<FString>& Bookmarks)
	{
		TArray<FItem> Items;
		for (const FString& Bookmark : Bookmarks)
		{
			const FString Path = Normalize(Bookmark);
			if (!Path.IsEmpty())
			{
				Items.Add({Path, FolderExists(Path)});
			}
		}
		return Items;
	}

	void Open(FString FolderPath)
	{
		FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser").Get().SyncBrowserToFolders({FolderPath});
	}

	void OpenSettings()
	{
		FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer("Editor", "Plugins", FScooterUtilsModule::SettingsSectionName);
	}

	void Change(TArray<FString> FolderPaths, bool (*Operation)(TArray<FString>&, const FString&))
	{
		UScooterUtilsSettings* Settings = GetMutableDefault<UScooterUtilsSettings>();
		bool bChanged = false;
		for (const FString& FolderPath : FolderPaths)
		{
			bChanged |= Operation(Settings->ContentBrowserBookmarks, FolderPath);
		}
		if (bChanged)
		{
			Settings->SaveConfig();
		}
	}
}

void FScooterUtilsBookmarksMenu::AddBookmarkEntries(UToolMenu* Menu, const TArray<FString>& Bookmarks)
{
	FToolMenuSection& Folders = Menu->AddSection("Bookmarks", LOCTEXT("BookmarksSection", "Global Bookmarks"));
	for (const ScooterUtilsBookmarks::FItem& Item : ScooterUtilsBookmarks::GetItems(Bookmarks))
	{
		const FString Path = Item.FolderPath;
		const bool bExists = Item.bExists;
		Folders.AddMenuEntry(
			FName("Bookmark", Folders.Blocks.Num() + 1),
			FText::FromString(Path),
			bExists ? FText::Format(LOCTEXT("OpenTooltip", "Show {0} in the Content Browser."), FText::FromString(Path))
					: LOCTEXT("MissingTooltip", "This project doesn't have this folder. It may belong to another project or to a plugin that isn't enabled."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "ContentBrowser.AssetTreeFolderClosed"),
			FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsBookmarks::Open, Path),
					  FCanExecuteAction::CreateLambda([bExists]()
													  { return bExists; })));
	}

	FToolMenuSection& Manage = Menu->AddSection("Manage");
	Manage.AddSeparator(NAME_None);
	Manage.AddMenuEntry(
		"ManageBookmarks",
		LOCTEXT("Manage", "Manage Bookmarks..."),
		LOCTEXT("ManageTooltip", "Edit the bookmarks in Editor Preferences. To add one, right-click a folder in the Content Browser."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings.Small"),
		FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsBookmarks::OpenSettings)));
}

void FScooterUtilsBookmarksMenu::AddFolderContextEntry(UToolMenu* Menu, const TArray<FString>& Bookmarks)
{
	using namespace ScooterUtilsBookmarks;

	const UContentBrowserFolderContext* Context = Menu->FindContext<UContentBrowserFolderContext>();
	if (!Context)
	{
		return;
	}
	// C++ class folders can't be opened by path.
	const TArray<FString> Folders = Context->GetSelectedPackagePaths().FilterByPredicate(&FolderExists);
	if (Folders.Num() == 0)
	{
		return;
	}

	const bool bAllBookmarked = !Folders.ContainsByPredicate([&Bookmarks](const FString& Folder)
															 { return !Contains(Bookmarks, Folder); });

	FToolMenuSection& Section = Menu->AddSection("ScooterUtilsBookmarks", LOCTEXT("FolderSection", "Scooter Utils"));
	if (bAllBookmarked)
	{
		Section.AddMenuEntry(
			"ScooterUtilsRemoveBookmark",
			LOCTEXT("RemoveBookmark", "Remove Global Bookmark"),
			LOCTEXT("RemoveBookmarkTooltip", "Remove this folder from the bookmarks in the Scooter Utils menu."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Star"),
			FUIAction(FExecuteAction::CreateStatic(&Change, Folders, &Remove)));
	}
	else
	{
		Section.AddMenuEntry(
			"ScooterUtilsAddBookmark",
			LOCTEXT("AddBookmark", "Add Global Bookmark"),
			LOCTEXT("AddBookmarkTooltip", "Add this folder to the bookmarks in the Scooter Utils menu, in every project."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Star"),
			FUIAction(FExecuteAction::CreateStatic(&Change, Folders, &Add)));
	}
}

void FScooterUtilsBookmarksMenu::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(ScooterUtilsBookmarks::Owner);

	const auto AddFolderEntry = [](UToolMenu* Menu)
	{
		AddFolderContextEntry(Menu, GetDefault<UScooterUtilsSettings>()->ContentBrowserBookmarks);
	};
	UToolMenus::Get()->ExtendMenu("ContentBrowser.FolderContextMenu")->AddDynamicSection("ScooterUtilsBookmarksDynamic", FNewToolMenuDelegate::CreateLambda(AddFolderEntry));

	FToolMenuSection& Section = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName)->AddSection("ScooterUtilsContentBrowser", LOCTEXT("MenuSection", "Content Browser"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddSubMenu(
		"ContentBrowserBookmarks",
		LOCTEXT("Bookmarks", "Content Browser Bookmarks"),
		LOCTEXT("BookmarksTooltip", "Folders you bookmarked, in every project."),
		FNewToolMenuDelegate::CreateLambda([](UToolMenu* Menu)
										   { AddBookmarkEntries(Menu, GetDefault<UScooterUtilsSettings>()->ContentBrowserBookmarks); }),
		false,
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Star"));
}

void FScooterUtilsBookmarksMenu::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(ScooterUtilsBookmarks::Owner);
}

#undef LOCTEXT_NAMESPACE
