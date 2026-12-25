// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCopyToProject.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "AssetToolsModule.h"
#include "BlueprintCompilationManager.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/DataTable.h"
#include "Engine/Level.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Engine/World.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "IAssetTools.h"
#include "IAssetTypeActions.h"
#include "Kismet2/KismetReinstanceUtilities.h"
#include "Kismet2/StructureEditorUtils.h"
#include "Misc/PackageName.h"
#include "Misc/PackagePath.h"
#include "Misc/ScopedSlowTask.h"
#include "ObjectTools.h"
#include "Serialization/ArchiveReplaceObjectRef.h"
#include "Serialization/FindReferencersArchive.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectHash.h"
#include "UserDefinedStructure/UserDefinedStructEditorData.h"

#if __has_include("StructUtils/UserDefinedStruct.h")
#include "StructUtils/UserDefinedStruct.h"
#else
#include "Engine/UserDefinedStruct.h"
#endif

#define LOCTEXT_NAMESPACE "ScooterUtilsCopyToProject"

namespace ScooterUtilsCopyToProject
{
	namespace Private
	{
		using FObjectMap = TMap<UObject *, UObject *>;
		using FSoftObjectMap = TMap<TSoftObjectPtr<UObject>, TSoftObjectPtr<UObject>>;

		struct FCopiedAsset
		{
			TStrongObjectPtr<UObject> Source;
			TStrongObjectPtr<UObject> Copy;
			/** The asset and everything inside it. Soft, because compiling a Blueprint replaces some of these objects. */
			FSoftObjectMap Objects;
		};

		/** A data table's rows aren't visible to the engine's own reference replacer. */
		class FReplaceReferencesInRows : public FArchiveReplaceObjectRef<UObject>
		{
		public:
			FReplaceReferencesInRows(UDataTable &Table, const FObjectMap &Replacements)
				: FArchiveReplaceObjectRef<UObject>(&Table, Replacements, EArchiveReplaceObjectFlags::DelayStart)
			{
				if (Table.RowStruct)
				{
					for (const TPair<FName, uint8 *> &Row : Table.GetRowMap())
					{
						Table.RowStruct->SerializeItem(*this, Row.Value, nullptr);
					}
				}
			}
		};

		bool IsMap(const FAssetData &Asset)
		{
			return Asset.AssetClassPath == UWorld::StaticClass()->GetClassPathName();
		}

		/** Adds the asset's package and, first, the packages it depends on. */
		void VisitPackage(FName PackageName, const IAssetRegistry &Registry, TSet<FName> &Visited, TArray<FName> &OutPackages)
		{
			// An explicit stack, because dependency chains can be deep.
			struct FFrame
			{
				FName Package;
				TArray<FName> Dependencies;
			};
			TArray<FFrame> Stack;
			const auto Push = [&](FName Package)
			{
				if (IsCopyablePackage(Package) && !Visited.Contains(Package))
				{
					Visited.Add(Package);
					FFrame &Frame = Stack.AddDefaulted_GetRef();
					Frame.Package = Package;
					Registry.GetDependencies(Package, Frame.Dependencies);
				}
			};

			Push(PackageName);
			while (Stack.Num() > 0)
			{
				if (Stack.Last().Dependencies.Num() > 0)
				{
					Push(Stack.Last().Dependencies.Pop());
				}
				else
				{
					OutPackages.Add(Stack.Pop().Package);
				}
			}
		}

		TArray<FAssetData> AddDependencies(TConstArrayView<FAssetData> Assets)
		{
			const IAssetRegistry &Registry = IAssetRegistry::GetChecked();
			TSet<FName> Visited;
			TArray<FName> Packages;
			for (const FAssetData &Asset : Assets)
			{
				VisitPackage(Asset.PackageName, Registry, Visited, Packages);
			}

			TArray<FAssetData> Result;
			for (const FName Package : Packages)
			{
				TArray<FAssetData> PackageAssets;
				Registry.GetAssetsByPackageName(Package, PackageAssets);
				for (const FAssetData &Asset : PackageAssets)
				{
					// Copying a map copies its built lighting too.
					if (IsCopyable(Asset) && Asset.AssetClassPath != UMapBuildDataRegistry::StaticClass()->GetClassPathName())
					{
						Result.Add(Asset);
					}
				}
			}
			return Result;
		}

