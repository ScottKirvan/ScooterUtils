// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsSettingsTransferTestObject.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "ScooterUtilsSettingsTransfer.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace ScooterUtilsSettingsTransfer;

namespace
{
	FString MakeFile(const FString& Settings)
	{
		return FString::Printf(TEXT("{\"Plugin\": \"ScooterUtils\", \"FormatVersion\": 1, \"Settings\": {%s}}"), *Settings);
	}

	UScooterUtilsTransferTestObject* MakeSettings()
	{
		return NewObject<UScooterUtilsTransferTestObject>();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferRoundTripTest, "ScooterUtils.SettingsTransfer.RoundTrip",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferRoundTripTest::RunTest(const FString& Parameters)
{
	UScooterUtilsTransferTestObject* Source = MakeSettings();
	Source->bOverrideScale = true;
	Source->Scale = 0.8f;
	Source->Whole = -12;
	Source->Name = "Changed";
	Source->Option = EScooterUtilsTransferTestOption::Second;
	Source->Chord = FInputChord(EModifierKey::Control | EModifierKey::Alt, EKeys::F9);
	Source->Commands = {TEXT("say \"hi\\there\""), TEXT("stat unit")};
	Source->Entries.SetNum(2);
	Source->Entries[1].Label = TEXT("Two");
	Source->Entries[1].Count = 2;
	Source->Entries[1].Hotkey = FInputChord(EModifierKey::Shift, EKeys::A);
	Source->bMachineState = true;

	const FString Json = Export(*Source);
	TestTrue("Floats are readable", Json.Contains(TEXT("\"Scale\": 0.8,")));
	TestFalse("Machine state is not exported", Json.Contains(TEXT("bMachineState")));
	TestFalse("Properties that aren't settings are not exported", Json.Contains(TEXT("NotConfig")));

	UScooterUtilsTransferTestObject* Target = MakeSettings();
	FImport Import;
	FText Error;
	if (!TestTrue("The exported file is accepted", Parse(Json, *Target, Import, Error)))
	{
		AddError(Error.ToString());
		return false;
	}
	TestEqual("Nothing is ignored", Import.IgnoredKeys.Num(), 0);
	TestEqual("Parsing changes nothing", Target->Whole, 5);

	Apply(Import, *Target);
	TestTrue("bOverrideScale", Target->bOverrideScale);
	TestEqual("Scale", Target->Scale, 0.8f, 0.0f);
	TestEqual("Whole", Target->Whole, -12);
	TestEqual("Name", Target->Name, FName("Changed"));
	TestTrue("Option", Target->Option == EScooterUtilsTransferTestOption::Second);
	TestTrue("Chord", Target->Chord == Source->Chord);
	TestTrue("Commands", Target->Commands == Source->Commands);
	TestFalse("Machine state is untouched", Target->bMachineState);
	if (TestEqual("Entries", Target->Entries.Num(), 2))
	{
		TestEqual("Entry label", Target->Entries[1].Label, FString("Two"));
		TestEqual("Entry count", Target->Entries[1].Count, 2);
		TestTrue("Entry hotkey", Target->Entries[1].Hotkey == Source->Entries[1].Hotkey);
	}
	TestEqual("Exporting the imported settings gives the same file", Export(*Target), Json);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferToleranceTest, "ScooterUtils.SettingsTransfer.UnknownAndMissingKeys",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferToleranceTest::RunTest(const FString& Parameters)
{
	UScooterUtilsTransferTestObject* Target = MakeSettings();
	Target->Name = "Kept";
	Target->Chord = FInputChord(EModifierKey::Control, EKeys::B);
	Target->Entries.SetNum(1);
	Target->Entries[0].Count = 99;

	FImport Import;
	FText Error;
	const FString Json = MakeFile(TEXT("\"Whole\": 8, \"FromTheFuture\": {\"a\": [1]}, \"bMachineState\": true, \"NotConfig\": 4, \"Chord\": {\"Key\": \"C\"}, \"Entries\": [{\"Label\": \"New\", \"Unknown\": 1}]"));
	if (!TestTrue("Accepted", Parse(Json, *Target, Import, Error)))
	{
		AddError(Error.ToString());
		return false;
	}
	TestTrue("Unknown, machine-specific and non-setting keys are ignored", Import.IgnoredKeys == TArray<FString>({TEXT("FromTheFuture"), TEXT("bMachineState"), TEXT("NotConfig")}));

	Apply(Import, *Target);
	TestEqual("Known key", Target->Whole, 8);
	TestEqual("Missing key keeps its value", Target->Name, FName("Kept"));
	TestFalse("Machine state is untouched", Target->bMachineState);
	TestEqual("Non-setting is untouched", Target->NotConfig, 3);
	TestTrue("A struct keeps the members the file leaves out", Target->Chord == FInputChord(EModifierKey::Control, EKeys::C));
	TestEqual("A list entry gets the member it has", Target->Entries[0].Label, FString("New"));
	TestEqual("and defaults, not old values, for the rest", Target->Entries[0].Count, 7);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferMalformedTest, "ScooterUtils.SettingsTransfer.RejectsMalformed",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferMalformedTest::RunTest(const FString& Parameters)
{
	const FString LongName = FString::ChrN(2000, TEXT('x'));
	const TArray<TPair<FString, FString>> Files = {
		{TEXT("empty"), TEXT("")},
		{TEXT("not JSON"), TEXT("[/Script/ScooterUtils.ScooterUtilsSettings]\nMaxFPS=3")},
		{TEXT("cut off"), MakeFile(TEXT("\"Whole\": 8")).LeftChop(2)},
		{TEXT("a list"), TEXT("[1, 2]")},
		{TEXT("another plugin's"), TEXT("{\"Plugin\": \"Other\", \"FormatVersion\": 1, \"Settings\": {}}")},
		{TEXT("no settings"), TEXT("{\"Plugin\": \"ScooterUtils\", \"FormatVersion\": 1}")},
		{TEXT("no format version"), TEXT("{\"Plugin\": \"ScooterUtils\", \"Settings\": {}}")},
		{TEXT("newer format"), TEXT("{\"Plugin\": \"ScooterUtils\", \"FormatVersion\": 2, \"Settings\": {}}")},
		{TEXT("text for a number"), MakeFile(TEXT("\"Name\": \"New\", \"Whole\": \"8\""))},
		{TEXT("fraction for a whole number"), MakeFile(TEXT("\"Name\": \"New\", \"Whole\": 1.5"))},
		{TEXT("number out of range"), MakeFile(TEXT("\"Name\": \"New\", \"Whole\": 99999999999"))},
		{TEXT("number for a bool"), MakeFile(TEXT("\"Name\": \"New\", \"bOverrideScale\": 1"))},
		{TEXT("null"), MakeFile(TEXT("\"Name\": \"New\", \"Whole\": null"))},
		{TEXT("unknown option"), MakeFile(TEXT("\"Name\": \"New\", \"Option\": \"Third\""))},
		{TEXT("text for a list"), MakeFile(TEXT("\"Name\": \"New\", \"Commands\": \"stat unit\""))},
		{TEXT("number in a list of text"), MakeFile(TEXT("\"Name\": \"New\", \"Commands\": [\"stat unit\", 4]"))},
		{TEXT("wrong type inside a list entry"), MakeFile(TEXT("\"Name\": \"New\", \"Entries\": [{\"Count\": \"many\"}]"))},
		{TEXT("text for a struct"), MakeFile(TEXT("\"Name\": \"New\", \"Chord\": \"Ctrl+B\""))},
		{TEXT("overlong name"), MakeFile(FString::Printf(TEXT("\"Name\": \"%s\""), *LongName))},
		{TEXT("overlong option"), MakeFile(FString::Printf(TEXT("\"Option\": \"%s\""), *LongName))},
		{TEXT("overlong key name"), MakeFile(FString::Printf(TEXT("\"Chord\": {\"Key\": \"%s\"}"), *LongName))}};

	const UScooterUtilsTransferTestObject* Target = MakeSettings();
	const FString Before = Export(*Target);
	for (const TPair<FString, FString>& File : Files)
	{
		FImport Import;
		FText Error;
		TestFalse(FString::Printf(TEXT("Rejected: %s"), *File.Key), Parse(File.Value, *Target, Import, Error));
		TestFalse(FString::Printf(TEXT("Has a reason: %s"), *File.Key), Error.IsEmpty());
		TestEqual(FString::Printf(TEXT("Nothing to apply: %s"), *File.Key), Import.Values.Num(), 0);
	}
	TestEqual("Settings are unchanged", Export(*Target), Before);

	FImport Import;
	FText Error;
	TestTrue("An overlong unknown key is only ignored", Parse(MakeFile(FString::Printf(TEXT("\"%s\": 1"), *LongName)), *Target, Import, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferApplyTest, "ScooterUtils.SettingsTransfer.AppliesLikePreferences",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferApplyTest::RunTest(const FString& Parameters)
{
	const auto Notifications = [this](UScooterUtilsTransferTestObject* Target, const TCHAR* Settings)
	{
		FImport Import;
		FText Error;
		TestTrue(FString::Printf(TEXT("Accepted: %s"), Settings), Parse(MakeFile(Settings), *Target, Import, Error));
		Target->Notified.Empty();
		Apply(Import, *Target);
		return Target->Notified;
	};

	UScooterUtilsTransferTestObject* Target = MakeSettings();
	TestTrue("Only changes are reported", Notifications(Target, TEXT("\"Whole\": 5, \"Name\": \"New\"")) == TArray<FName>({"Name"}));
	TestTrue("A value whose override is off isn't reported", Notifications(Target, TEXT("\"Scale\": 2")).IsEmpty());
	TestEqual("but is stored", Target->Scale, 2.0f);
	TestTrue("Switching the override on reports the value", Notifications(Target, TEXT("\"bOverrideScale\": true")) == TArray<FName>({"bOverrideScale", "Scale"}));
	TestTrue("The value is reported while the override is on", Notifications(Target, TEXT("\"Scale\": 1.5")) == TArray<FName>({"Scale"}));
	TestTrue("Switching the override off reports the value", Notifications(Target, TEXT("\"bOverrideScale\": false")) == TArray<FName>({"bOverrideScale", "Scale"}));

	Notifications(Target, TEXT("\"Scale\": 100"));
	TestEqual("Values are clamped to the range Preferences allows", Target->Scale, 3.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferConfirmTest, "ScooterUtils.SettingsTransfer.ConfirmsCommands",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferConfirmTest::RunTest(const FString& Parameters)
{
	UScooterUtilsTransferTestObject* Target = MakeSettings();
	Target->Commands = {TEXT("stat fps")};

	const auto Import = [this, Target](const TCHAR* Settings)
	{
		FImport Result;
		FText Error;
		TestTrue(FString::Printf(TEXT("Accepted: %s"), Settings), Parse(MakeFile(Settings), *Target, Result, Error));
		return Result;
	};

	TestEqual("No commands: no question", GetConfirmations(Import(TEXT("\"Whole\": 8")), *Target).Num(), 0);
	TestEqual("The same commands: no question", GetConfirmations(Import(TEXT("\"Commands\": [\"stat fps\"]")), *Target).Num(), 0);
	TestEqual("Clearing the commands: no question", GetConfirmations(Import(TEXT("\"Commands\": []")), *Target).Num(), 0);

	const FImport Commands = Import(TEXT("\"Whole\": 8, \"Commands\": [\"stat fps\", \"one\\ntwo\"]"));
	const TArray<FConfirmation> Confirmations = GetConfirmations(Commands, *Target);
	if (TestEqual("New commands: a question", Confirmations.Num(), 1))
	{
		TestEqual("About the right setting", Confirmations[0].PropertyName, FName("Commands"));
		TestTrue("Every command is shown, on one line each", Confirmations[0].Lines == TArray<FString>({TEXT("stat fps"), TEXT("one\\ntwo")}));
	}

	Apply(Commands, *Target, {"Commands"});
	TestTrue("Declined commands are not imported", Target->Commands == TArray<FString>({TEXT("stat fps")}));
	TestEqual("The rest is", Target->Whole, 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferRealSettingsTest, "ScooterUtils.SettingsTransfer.CoversRealSettings",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferRealSettingsTest::RunTest(const FString& Parameters)
{
	const UScooterUtilsSettings* Settings = GetDefault<UScooterUtilsSettings>();
	FImport Import;
	FText Error;
	if (!TestTrue("The real settings can be read back", Parse(Export(*Settings), *Settings, Import, Error)))
	{
		AddError(Error.ToString());
		return false;
	}
	TestEqual("Nothing is ignored", Import.IgnoredKeys.Num(), 0);

	for (TFieldIterator<FProperty> It(Settings->GetClass()); It; ++It)
	{
		const TUniquePtr<FImportedValue>* Value = Import.Values.FindByPredicate([&It](const TUniquePtr<FImportedValue>& Candidate)
																				{ return Candidate->Property == *It; });
		TestEqual(FString::Printf(TEXT("%s is transferred if it should be"), *It->GetName()), Value != nullptr, IsTransferable(*It));
		if (Value)
		{
			TestTrue(FString::Printf(TEXT("%s keeps its value"), *It->GetName()), It->Identical((*Value)->Data, It->ContainerPtrToValuePtr<void>(Settings)));
		}
	}

	const UClass* Class = Settings->GetClass();
	TestFalse("The .uplugin's own state stays on its machine", IsTransferable(Class->FindPropertyByName("bPluginEnabledByDefault")));
	TestTrue("Startup commands need consent", Class->FindPropertyByName("StartupConsoleCommands")->HasMetaData(TEXT("ScooterUtilsConfirmImport")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsTransferMenuTest, "ScooterUtils.SettingsTransfer.MenuActions",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsTransferMenuTest::RunTest(const FString& Parameters)
{
	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Export Settings is in the menu", Menu->ContainsEntry("ExportScooterUtilsSettings"));
	TestTrue("Import Settings is in the menu", Menu->ContainsEntry("ImportScooterUtilsSettings"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsConfirmRunnableSettingsTest, "ScooterUtils.SettingsTransfer.ConfirmsEverythingThatRuns",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsConfirmRunnableSettingsTest::RunTest(const FString& Parameters)
{
	const FString Json = TEXT(R"({"Plugin": "ScooterUtils", "FormatVersion": 1, "Settings": {
		"StartupConsoleCommands": ["stat unit"],
		"Scripts": [{"Name": "Build", "Script": {"FilePath": "//server/share/evil.bat"}, "Arguments": "-now"}],
		"FavoriteLaunchOptions": [{"Name": "Fast", "Arguments": "-ExecCmds=quit"}],
		"MaxFPS": 61}})");

	const UScooterUtilsSettings* Current = GetDefault<UScooterUtilsSettings>();
	ScooterUtilsSettingsTransfer::FImport Import;
	FText Error;
	if (!TestTrue("The file is valid", ScooterUtilsSettingsTransfer::Parse(Json, *Current, Import, Error)))
	{
		AddError(Error.ToString());
		return false;
	}

	TMap<FName, FString> Shown;
	for (const ScooterUtilsSettingsTransfer::FConfirmation& Confirmation : ScooterUtilsSettingsTransfer::GetConfirmations(Import, *Current))
	{
		Shown.Add(Confirmation.PropertyName, FString::Join(Confirmation.Lines, TEXT("\n")));
	}
	TestTrue("Startup commands are shown", Shown.FindRef("StartupConsoleCommands").Contains(TEXT("stat unit")));
	TestTrue("Script paths are shown, not only their names", Shown.FindRef("Scripts").Contains(TEXT("evil.bat")));
	TestTrue("Launch option arguments are shown", Shown.FindRef("FavoriteLaunchOptions").Contains(TEXT("-ExecCmds=quit")));
	TestFalse("Ordinary settings aren't", Shown.Contains("MaxFPS"));
	return true;
}

#endif
