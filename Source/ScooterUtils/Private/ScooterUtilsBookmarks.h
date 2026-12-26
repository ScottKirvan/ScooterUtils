// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

/** Content Browser folder bookmarks, such as /Engine/BasicShapes, that are kept across projects. */
namespace ScooterUtilsBookmarks
{
	/** Trims whitespace and trailing slashes, so that a path typed in Editor Preferences matches the same folder. */
	FString Normalize(const FString& FolderPath);
	bool Contains(const TArray<FString>& Bookmarks, const FString& FolderPath);
	/** Both return whether the list changed. */
	bool Add(TArray<FString>& Bookmarks, const FString& FolderPath);
	bool Remove(TArray<FString>& Bookmarks, const FString& FolderPath);

	/** Whether the folder is in this project, the engine, or an enabled plugin. */
	bool FolderExists(const FString& FolderPath);

	struct FItem
	{
		FString FolderPath;
		bool bExists;
	};
	/** The bookmarks to list, leaving out empty rows added in Editor Preferences. */
	TArray<FItem> GetItems(const TArray<FString>& Bookmarks);
}

/** Adds bookmarks from a folder's context menu, and lists them in the Scooter Utils menu. */
class FScooterUtilsBookmarksMenu : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	static void AddBookmarkEntries(class UToolMenu* Menu, const TArray<FString>& Bookmarks);
	/** Adds an entry that adds or removes the bookmark of the folders the menu was opened on. */
	static void AddFolderContextEntry(class UToolMenu* Menu, const TArray<FString>& Bookmarks);
};