		FText DescribeFailure(const FAssetData &Asset, const FText &Reason)
		{
			return FText::Format(LOCTEXT("Failure", "{0} was not copied: {1}"), FText::FromName(Asset.PackageName), Reason);
		}

		/** The engine shows a modal dialog for some of these, so they're checked before it's asked to duplicate. */
		bool CanDuplicate(const FAssetData &Asset, const UObject *Source, EDependencies Dependencies, FText &OutReason)
		{
			if (!Source)
			{
				OutReason = LOCTEXT("CannotLoad", "it could not be loaded.");
				return false;
			}
			if (Source->RootPackageHasAnyFlags(PKG_FilterEditorOnly))
			{
				OutReason = LOCTEXT("Cooked", "it is cooked, so its editor data is missing.");
				return false;
			}
			if (IsMap(Asset) && Dependencies == EDependencies::Copy &&
				(ULevel::GetIsLevelPartitionedFromAsset(Asset) || ULevel::GetIsLevelUsingExternalActorsFromAsset(Asset)))
			{
				OutReason = LOCTEXT("ExternalActors", "maps that keep their actors in separate files can only be copied without dependencies.");
				return false;
			}

			const IAssetTools &AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			const TSharedPtr<IAssetTypeActions> Actions = AssetTools.GetAssetTypeActionsForClass(Source->GetClass()).Pin();
			if (Actions.IsValid() && !Actions->CanDuplicate(Asset, &OutReason))
			{
				if (OutReason.IsEmpty())
				{
					OutReason = LOCTEXT("NotSupported", "this type of asset can't be duplicated.");
				}
				return false;
			}
			return true;
		}

		/** Duplicating some assets, such as submixes, marks related originals as changed although they aren't. */
		class FKeepOriginalsClean
		{
		public:
			explicit FKeepOriginalsClean(const FString &CopyPackageName)
			{
				Handle = UPackage::PackageMarkedDirtyEvent.AddLambda([this, CopyPackageName](UPackage *Package, bool bWasDirty)
																	 {
					if (!bWasDirty && Package->GetName() != CopyPackageName && IsCopyablePackage(Package->GetFName()))
					{
						Marked.Add(Package);
					} });
			}

			~FKeepOriginalsClean()
			{
				UPackage::PackageMarkedDirtyEvent.Remove(Handle);
				for (UPackage *Package : Marked)
				{
					Package->SetDirtyFlag(false);
				}
			}

		private:
			FDelegateHandle Handle;
			TSet<UPackage *> Marked;
		};

		bool Duplicate(UObject *Source, const FString &PackageName, FCopiedAsset &Out)
		{
			ObjectTools::FPackageGroupName Destination;
			Destination.PackageName = PackageName;
			Destination.ObjectName = FPackageName::GetShortName(PackageName);

			// Without the prompt, this deletes an asset that is in the way. MakeUnusedPackageName guarantees there is none.
			constexpr bool bPromptToOverwrite = false;
			TSet<UPackage *> RefusedPackages;
			const FKeepOriginalsClean KeepOriginalsClean(PackageName);
			const bool bWasSelected = GEditor->GetSelectedObjects()->IsSelected(Source);
			UObject *Copy = ObjectTools::DuplicateSingleObject(Source, Destination, RefusedPackages, bPromptToOverwrite, &Out.Objects);
			if (!bWasSelected)
			{
				// The engine leaves the original selected.
				GEditor->GetSelectedObjects()->Deselect(Source);
			}
			if (!Copy)
			{
				return false;
			}
			Copy->SetFlags(RF_Public | RF_Standalone);
			Out.Source.Reset(Source);
			Out.Copy.Reset(Copy);
			return true;
		}

		void AddReplacement(FObjectMap &Map, UObject *Source, UObject *Copy)
		{
			if (Source && Copy && Source != Copy)
			{
				Map.Add(Source, Copy);
			}
		}

		void AddClassReplacement(FObjectMap &Map, UClass *Source, UClass *Copy)
		{
			if (Source && Copy)
			{
				AddReplacement(Map, Source, Copy);
				AddReplacement(Map, Source->GetDefaultObject(), Copy->GetDefaultObject());
			}
		}

