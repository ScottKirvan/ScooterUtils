// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ScooterUtilsCopyToProject.h"
#include "ScooterUtilsCopyToProjectMenu.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "ContentBrowserMenuContexts.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/DataTable.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Self.h"
#include "K2Node_SpawnActorFromClass.h"
#include "K2Node_VariableSet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/StructureEditorUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundSubmix.h"
#include "ToolMenus.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/SavePackage.h"
#include "UserDefinedStructure/UserDefinedStructEditorData.h"

#if __has_include("StructUtils/UserDefinedStruct.h")
#include "StructUtils/UserDefinedStruct.h"
#else
#include "Engine/UserDefinedStruct.h"
#endif

namespace ScooterUtilsCopyToProjectTest
{
	using namespace ScooterUtilsCopyToProject;

	/** Plugin-like content saved under the project's Saved folder, and a destination in /Game that is never saved. */
	class FTestContent
	{
	public:
		FTestContent()
			: Id(FGuid::NewGuid().ToString()), Root(TEXT("/ScooterUtilsTest") + Id), Destination(TEXT("/Game/__ScooterUtilsTest") + Id), Directory(FPaths::AutomationTransientDir() / Id)
		{
			IFileManager::Get().MakeDirectory(*Directory, true);
			FPackageName::RegisterMountPoint(Root + TEXT("/"), Directory + TEXT("/"));
		}

		~FTestContent()
		{
			TArray<UPackage *> Packages;
			for (TObjectIterator<UPackage> It; It; ++It)
			{
				if (It->GetName().StartsWith(Root + TEXT("/")) || It->GetName().StartsWith(Destination + TEXT("/")))
				{
					Packages.Add(*It);
				}
			}
			for (UPackage *Package : Packages)
			{
				TArray<UObject *> Objects;
				GetObjectsWithPackage(Package, Objects);
				for (UObject *Object : Objects)
				{
					if (UWorld *World = Cast<UWorld>(Object))
					{
						World->CleanupWorld();
					}
				}
				for (UObject *Object : Objects)
				{
					if (Object->IsAsset())
					{
						FAssetRegistryModule::AssetDeleted(Object);
					}
					Object->ClearFlags(RF_Public | RF_Standalone);
					Object->RemoveFromRoot();
				}
				Package->SetDirtyFlag(false);
				Package->ClearFlags(RF_Public | RF_Standalone);
				ResetLoaders(Package);
			}
			CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
			IAssetRegistry::GetChecked().RemovePath(Destination);
			FPackageName::UnRegisterMountPoint(Root + TEXT("/"), Directory + TEXT("/"));
			IFileManager::Get().DeleteDirectory(*Directory, false, true);
		}

		UPackage *NewPackage(const FString &Name) const
		{
			UPackage *Package = CreatePackage(*(Root / Name));
			Package->FullyLoad();
			return Package;
		}

		void Save(UObject *Asset) const
		{
			UPackage *Package = Asset->GetPackage();
			FSavePackageArgs Args;
			Args.TopLevelFlags = RF_Public | RF_Standalone;
			const FString Extension = Asset->IsA<UWorld>() ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension();
			UPackage::SavePackage(Package, Asset, *FPackageName::LongPackageNameToFilename(Package->GetName(), Extension), Args);
			IAssetRegistry::GetChecked().ScanPathsSynchronous({Root}, true);
		}

		FAssetData Find(const UObject *Asset) const
		{
			return IAssetRegistry::GetChecked().GetAssetByObjectPath(FSoftObjectPath(Asset));
		}

		UTexture2D *MakeTexture(const FString &Name) const
		{
			UTexture2D *Texture = NewObject<UTexture2D>(NewPackage(Name), *Name, RF_Public | RF_Standalone);
			const FColor Pixel = FColor::Red;
			Texture->Source.Init(1, 1, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8 *>(&Pixel));
			Save(Texture);
			return Texture;
		}

		UMaterial *MakeMaterial(const FString &Name, UTexture *Texture) const
		{
			UMaterial *Material = NewObject<UMaterial>(NewPackage(Name), *Name, RF_Public | RF_Standalone);
			UMaterialExpressionTextureSample *Sample = NewObject<UMaterialExpressionTextureSample>(Material);
			Sample->Texture = Texture;
			Sample->Material = Material;
			Material->GetExpressionCollection().AddExpression(Sample);
			Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Sample);
			Material->PostEditChange();
			Save(Material);
			return Material;
		}

