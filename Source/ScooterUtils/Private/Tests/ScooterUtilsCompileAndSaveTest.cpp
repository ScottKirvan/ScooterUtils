// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "BlueprintEditor.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandInfo.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Interfaces/IMainFrameModule.h"
#include "K2Node_CallFunction.h"
#include "K2Node_FunctionEntry.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/ScopeExit.h"
#include "ScooterUtilsCompileAndSave.h"
#include "ScooterUtilsMenu.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ToolMenus.h"
#include "UnrealEdMisc.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UBlueprint *CreateTestBlueprint(const TCHAR *Name)
	{
		// /Temp is saved under the project's Saved folder.
		UPackage *Package = CreatePackage(*FString::Printf(TEXT("/Temp/ScooterUtilsTests/%s"), Name));
		return FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), Package, Name, BPTYPE_Normal);
	}

	/** Makes the construction script call a function that doesn't exist. */
	void BreakBlueprint(UBlueprint *Blueprint)
	{
		UEdGraph *Graph = FBlueprintEditorUtils::FindUserConstructionScript(Blueprint);
		TArray<UK2Node_FunctionEntry *> Entries;
		Graph->GetNodesOfClass(Entries);

		FGraphNodeCreator<UK2Node_CallFunction> Creator(*Graph);
		UK2Node_CallFunction *Call = Creator.CreateNode();
		Call->SetFromFunction(AActor::StaticClass()->FindFunctionByName(TEXT("K2_DestroyActor")));
		Creator.Finalize();
		Entries[0]->FindPinChecked(UEdGraphSchema_K2::PN_Then)->MakeLinkTo(Call->GetExecPin());
		Call->FunctionReference.SetExternalMember("ScooterUtilsNoSuchFunction", AActor::StaticClass());
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsCompileAndSaveTest, "ScooterUtils.CompileAndSave.OnlySavesWhenCompiled",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsCompileAndSaveTest::RunTest(const FString &Parameters)
{
	// The editor's window layout is shared by every project, so opening an editor here must not change it.
	const bool bSaveLayout = FUnrealEdMisc::Get().IsSavingLayoutOnClosedAllowed();
	FUnrealEdMisc::Get().AllowSavingLayoutOnClose(false);

	// The engine refuses to save in an -unattended editor unless a script is running.
	const TGuardValue<bool> ScriptGuard(GIsRunningUnattendedScript, true);

	UBlueprint *Blueprint = CreateTestBlueprint(TEXT("BP_CompileAndSave"));
	UPackage *Package = Blueprint->GetOutermost();
	const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
	UAssetEditorSubsystem *AssetEditors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	ON_SCOPE_EXIT
	{
		AssetEditors->CloseAllEditorsForAsset(Blueprint);
		FUnrealEdMisc::Get().AllowSavingLayoutOnClose(bSaveLayout);
		Package->SetDirtyFlag(false);
		IFileManager::Get().Delete(*Filename, false, true, true);
	};

	AssetEditors->OpenEditorForAsset(Blueprint);
	FBlueprintEditor *Editor = static_cast<FBlueprintEditor *>(AssetEditors->FindEditorForAsset(Blueprint, true));
	if (!TestNotNull("The Blueprint editor opened", Editor))
	{
		return false;
	}
	TestTrue("The open Blueprint is the one being edited", FScooterUtilsCompileAndSave::FindActiveEditor() == Editor);

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	TestTrue("Given a valid Blueprint with changes, it's saved", FScooterUtilsCompileAndSave::CompileAndSave(*Editor) == EScooterUtilsCompileAndSaveResult::Saved);
	TestTrue("The Blueprint is on disk", IFileManager::Get().FileExists(*Filename));
	TestFalse("There are no unsaved changes", Package->IsDirty());

	BreakBlueprint(Blueprint);
	IFileManager::Get().Delete(*Filename, false, true, true);
	AddExpectedError(TEXT("ScooterUtilsNoSuchFunction"), EAutomationExpectedErrorFlags::Contains, 0);
	TestTrue("Given a broken Blueprint, compiling fails", FScooterUtilsCompileAndSave::CompileAndSave(*Editor) == EScooterUtilsCompileAndSaveResult::CompileFailed);
	TestFalse("The broken Blueprint isn't on disk", IFileManager::Get().FileExists(*Filename));
	TestTrue("The changes are still unsaved", Package->IsDirty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsSaveFailedTest, "ScooterUtils.CompileAndSave.ReportsFailedSave",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsSaveFailedTest::RunTest(const FString &Parameters)
{
	UBlueprint *Blueprint = CreateTestBlueprint(TEXT("BP_FailedSave"));
	Blueprint->GetOutermost()->SetDirtyFlag(true);
	const EScooterUtilsCompileAndSaveResult Result = FScooterUtilsCompileAndSave::CompileAndSave(
		*Blueprint,
		[Blueprint]()
		{ FKismetEditorUtilities::CompileBlueprint(Blueprint); },
		[]() {});
	Blueprint->GetOutermost()->SetDirtyFlag(false);
	return TestTrue("A Blueprint left unsaved is reported", Result == EScooterUtilsCompileAndSaveResult::SaveFailed);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsCompileAndSaveHotkeyTest, "ScooterUtils.CompileAndSave.Hotkey",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsCompileAndSaveHotkeyTest::RunTest(const FString &Parameters)
{
	const TSharedPtr<FUICommandInfo> Command = FInputBindingManager::Get().FindCommandInContext("ScooterUtilsBlueprint", "CompileAndSave");
	if (!TestTrue("The command is registered", Command.IsValid()))
	{
		return false;
	}
	TestNotNull("The command works in every window", IMainFrameModule::Get().GetMainFrameCommandBindings()->GetActionForCommand(Command));

	UToolMenu *Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("The command is in the menu", Menu->ContainsEntry("CompileAndSave"));

	const FInputChord DefaultChord(EModifierKey::Control | EModifierKey::Shift | EModifierKey::Alt, EKeys::C);
	TArray<TSharedPtr<FBindingContext>> Contexts;
	FInputBindingManager::Get().GetKnownInputContexts(Contexts);
	for (const TSharedPtr<FBindingContext> &Context : Contexts)
	{
		TArray<TSharedPtr<FUICommandInfo>> Commands;
		FInputBindingManager::Get().GetCommandInfosFromContext(Context->GetContextName(), Commands);
		for (const TSharedPtr<FUICommandInfo> &Other : Commands)
		{
			if (Other != Command && (Other->GetDefaultChord(EMultipleKeyBindingIndex::Primary) == DefaultChord || Other->GetDefaultChord(EMultipleKeyBindingIndex::Secondary) == DefaultChord))
			{
				AddError(FString::Printf(TEXT("The default hotkey is also used by %s.%s"), *Context->GetContextName().ToString(), *Other->GetCommandName().ToString()));
			}
		}
	}
	return true;
}

#endif