		/** The assets and their Blueprint classes: what another asset can refer to by name. */
		FObjectMap MapAssets(TConstArrayView<FCopiedAsset> Copied)
		{
			FObjectMap Map;
			for (const FCopiedAsset &Asset : Copied)
			{
				AddReplacement(Map, Asset.Source.Get(), Asset.Copy.Get());
				const UBlueprint *Source = Cast<UBlueprint>(Asset.Source.Get());
				const UBlueprint *Copy = Cast<UBlueprint>(Asset.Copy.Get());
				if (Source && Copy)
				{
					AddClassReplacement(Map, Source->GeneratedClass, Copy->GeneratedClass);
					AddClassReplacement(Map, Source->SkeletonGeneratedClass, Copy->SkeletonGeneratedClass);
				}
			}
			return Map;
		}

		FObjectMap MapAllObjects(TConstArrayView<FCopiedAsset> Copied)
		{
			FObjectMap Map;
			for (const FCopiedAsset &Asset : Copied)
			{
				for (const TPair<TSoftObjectPtr<UObject>, TSoftObjectPtr<UObject>> &Pair : Asset.Objects)
				{
					AddReplacement(Map, Pair.Key.Get(), Pair.Value.Get());
				}
			}
			Map.Append(MapAssets(Copied));
			return Map;
		}

		/** Default values of pins and struct members store references as text. */
		class FReplacePathsInText
		{
		public:
			explicit FReplacePathsInText(const FObjectMap &Assets)
			{
				for (const TPair<UObject *, UObject *> &Pair : Assets)
				{
					Paths.Emplace(Pair.Key->GetPathName(), Pair.Value->GetPathName());
				}
			}

			void Apply(FString &Text) const
			{
				if (!Text.Contains(TEXT("/")))
				{
					return;
				}
				for (const TPair<FString, FString> &Path : Paths)
				{
					int32 Start = 0;
					while ((Start = Text.Find(Path.Key, ESearchCase::IgnoreCase, ESearchDir::FromStart, Start)) != INDEX_NONE)
					{
						const int32 End = Start + Path.Key.Len();
						const bool bIsWholePath = End == Text.Len() || !(FChar::IsAlnum(Text[End]) || Text[End] == TEXT('_'));
						if (bIsWholePath)
						{
							Text = Text.Left(Start) + Path.Value + Text.Mid(End);
						}
						Start += bIsWholePath ? Path.Value.Len() : Path.Key.Len();
					}
				}
			}

			void ApplyToDefaults(UObject *Copy) const
			{
				if (UUserDefinedStruct *Struct = Cast<UUserDefinedStruct>(Copy))
				{
					for (FStructVariableDescription &Variable : FStructureEditorUtils::GetVarDesc(Struct))
					{
						Apply(Variable.DefaultValue);
					}
				}
				TArray<UObject *> Objects;
				GetObjectsWithOuter(Copy->GetPackage(), Objects);
				for (UObject *Object : Objects)
				{
					if (UEdGraphNode *Node = Cast<UEdGraphNode>(Object))
					{
						for (UEdGraphPin *Pin : Node->Pins)
						{
							Apply(Pin->DefaultValue);
							Apply(Pin->AutogeneratedDefaultValue);
						}
					}
				}
			}

		private:
			TArray<TPair<FString, FString>> Paths;
		};

		void ReplaceReferences(UObject *Copy, const FObjectMap &Replacements)
		{
			TArray<UObject *> Objects;
			GetObjectsWithOuter(Copy->GetPackage(), Objects);
			for (UObject *Object : Objects)
			{
				// Compiling rebuilds classes and structs from the asset; rewriting them in place would leave them inconsistent.
				const bool bIsRoot = Object->GetOuter() == Copy->GetPackage() || Object->GetOuter()->IsA<UStruct>();
				if (bIsRoot && !Object->IsA<UStruct>() && IsValid(Object))
				{
					FArchiveReplaceObjectRef<UObject>(Object, Replacements,
													  EArchiveReplaceObjectFlags::IgnoreOuterRef | EArchiveReplaceObjectFlags::IgnoreArchetypeRef);
				}
			}

			if (UUserDefinedStruct *Struct = Cast<UUserDefinedStruct>(Copy))
			{
				FArchiveReplaceObjectRef<UObject>(Struct->EditorData, Replacements, EArchiveReplaceObjectFlags::IgnoreOuterRef);
			}
			if (UDataTable *Table = Cast<UDataTable>(Copy))
			{
				FReplaceReferencesInRows(*Table, Replacements);
			}
		}