		UBlueprint *MakeBlueprint(const FString &Name, UClass *Parent) const
		{
			UBlueprint *Blueprint = FKismetEditorUtilities::CreateBlueprint(Parent, NewPackage(Name), *Name, BPTYPE_Normal,
																			UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			Save(Blueprint);
			return Blueprint;
		}

		UWorld *MakeMap(const FString &Name, UClass *ActorClass) const
		{
			UWorld *World = UWorld::CreateWorld(EWorldType::Inactive, false, *Name, NewPackage(Name));
			World->SetFlags(RF_Public | RF_Standalone);
			World->SpawnActor<AActor>(ActorClass);
			Save(World);
			return World;
		}

		const FString Id;
		const FString Root;
		const FString Destination;
		const FString Directory;
	};

	UTexture *GetTexture(const UMaterial *Material)
	{
		return Material ? CastChecked<UMaterialExpressionTextureSample>(Material->GetExpressions()[0])->Texture.Get() : nullptr;
	}

	void SetObjectVariable(UBlueprint *Blueprint, FName Name, UObject *Value)
	{
		UClass *Class = Blueprint->GeneratedClass;
		FObjectPropertyBase *Property = FindFProperty<FObjectPropertyBase>(Class, Name);
		check(Property);
		Property->SetObjectPropertyValue_InContainer(Class->GetDefaultObject(), Value);
	}

	UObject *GetObjectVariable(const UBlueprint *Blueprint, FName Name)
	{
		const FObjectPropertyBase *Property = FindFProperty<FObjectPropertyBase>(Blueprint->GeneratedClass, Name);
		return Property ? Property->GetObjectPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject()) : nullptr;
	}

	FEdGraphPinType PinType(FName Category, UClass *Class)
	{
		return FEdGraphPinType(Category, NAME_None, Class, EPinContainerType::None, false, FEdGraphTerminalType());
	}

	template <typename NodeType>
	NodeType *AddNode(UBlueprint *Blueprint, TFunctionRef<void(NodeType &)> Setup = [](NodeType &) {})
	{
		UEdGraph *Graph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
		NodeType *Node = NewObject<NodeType>(Graph);
		Graph->AddNode(Node);
		Node->CreateNewGuid();
		Setup(*Node);
		Node->AllocateDefaultPins();
		return Node;
	}

	UK2Node_VariableSet *FindSetNode(const UBlueprint *Blueprint)
	{
		TArray<UK2Node_VariableSet *> Nodes;
		FBlueprintEditorUtils::GetAllNodesOfClass(Blueprint, Nodes);
		return Nodes.Num() > 0 ? Nodes[0] : nullptr;
	}

	void TestNoProblems(FAutomationTestBase &Test, const FResult &Result)
	{
		for (const FText &Failure : Result.Failures)
		{
			Test.AddError(Failure.ToString());
		}
		for (const FText &Warning : Result.Warnings)
		{
			Test.AddError(Warning.ToString());
		}
	}

	bool HasCopyEntries(const FAssetData &Asset)
	{
		UContentBrowserAssetContextMenuContext *Context = NewObject<UContentBrowserAssetContextMenuContext>();
		Context->SelectedAssets = {Asset};
		const FName MenuName("ScooterUtilsTest.AssetContextMenu");
		UToolMenu *Menu = UToolMenus::Get()->RegisterMenu(MenuName);
		Menu->Context = FToolMenuContext(Context);
		FScooterUtilsCopyToProjectMenu::AddEntries(Menu);
		const bool bHasEntries = Menu->ContainsEntry("ScooterUtilsCopyToProject") && Menu->ContainsEntry("ScooterUtilsCopyToProjectWithDependencies");
		UToolMenus::Get()->RemoveMenu(MenuName);
		return bHasEntries;
	}
}

#define SCOOTER_COPY_TEST(ClassName, TestName)                                     \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, "ScooterUtils.CopyToProject." TestName, \
									 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

