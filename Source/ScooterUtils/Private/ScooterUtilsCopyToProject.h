// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"

/** Copies Engine and plugin assets into /Game. Never modifies the originals and never overwrites an asset. */
namespace ScooterUtilsCopyToProject
{
	enum class EDependencies : uint8
	{
		Ignore,
		Copy
	};

	struct FCopy
	{
		FSoftObjectPath Source;
		TWeakObjectPtr<UObject> Object;
	};

	struct FResult
	{
		TArray<FCopy> Copies;
		/** Assets that were not copied, and why. */
		TArray<FText> Failures;
		/** Copies that were made, but need the user's attention. */
		TArray<FText> Warnings;

		UObject *FindCopyOf(const FSoftObjectPath &Source) const;
		TArray<UPackage *> GetPackages() const;
	};

	/** True for content outside the project's own /Game folder; false for native classes and other script packages. */
	bool IsCopyablePackage(FName PackageName);
	bool IsCopyable(const FAssetData &Asset);
	bool IsProjectFolder(const FString &FolderPath);

	/** A package name in the folder that no asset uses, on disk or in memory: the asset's own name, numbered if taken. */
	FString MakeUnusedPackageName(const FString &FolderPath, const FString &AssetName, bool bIsMap);

	/** Describes each reference from one of the copies to the original of another. */
	TArray<FText> FindRemainingReferences(TConstArrayView<FCopy> Copies);

	/** The copies are left unsaved. */
	FResult CopyAssets(TConstArrayView<FAssetData> Assets, const FString &FolderPath, EDependencies Dependencies);
}