		/** Turns objects made from a copied Blueprint, such as actors placed in a copied map, into objects of the copy. */
		void ReplaceBlueprintInstances(TConstArrayView<FCopiedAsset> Copied)
		{
			TSet<const UPackage *> CopiedPackages;
			for (const FCopiedAsset &Asset : Copied)
			{
				CopiedPackages.Add(Asset.Copy->GetPackage());
			}

			TMap<UClass *, UClass *> Classes;
			TSet<UObject *> InstancesToKeep;
			for (const FCopiedAsset &Asset : Copied)
			{
				const UBlueprint *Source = Cast<UBlueprint>(Asset.Source.Get());
				const UBlueprint *Copy = Cast<UBlueprint>(Asset.Copy.Get());
				if (!Source || !Copy || !Source->GeneratedClass || !Copy->GeneratedClass)
				{
					continue;
				}

				bool bHasCopiedInstance = false;
				TArray<UObject *> Instances;
				GetObjectsOfClass(Source->GeneratedClass, Instances, false, RF_NoFlags);
				for (UObject *Instance : Instances)
				{
					if (CopiedPackages.Contains(Instance->GetPackage()))
					{
						bHasCopiedInstance = true;
					}
					else
					{
						InstancesToKeep.Add(Instance);
					}
				}
				if (bHasCopiedInstance)
				{
					Classes.Add(Source->GeneratedClass, Copy->GeneratedClass);
				}
			}

			if (Classes.Num() > 0)
			{
				FReplaceInstancesOfClassParameters Parameters;
				Parameters.InstancesThatShouldUseOldClass = &InstancesToKeep;
				FBlueprintCompileReinstancer::BatchReplaceInstancesOfClass(Classes, Parameters);
			}
		}

		/** Compiles the copied Blueprints, and the level Blueprints of copied maps, and describes the ones that have errors. */
		TArray<FText> CompileBlueprints(TConstArrayView<FCopiedAsset> Copied)
		{
			TArray<TStrongObjectPtr<UBlueprint>> Compiled;
			for (const FCopiedAsset &Asset : Copied)
			{
				TArray<UObject *> Objects;
				GetObjectsWithOuter(Asset.Copy->GetPackage(), Objects);
				for (UObject *Object : Objects)
				{
					if (UBlueprint *Blueprint = Cast<UBlueprint>(Object))
					{
						FBlueprintCompilationManager::QueueForCompilation(Blueprint);
						Compiled.Emplace(Blueprint);
					}
				}
			}
			// All at once, because Blueprints that use each other can't be compiled one by one.
			FBlueprintCompilationManager::FlushCompilationQueueAndReinstance();

			TArray<FText> Errors;
			for (const TStrongObjectPtr<UBlueprint> &Blueprint : Compiled)
			{
				if (Blueprint->Status == BS_Error)
				{
					Errors.Add(FText::Format(LOCTEXT("CompileError", "{0} was copied, but has compile errors."),
											 FText::FromName(Blueprint->GetPackage()->GetFName())));
				}
			}
			return Errors;
		}

		TArray<FText> DescribeRemainingReferences(TConstArrayView<FCopiedAsset> Copied)
		{
			TArray<FText> Descriptions;
			const FObjectMap Assets = MapAssets(Copied);
			TArray<UObject *> Originals;
			Assets.GenerateKeyArray(Originals);

			for (const FCopiedAsset &Asset : Copied)
			{
				TSet<FName> StillReferenced;
				TArray<UObject *> Objects;
				GetObjectsWithOuter(Asset.Copy->GetPackage(), Objects);
				for (UObject *Object : Objects)
				{
					if (!IsValid(Object) || Object->HasAnyFlags(RF_Transient))
					{
						continue;
					}
					if (Assets.Contains(Object->GetClass()))
					{
						StillReferenced.Add(Object->GetClass()->GetPackage()->GetFName());
					}
					TMap<UObject *, int32> Counts;
					FFindReferencersArchive(Object, Originals).GetReferenceCounts(Counts);
					for (const TPair<UObject *, int32> &Count : Counts)
					{
						StillReferenced.Add(Count.Key->GetPackage()->GetFName());
					}
				}

				for (const FName Original : StillReferenced)
				{
					Descriptions.Add(FText::Format(LOCTEXT("RemainingReference", "{0} still refers to the original {1}."),
												   FText::FromName(Asset.Copy->GetPackage()->GetFName()), FText::FromName(Original)));
				}
			}
			return Descriptions;
		}