SCOOTER_COPY_TEST(FScooterCopyMaterialWithTextureTest, "CopiedMaterialUsesCopiedTexture")
bool FScooterCopyMaterialWithTextureTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	UMaterial *Material = Content.MakeMaterial("M_Test", Texture);

	const FResult Result = CopyAssets({Content.Find(Material)}, Content.Destination, EDependencies::Copy);
	TestNoProblems(*this, Result);

	const UMaterial *MaterialCopy = Cast<UMaterial>(Result.FindCopyOf(Material));
	const UTexture *TextureCopy = Cast<UTexture>(Result.FindCopyOf(Texture));
	if (!TestNotNull("The material was copied", MaterialCopy) || !TestNotNull("The texture was copied", TextureCopy))
	{
		return false;
	}
	TestEqual("The material is in the chosen folder", MaterialCopy->GetPathName(), Content.Destination / TEXT("M_Test.M_Test"));
	TestTrue("The copied material uses the copied texture", GetTexture(MaterialCopy) == TextureCopy);
	TestTrue("The original material still uses the original texture", GetTexture(Material) == Texture);
	TestFalse("The original material was not modified", Material->GetPackage()->IsDirty());
	TestFalse("The original texture was not modified", Texture->GetPackage()->IsDirty());
	TestFalse("The original material was not left selected", GEditor->GetSelectedObjects()->IsSelected(Material));
	TestTrue("The copy is ready to be saved", MaterialCopy->GetPackage()->IsDirty());
	TestFalse("The copy was not saved", FPackageName::DoesPackageExist(MaterialCopy->GetPackage()->GetName()));
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyWithoutDependenciesTest, "WithoutDependenciesKeepsOriginalTexture")
bool FScooterCopyWithoutDependenciesTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	UMaterial *Material = Content.MakeMaterial("M_Test", Texture);

	const FResult Result = CopyAssets({Content.Find(Material)}, Content.Destination, EDependencies::Ignore);
	TestNoProblems(*this, Result);
	TestEqual("Only the material was copied", Result.Copies.Num(), 1);
	TestTrue("The copied material uses the original texture", GetTexture(Cast<UMaterial>(Result.FindCopyOf(Material))) == Texture);
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyCountTest, "AssetsToCopyAreCountedOnce")
bool FScooterCopyCountTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Shared");
	const FAssetData First = Content.Find(Content.MakeMaterial("M_First", Texture));
	const FAssetData Second = Content.Find(Content.MakeMaterial("M_Second", Texture));

	TestEqual("The selection only", FindAssetsToCopy({First, Second}, EDependencies::Ignore).Num(), 2);
	TestEqual("An asset with a dependency", FindAssetsToCopy({First}, EDependencies::Copy).Num(), 2);
	TestEqual("A shared dependency is counted once", FindAssetsToCopy({First, Second}, EDependencies::Copy).Num(), 3);
	TestEqual("A selected dependency is counted once", FindAssetsToCopy({First, Second, Content.Find(Texture)}, EDependencies::Copy).Num(), 3);

	// The registry only knows saved dependencies, and tests don't save to /Game, so mount a folder there for one that is.
	const FString ProjectFolder = Content.Destination / TEXT("Saved");
	const FString ProjectDirectory = Content.Directory / TEXT("Project");
	IFileManager::Get().MakeDirectory(*ProjectDirectory, true);
	FPackageName::RegisterMountPoint(ProjectFolder + TEXT("/"), ProjectDirectory + TEXT("/"));
	ON_SCOPE_EXIT
	{
		FPackageName::UnRegisterMountPoint(ProjectFolder + TEXT("/"), ProjectDirectory + TEXT("/"));
		IAssetRegistry::GetChecked().RemovePath(ProjectFolder);
	};
	const FString ProjectPackage = ProjectFolder / TEXT("T_Project");
	UTexture2D *ProjectTexture = NewObject<UTexture2D>(CreatePackage(*ProjectPackage), "T_Project", RF_Public | RF_Standalone);
	const FColor Pixel = FColor::Red;
	ProjectTexture->Source.Init(1, 1, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8 *>(&Pixel));
	Content.Save(ProjectTexture);
	const FAssetData UsesProject = Content.Find(Content.MakeMaterial("M_UsesProject", ProjectTexture));
	TArray<FName> Dependencies;
	IAssetRegistry::GetChecked().GetDependencies(UsesProject.PackageName, Dependencies);
	TestTrue("The material depends on a project asset", Dependencies.Contains(FName(ProjectPackage)));
	TestEqual("Project assets aren't counted", FindAssetsToCopy({UsesProject}, EDependencies::Copy).Num(), 1);
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyConfirmTest, "ConfirmsBeforeCopyingDependencies")
bool FScooterCopyConfirmTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	const FAssetData TextureAsset = Content.Find(Texture);
	const FAssetData MaterialAsset = Content.Find(Content.MakeMaterial("M_Test", Texture));

	TArray<int32> Asked;
	const auto Copy = [&](TConstArrayView<FAssetData> Assets, EDependencies Dependencies, bool bAnswer)
	{
		Asked.Reset();
		return CopyAssets(Assets, Content.Destination, Dependencies, [&Asked, bAnswer](int32 NumAssets)
						  { Asked.Add(NumAssets); return bAnswer; });
	};

	const FResult Cancelled = Copy({MaterialAsset}, EDependencies::Copy, false);
	TestEqual("The total is confirmed once", Asked, TArray<int32>{2});
	TestTrue("Cancelling is reported to the caller", Cancelled.bCancelled);
	TestEqual("Cancelling copies nothing", Cancelled.Copies.Num(), 0);
	TestNull("Cancelling creates no package", FindPackage(nullptr, *(Content.Destination / TEXT("M_Test"))));

	const FResult Confirmed = Copy({MaterialAsset}, EDependencies::Copy, true);
	TestNoProblems(*this, Confirmed);
	TestEqual("The confirmed number is copied", Confirmed.Copies.Num(), Asked.Num() == 1 ? Asked[0] : -1);

	TestEqual("An asset without dependencies is copied", Copy({TextureAsset}, EDependencies::Copy, false).Copies.Num(), 1);
	TestEqual("It needs no confirmation", Asked.Num(), 0);
	Copy({MaterialAsset, TextureAsset}, EDependencies::Copy, false);
	TestEqual("Dependencies that are already selected need no confirmation", Asked.Num(), 0);
	Copy({MaterialAsset}, EDependencies::Ignore, false);
	TestEqual("Copying without dependencies needs no confirmation", Asked.Num(), 0);

	const FString Unsaved = FScooterUtilsCopyToProjectMenu::GetConfirmationText(37, "/Game/Folder", false).ToString();
	const FString Saved = FScooterUtilsCopyToProjectMenu::GetConfirmationText(37, "/Game/Folder", true).ToString();
	TestTrue("The confirmation has the count and the folder", Unsaved.Contains(TEXT("37")) && Unsaved.Contains(TEXT("/Game/Folder")));
	TestFalse("It doesn't mention saving when copies stay unsaved", Unsaved.Contains(TEXT("saved immediately")));
	TestTrue("It does when they are saved", Saved.Contains(Unsaved) && Saved.Contains(TEXT("saved immediately")));
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyRemainingReferencesTest, "RemainingReferencesAreFound")
bool FScooterCopyRemainingReferencesTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	UMaterial *Material = Content.MakeMaterial("M_Test", Texture);
	UBlueprint *Blueprint = Content.MakeBlueprint("BP_Actor", AActor::StaticClass());
	UBlueprint *Child = Content.MakeBlueprint("BP_Child", Blueprint->GeneratedClass);
	UWorld *World = Content.MakeMap("L_Test", Blueprint->GeneratedClass);

	const auto CountUnlinked = [&Content](TConstArrayView<UObject *> Sources)
	{
		TArray<FAssetData> Assets;
		for (const UObject *Source : Sources)
		{
			Assets.Add(Content.Find(Source));
		}
		return FindRemainingReferences(CopyAssets(Assets, Content.Destination, EDependencies::Ignore).Copies).Num();
	};
	TestEqual("A copied material that uses the original texture", CountUnlinked({Material, Texture}), 1);
	TestEqual("A copied Blueprint with the original parent", CountUnlinked({Child, Blueprint}), 1);
	TestEqual("A copied map with an actor of the original Blueprint", CountUnlinked({World, Blueprint}), 1);
	TestEqual("Unrelated copies", CountUnlinked({Material, Blueprint}), 0);
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyNeverOverwritesTest, "NameCollisionNeverOverwrites")
bool FScooterCopyNeverOverwritesTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	const FAssetData Asset = Content.Find(Texture);

	const TWeakObjectPtr<UObject> First = CopyAssets({Asset}, Content.Destination, EDependencies::Ignore).FindCopyOf(Texture);
	const TWeakObjectPtr<UObject> Second = CopyAssets({Asset}, Content.Destination, EDependencies::Ignore).FindCopyOf(Texture);
	if (!TestTrue("Both copies exist", First.IsValid() && Second.IsValid()))
	{
		return false;
	}
	TestEqual("The first copy keeps the name", First->GetPathName(), Content.Destination / TEXT("T_Test.T_Test"));
	TestEqual("The second copy is numbered", Second->GetPathName(), Content.Destination / TEXT("T_Test1.T_Test1"));

	const FString Unloaded = Content.Root / TEXT("OnDiskOnly");
	FFileHelper::SaveStringToFile(TEXT(""), *(Content.Directory / TEXT("OnDiskOnly.uasset")));
	TestEqual("A file the editor hasn't discovered yet is not overwritten", MakeUnusedPackageName(Content.Root, TEXT("OnDiskOnly"), false), Unloaded + TEXT("1"));
	FFileHelper::SaveStringToFile(TEXT(""), *(Content.Directory / TEXT("Map_BuiltData.uasset")));
	TestEqual("A map doesn't take over another map's lighting", MakeUnusedPackageName(Content.Root, TEXT("Map"), true), Content.Root / TEXT("Map1"));
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyBlueprintTest, "CopiedBlueprintUsesCopiedParentAndAssets")
bool FScooterCopyBlueprintTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	UBlueprint *Parent = Content.MakeBlueprint("BP_Parent", AActor::StaticClass());
	UBlueprint *Child = Content.MakeBlueprint("BP_Child", Parent->GeneratedClass);
	FBlueprintEditorUtils::AddMemberVariable(Child, "Hard", PinType(UEdGraphSchema_K2::PC_Object, UTexture2D::StaticClass()));
	FBlueprintEditorUtils::AddMemberVariable(Child, "Soft", PinType(UEdGraphSchema_K2::PC_SoftObject, UTexture2D::StaticClass()));
	FKismetEditorUtilities::CompileBlueprint(Child);
	SetObjectVariable(Child, "Hard", Texture);
	SetObjectVariable(Child, "Soft", Texture);
	AddNode<UK2Node_VariableSet>(Child, [](UK2Node_VariableSet &Node)
								 { Node.VariableReference.SetSelfMember("Soft"); })
		->FindPinChecked(FName("Soft"))
		->DefaultValue = Texture->GetPathName();
	FKismetEditorUtilities::CompileBlueprint(Child);
	Content.Save(Child);

	const FResult Result = CopyAssets({Content.Find(Child)}, Content.Destination, EDependencies::Copy);
	TestNoProblems(*this, Result);

	const UBlueprint *ParentCopy = Cast<UBlueprint>(Result.FindCopyOf(Parent));
	const UBlueprint *ChildCopy = Cast<UBlueprint>(Result.FindCopyOf(Child));
	const UObject *TextureCopy = Result.FindCopyOf(Texture);
	if (!TestTrue("The Blueprint, its parent and its texture were copied", ParentCopy && ChildCopy && TextureCopy))
	{
		return false;
	}
	TestTrue("The copy's parent class is the copied parent", ChildCopy->ParentClass == ParentCopy->GeneratedClass);
	TestTrue("The copy's class derives from the copied parent", ChildCopy->GeneratedClass->GetSuperClass() == ParentCopy->GeneratedClass);
	TestTrue("A reference points at the copy", GetObjectVariable(ChildCopy, "Hard") == TextureCopy);
	TestTrue("A soft reference points at the copy", GetObjectVariable(ChildCopy, "Soft") == TextureCopy);
	if (const UK2Node_VariableSet *Node = FindSetNode(ChildCopy); TestNotNull("The node was copied", Node))
	{
		TestEqual("A reference in a node's default value points at the copy", Node->FindPinChecked(FName("Soft"))->DefaultValue, TextureCopy->GetPathName());
	}
	TestEqual("The original keeps its node's default value", FindSetNode(Child)->FindPinChecked(FName("Soft"))->DefaultValue, Texture->GetPathName());
	TestTrue("The original keeps its parent", Child->GeneratedClass->GetSuperClass() == Parent->GeneratedClass);
	TestTrue("The original keeps its reference", GetObjectVariable(Child, "Hard") == Texture);
	TestFalse("The original was not modified", Child->GetPackage()->IsDirty() || Parent->GetPackage()->IsDirty());
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyCircularTest, "BlueprintsThatUseEachOther")
bool FScooterCopyCircularTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UBlueprint *Manager = Content.MakeBlueprint("BP_Manager", AActor::StaticClass());
	UBlueprint *Brush = Content.MakeBlueprint("BP_Brush", AActor::StaticClass());
	FBlueprintEditorUtils::AddMemberVariable(Brush, "Manager", PinType(UEdGraphSchema_K2::PC_Object, Manager->GeneratedClass));
	FBlueprintEditorUtils::SetBlueprintOnlyEditableFlag(Brush, "Manager", false);
	FBlueprintEditorUtils::SetBlueprintVariableMetaData(Brush, "Manager", nullptr, FBlueprintMetadata::MD_ExposeOnSpawn, TEXT("true"));
	FKismetEditorUtilities::CompileBlueprint(Brush);

	// The manager spawns a brush and tells it that it's its manager.
	const UEdGraphSchema_K2 *Schema = GetDefault<UEdGraphSchema_K2>();
	UK2Node_CustomEvent *Event = AddNode<UK2Node_CustomEvent>(Manager, [](UK2Node_CustomEvent &Node)
															  { Node.CustomFunctionName = "SpawnBrush"; });
	UK2Node_Self *Self = AddNode<UK2Node_Self>(Manager);
	UK2Node_SpawnActorFromClass *Spawn = AddNode<UK2Node_SpawnActorFromClass>(Manager);
	Spawn->GetClassPin()->DefaultObject = Brush->GeneratedClass;
	Spawn->PinDefaultValueChanged(Spawn->GetClassPin());
	Schema->SplitPin(Spawn->FindPinChecked(FName("SpawnTransform")));
	UEdGraphPin *ManagerPin = Spawn->FindPin(FName("Manager"));
	const bool bConnected = ManagerPin && Schema->TryCreateConnection(Self->FindPinChecked(UEdGraphSchema_K2::PN_Self), ManagerPin) &&
							Schema->TryCreateConnection(Event->FindPinChecked(UEdGraphSchema_K2::PN_Then), Spawn->GetExecPin());
	FKismetEditorUtilities::CompileBlueprint(Manager);
	Content.Save(Manager);
	Content.Save(Brush);
	if (!TestTrue("The originals compile", bConnected && Manager->Status == BS_UpToDate && Brush->Status == BS_UpToDate))
	{
		return false;
	}

	for (const UBlueprint *Selected : {Manager, Brush})
	{
		const FResult Result = CopyAssets({Content.Find(Selected)}, Content.Destination, EDependencies::Copy);
		TestNoProblems(*this, Result);
		const UBlueprint *ManagerCopy = Cast<UBlueprint>(Result.FindCopyOf(Manager));
		const UBlueprint *BrushCopy = Cast<UBlueprint>(Result.FindCopyOf(Brush));
		if (TestTrue("Both were copied", ManagerCopy && BrushCopy))
		{
			TestTrue("The copied brush uses the copied manager", FindFProperty<FObjectPropertyBase>(BrushCopy->GeneratedClass, "Manager")->PropertyClass == ManagerCopy->GeneratedClass);
			TArray<UK2Node_SpawnActorFromClass *> SpawnNodes;
			FBlueprintEditorUtils::GetAllNodesOfClass(ManagerCopy, SpawnNodes);
			TestTrue("The copied manager spawns the copied brush", SpawnNodes.Num() == 1 && SpawnNodes[0]->GetClassPin()->DefaultObject == BrushCopy->GeneratedClass);
		}
	}
	return true;
}

