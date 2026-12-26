// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsRenameConfigKeyTest, "ScooterUtils.Settings.RenamedSettingKeepsValue",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsRenameConfigKeyTest::RunTest(const FString& Parameters)
{
	const TCHAR* Section = TEXT("ScooterUtilsRenameTest");
	auto Rename = [Section]()
	{ return UScooterUtilsSettings::RenameConfigKey(GEditorSettingsIni, Section, TEXT("Old"), TEXT("bNew")); };
	auto Get = [Section](const TCHAR* Key)
	{
		FString Value;
		return GConfig->GetString(Section, Key, Value, GEditorSettingsIni) ? Value : FString(TEXT("none"));
	};

	TestFalse("Nothing to rename", Rename());
	TestEqual("and nothing is added", Get(TEXT("bNew")), FString("none"));

	GConfig->SetString(Section, TEXT("Old"), TEXT("True"), GEditorSettingsIni);
	TestTrue("Renamed", Rename());
	TestEqual("The value moves", Get(TEXT("bNew")), FString("True"));
	TestEqual("The old name is gone", Get(TEXT("Old")), FString("none"));

	GConfig->SetString(Section, TEXT("Old"), TEXT("False"), GEditorSettingsIni);
	Rename();
	TestEqual("A newer value wins", Get(TEXT("bNew")), FString("True"));

	GConfig->EmptySection(Section, GEditorSettingsIni);
	GConfig->Flush(false, GEditorSettingsIni);
	return true;
}

#endif