		bool ReferencesAnyOf(const FCopiedAsset &Asset, const TSet<FName> &Packages)
		{
			TArray<FName> Dependencies;
			IAssetRegistry::GetChecked().GetDependencies(Asset.Source->GetPackage()->GetFName(), Dependencies);
			return Dependencies.ContainsByPredicate([&Packages](FName Dependency)
													{ return Packages.Contains(Dependency); });
		}

		void PointCopiesAtEachOther(TConstArrayView<FCopiedAsset> Copied, TArray<FText> &OutWarnings)
		{
			TSet<FName> SourcePackages;
			for (const FCopiedAsset &Asset : Copied)
			{
				SourcePackages.Add(Asset.Source->GetPackage()->GetFName());
			}
			const TArray<FCopiedAsset> Referencers = TArray<FCopiedAsset>(Copied).FilterByPredicate(
				[&SourcePackages](const FCopiedAsset &Asset)
				{ return ReferencesAnyOf(Asset, SourcePackages); });
			const auto NeedsEditNotification = [](const UObject *Copy)
			{
				return !Copy->IsA<UBlueprint>() && !Copy->IsA<UWorld>() && !Copy->IsA<UUserDefinedStruct>();
			};

			const FObjectMap Replacements = MapAllObjects(Copied);
			const FReplacePathsInText ReplacePathsInText(MapAssets(Copied));
			for (const FCopiedAsset &Asset : Referencers)
			{
				if (NeedsEditNotification(Asset.Copy.Get()))
				{
					Asset.Copy->PreEditChange(nullptr);
				}
				ReplaceReferences(Asset.Copy.Get(), Replacements);
				ReplacePathsInText.ApplyToDefaults(Asset.Copy.Get());
			}

			for (const FCopiedAsset &Asset : Referencers)
			{
				if (UUserDefinedStruct *Struct = Cast<UUserDefinedStruct>(Asset.Copy.Get()))
				{
					FStructureEditorUtils::CompileStructure(Struct);
				}
			}

			ReplaceBlueprintInstances(Copied);
			OutWarnings.Append(CompileBlueprints(Referencers));

			for (const FCopiedAsset &Asset : Referencers)
			{
				if (NeedsEditNotification(Asset.Copy.Get()))
				{
					Asset.Copy->PostEditChange();
				}
				Asset.Copy->MarkPackageDirty();
			}

			OutWarnings.Append(DescribeRemainingReferences(Copied));
		}
	}

	UObject *FResult::FindCopyOf(const FSoftObjectPath &Source) const
	{
		const FCopy *Found = Copies.FindByPredicate([&Source](const FCopy &Copy)
													{ return Copy.Source == Source; });
		return Found ? Found->Object.Get() : nullptr;
	}

	TArray<UPackage *> FResult::GetPackages() const
	{
		TArray<UPackage *> Packages;
		for (const FCopy &Copy : Copies)
		{
			if (const UObject *Object = Copy.Object.Get())
			{
				Packages.AddUnique(Object->GetPackage());
			}
		}
		return Packages;
	}

	TArray<FText> FindRemainingReferences(TConstArrayView<FCopy> Copies)
	{
		TArray<Private::FCopiedAsset> Copied;
		for (const FCopy &Copy : Copies)
		{
			Private::FCopiedAsset &Asset = Copied.AddDefaulted_GetRef();
			Asset.Source.Reset(Copy.Source.ResolveObject());
			Asset.Copy.Reset(Copy.Object.Get());
			if (!Asset.Source.IsValid() || !Asset.Copy.IsValid())
			{
				Copied.Pop();
			}
		}
		return Private::DescribeRemainingReferences(Copied);
	}

	bool IsProjectFolder(const FString &FolderPath)
	{
		return (FolderPath == TEXT("/Game") || FolderPath.StartsWith(TEXT("/Game/"))) &&
			   FPackageName::IsValidLongPackageName(FolderPath / TEXT("Asset"));
	}

	// Actors and objects saved outside their map only work inside that map.
	static bool IsPartOfMap(const FString &PackageName)
	{
		return PackageName.Contains(FString::Printf(TEXT("/%s/"), FPackagePath::GetExternalActorsFolderName())) ||
			   PackageName.Contains(FString::Printf(TEXT("/%s/"), FPackagePath::GetExternalObjectsFolderName()));
	}

	bool IsCopyablePackage(FName PackageName)
	{
		const FString Name = PackageName.ToString();
		return FPackageName::IsValidLongPackageName(Name, true) &&
			   !Name.StartsWith(TEXT("/Game/")) &&
			   !FPackageName::IsScriptPackage(Name) &&
			   !FPackageName::IsMemoryPackage(Name) &&
			   !FPackageName::IsTempPackage(Name) &&
			   !IsPartOfMap(Name);
	}