SCOOTER_COPY_TEST(FScooterCopySubmixTest, "SubmixCopyLeavesParentClean")
bool FScooterCopySubmixTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	USoundSubmix *Parent = NewObject<USoundSubmix>(Content.NewPackage("SM_Parent"), "SM_Parent", RF_Public | RF_Standalone);
	USoundSubmix *Child = NewObject<USoundSubmix>(Content.NewPackage("SM_Child"), "SM_Child", RF_Public | RF_Standalone);
	Child->SetParentSubmix(Parent, false);
	Content.Save(Parent);
	Content.Save(Child);

	TestNoProblems(*this, CopyAssets({Content.Find(Child)}, Content.Destination, EDependencies::Ignore));
	TestFalse("The original parent isn't marked as changed", Parent->GetPackage()->IsDirty());
	TestTrue("The original parent keeps only its own child", Parent->ChildSubmixes.Num() == 1 && Parent->ChildSubmixes[0] == Child);
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyMapTest, "CopiedMapUsesCopiedBlueprints")
bool FScooterCopyMapTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UBlueprint *Blueprint = Content.MakeBlueprint("BP_Actor", AActor::StaticClass());
	UWorld *World = Content.MakeMap("L_Test", Blueprint->GeneratedClass);
	const AActor *Actor = World->PersistentLevel->Actors.Last();
	const FString Label = Actor->GetActorLabel();

	const FResult Result = CopyAssets({Content.Find(World)}, Content.Destination, EDependencies::Copy);
	TestNoProblems(*this, Result);

	const UWorld *WorldCopy = Cast<UWorld>(Result.FindCopyOf(World));
	const UBlueprint *BlueprintCopy = Cast<UBlueprint>(Result.FindCopyOf(Blueprint));
	if (!TestTrue("The map and its Blueprint were copied", WorldCopy && BlueprintCopy))
	{
		return false;
	}
	int32 NumCopied = 0;
	for (const AActor *Copied : WorldCopy->PersistentLevel->Actors)
	{
		NumCopied += Copied && Copied->GetClass() == BlueprintCopy->GeneratedClass && Copied->GetActorLabel() == Label;
	}
	TestEqual("The copied map's actor is made from the copied Blueprint", NumCopied, 1);
	TestTrue("The original map's actor is untouched", IsValid(Actor) && Actor->GetClass() == Blueprint->GeneratedClass);
	TestFalse("The original map was not modified", World->GetPackage()->IsDirty());
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyDataTableTest, "CopiedDataTableUsesCopiedStructAndAssets")
bool FScooterCopyDataTableTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	UUserDefinedStruct *Struct = FStructureEditorUtils::CreateUserDefinedStruct(Content.NewPackage("S_Row"), "S_Row", RF_Public | RF_Standalone);
	FStructureEditorUtils::AddVariable(Struct, PinType(UEdGraphSchema_K2::PC_Object, UTexture2D::StaticClass()));
	const FGuid Variable = FStructureEditorUtils::GetVarDesc(Struct).Last().VarGuid;
	FStructureEditorUtils::ChangeVariableDefaultValue(Struct, Variable, Texture->GetPathName());
	Content.Save(Struct);

	const auto FindTextureProperty = [](const UScriptStruct *Row) -> const FObjectPropertyBase *
	{
		for (TFieldIterator<FObjectPropertyBase> It(Row); It; ++It)
		{
			return *It;
		}
		return nullptr;
	};

	UDataTable *Table = NewObject<UDataTable>(Content.NewPackage("DT_Test"), "DT_Test", RF_Public | RF_Standalone);
	Table->RowStruct = Struct;
	Table->CreateTableFromJSONString(FString::Printf(TEXT("[{\"Name\":\"Row\",\"%s\":\"%s\"}]"),
													 *FindTextureProperty(Struct)->GetAuthoredName(), *FSoftObjectPath(Texture).ToString()));
	Content.Save(Table);

	const FResult Result = CopyAssets({Content.Find(Table)}, Content.Destination, EDependencies::Copy);
	TestNoProblems(*this, Result);

	const UDataTable *TableCopy = Cast<UDataTable>(Result.FindCopyOf(Table));
	const UObject *TextureCopy = Result.FindCopyOf(Texture);
	if (!TestTrue("The table, its struct and its texture were copied", TableCopy && TextureCopy && Result.FindCopyOf(Struct)))
	{
		return false;
	}
	TestTrue("The copy uses the copied struct", TableCopy->RowStruct == Result.FindCopyOf(Struct));
	const FStructVariableDescription *CopiedVariable = FStructureEditorUtils::GetVarDescByGuid(Cast<UUserDefinedStruct>(Result.FindCopyOf(Struct)), Variable);
	TestTrue("The copied struct's default value is the copied texture", CopiedVariable && CopiedVariable->DefaultValue.Contains(TextureCopy->GetPathName()));
	const uint8 *Row = TableCopy->FindRowUnchecked("Row");
	const uint8 *OriginalRow = Table->FindRowUnchecked("Row");
	if (TestTrue("The rows were copied", Row && OriginalRow))
	{
		TestTrue("The copy's row uses the copied texture", FindTextureProperty(TableCopy->RowStruct)->GetObjectPropertyValue_InContainer(Row) == TextureCopy);
		TestTrue("The original's row uses the original texture", FindTextureProperty(Struct)->GetObjectPropertyValue_InContainer(OriginalRow) == Texture);
	}
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyEngineContentTest, "EngineContent")
bool FScooterCopyEngineContentTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UStaticMesh *Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterial *Grid = LoadObject<UMaterial>(nullptr, TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
	const bool bGridWasRooted = Grid->IsRooted();

	const FResult Result = CopyAssets({FAssetData(Cube), FAssetData(Grid)}, Content.Destination, EDependencies::Copy);
	TestNoProblems(*this, Result);

	const UStaticMesh *CubeCopy = Cast<UStaticMesh>(Result.FindCopyOf(Cube));
	if (!TestNotNull("The mesh was copied", CubeCopy) || !TestNotNull("The material was copied", Result.FindCopyOf(Grid)))
	{
		return false;
	}
	TestTrue("The copied mesh uses the copied material", CubeCopy->GetMaterial(0) == Result.FindCopyOf(Cube->GetMaterial(0)));
	TestTrue("The original mesh's material is still Engine content", Cube->GetMaterial(0)->GetPathName().StartsWith(TEXT("/Engine/")));
	TestFalse("The originals were not modified", Cube->GetPackage()->IsDirty() || Grid->GetPackage()->IsDirty());
	TestEqual("The original material is still protected from garbage collection", Grid->IsRooted(), bGridWasRooted);
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyRefusesTest, "OnlyEngineAndPluginAssetsIntoGame")
bool FScooterCopyRefusesTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	const FTestContent Content;
	UTexture2D *Texture = Content.MakeTexture("T_Test");
	const FAssetData Asset = Content.Find(Texture);

	TestTrue("Plugin assets can be copied", IsCopyable(Asset));
	TestFalse("Project assets can't", IsCopyablePackage("/Game/Anything"));
	TestFalse("Native classes can't", IsCopyable(FAssetData(AActor::StaticClass())));

	TestFalse("Actors saved outside their map can't", IsCopyablePackage("/Engine/__ExternalActors__/Maps/Templates/OpenWorld/0/03/Actor"));
	TestFalse("Objects saved outside their map can't", IsCopyablePackage("/Engine/__ExternalObjects__/Maps/Templates/OpenWorld/0/03/Object"));

	const FResult Outside = CopyAssets({Asset}, TEXT("/Engine/Copies"), EDependencies::Ignore);
	TestEqual("Nothing is copied outside /Game", Outside.Copies.Num(), 0);
	TestEqual("It's reported", Outside.Failures.Num(), 1);

	AddExpectedError(TEXT("Missing"), EAutomationExpectedErrorFlags::Contains, 0);
	const FAssetData Missing(FName(Content.Root / TEXT("Missing")), FName(Content.Root), "Missing", UTexture2D::StaticClass()->GetClassPathName());
	const FResult Partial = CopyAssets({Missing, Asset}, Content.Destination, EDependencies::Ignore);
	TestEqual("An asset that can't be loaded is reported", Partial.Failures.Num(), 1);
	TestNotNull("The other assets are still copied", Partial.FindCopyOf(Texture));
	return true;
}

SCOOTER_COPY_TEST(FScooterCopyMenuTest, "ContextMenu")
bool FScooterCopyMenuTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsCopyToProjectTest;
	// Generating the real menu would run other plugins' extensions, which need a real Content Browser.
	TestNotNull("The actions are registered in the asset context menu", UToolMenus::Get()->ExtendMenu("ContentBrowser.AssetContextMenu")->FindSection("ScooterUtilsCopyToProject"));
	TestTrue("Engine assets have the actions", HasCopyEntries(FAssetData(LoadObject<UObject>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))));
	TestFalse("Project assets don't", HasCopyEntries(FAssetData("/Game/Thing", "/Game", "Thing", UStaticMesh::StaticClass()->GetClassPathName())));
	return true;
}

#endif
