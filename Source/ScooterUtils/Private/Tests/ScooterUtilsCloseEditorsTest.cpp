// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "Curves/CurveFloat.h"
#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "ScooterUtilsCloseEditors.h"
#include "ScooterUtilsMenu.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ToolMenus.h"
#include "UnrealEdMisc.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsCloseEditorsTest, "ScooterUtils.CloseEditors.ClosesAll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsCloseEditorsTest::RunTest(const FString &Parameters)
{
	// The editor's window layout is shared by every project, so opening an editor here must not change it.
	const bool bSaveLayout = FUnrealEdMisc::Get().IsSavingLayoutOnClosedAllowed();
	FUnrealEdMisc::Get().AllowSavingLayoutOnClose(false);

	UAssetEditorSubsystem *AssetEditors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	AssetEditors->OpenEditorForAsset(NewObject<UCurveFloat>(CreatePackage(TEXT("/Temp/ScooterUtilsTests/CurveA")), "CurveA", RF_Public | RF_Standalone));
	AssetEditors->OpenEditorForAsset(NewObject<UCurveFloat>(CreatePackage(TEXT("/Temp/ScooterUtilsTests/CurveB")), "CurveB", RF_Public | RF_Standalone));
	TestTrue("Given two open asset editors", AssetEditors->GetAllEditedAssets().Num() >= 2 && FScooterUtilsCloseEditors::HasOpenEditors());

	FScooterUtilsCloseEditors::CloseAll();
	TestFalse("They are both closed", FScooterUtilsCloseEditors::HasOpenEditors());

	FUnrealEdMisc::Get().AllowSavingLayoutOnClose(bSaveLayout);

	UToolMenu *Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Close All Asset Editors is in the menu", Menu->ContainsEntry("CloseAllAssetEditors"));
	return true;
}

#endif