	bool IsCopyable(const FAssetData &Asset)
	{
		return Asset.IsValid() && !Asset.IsRedirector() && IsCopyablePackage(Asset.PackageName);
	}

	FString MakeUnusedPackageName(const FString &FolderPath, const FString &AssetName, bool bIsMap)
	{
		const IAssetRegistry &Registry = IAssetRegistry::GetChecked();
		const auto IsUsed = [&Registry](const FString &PackageName)
		{
			TArray<FAssetData> Assets;
			return FindPackage(nullptr, *PackageName) || FPackageName::DoesPackageExist(PackageName) ||
				   (Registry.GetAssetsByPackageName(*PackageName, Assets) && Assets.Num() > 0);
		};

		FString PackageName = FolderPath / AssetName;
		for (int32 Number = 1; IsUsed(PackageName) || (bIsMap && IsUsed(PackageName + TEXT("_BuiltData"))); ++Number)
		{
			PackageName = FString::Printf(TEXT("%s%d"), *(FolderPath / AssetName), Number);
		}
		return PackageName;
	}

	TArray<FAssetData> FindAssetsToCopy(TConstArrayView<FAssetData> Assets, EDependencies Dependencies)
	{
		TArray<FAssetData> Selected;
		for (const FAssetData &Asset : Assets)
		{
			if (IsCopyable(Asset))
			{
				Selected.AddUnique(Asset);
			}
		}
		return Dependencies == EDependencies::Copy ? Private::AddDependencies(Selected) : Selected;
	}

	FResult CopyAssets(TConstArrayView<FAssetData> Assets, const FString &FolderPath, EDependencies Dependencies, TFunctionRef<bool(int32)> Confirm)
	{
		using namespace Private;

		FResult Result;
		if (!IsProjectFolder(FolderPath))
		{
			Result.Failures.Add(FText::Format(LOCTEXT("NotAProjectFolder", "{0} is not a folder in this project's Content folder."), FText::FromString(FolderPath)));
			return Result;
		}

		if (Dependencies == EDependencies::Copy && IAssetRegistry::GetChecked().IsLoadingAssets())
		{
			Result.Failures.Add(LOCTEXT("StillLoading", "The editor is still discovering assets, so dependencies aren't known yet. Try again when it has finished."));
			return Result;
		}

		const TArray<FAssetData> AssetsToCopy = FindAssetsToCopy(Assets, Dependencies);
		const bool bAddsAssets = AssetsToCopy.ContainsByPredicate([&Assets](const FAssetData &Asset)
																  { return !Assets.Contains(Asset); });
		if (bAddsAssets && !Confirm(AssetsToCopy.Num()))
		{
			Result.bCancelled = true;
			return Result;
		}

		FScopedSlowTask Progress(AssetsToCopy.Num() + 1, LOCTEXT("Copying", "Copying assets to the project..."));
		Progress.MakeDialogDelayed(0.5f);

		TArray<FCopiedAsset> Copied;
		for (const FAssetData &Asset : AssetsToCopy)
		{
			Progress.EnterProgressFrame(1, FText::FromName(Asset.AssetName));

			UObject *Source = Asset.GetAsset();
			FText Reason;
			if (!CanDuplicate(Asset, Source, Dependencies, Reason))
			{
				Result.Failures.Add(DescribeFailure(Asset, Reason));
				continue;
			}

			FCopiedAsset NewCopy;
			if (Duplicate(Source, MakeUnusedPackageName(FolderPath, Asset.AssetName.ToString(), IsMap(Asset)), NewCopy))
			{
				Result.Copies.Add({Asset.GetSoftObjectPath(), NewCopy.Copy.Get()});
				Copied.Add(MoveTemp(NewCopy));
			}
			else
			{
				Result.Failures.Add(DescribeFailure(Asset, LOCTEXT("DuplicateFailed", "the engine could not duplicate it. See the Output Log.")));
			}
		}

		Progress.EnterProgressFrame(1, LOCTEXT("Updating", "Updating references..."));
		if (Dependencies == EDependencies::Copy)
		{
			PointCopiesAtEachOther(Copied, Result.Warnings);
		}
		return Result;
	}
}

#undef LOCTEXT_NAMESPACE
