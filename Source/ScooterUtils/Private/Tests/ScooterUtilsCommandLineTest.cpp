// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Misc/Parse.h"
#include "ScooterUtilsCommandLine.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsRestartOptions.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsKeepArgumentsTest, "ScooterUtils.Restart.KeepsOtherArguments",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsKeepArgumentsTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsCommandLine;

	TestEqual("An option is added to an empty command line", AddOptions(TEXT(""), TEXT("-log")), TEXT("-log"));
	TestEqual("Quoted values and tokens survive",
			  AddOptions(TEXT("/Game/Maps/Test -ExecCmds=\"stat fps, stat unit\" \"-abslog=C:/My Logs/a.log\" -log=b.log"), TEXT("-log")),
			  TEXT("/Game/Maps/Test -ExecCmds=\"stat fps, stat unit\" \"-abslog=C:/My Logs/a.log\" -log=b.log -log"));
	TestEqual("An option already there isn't repeated", AddOptions(TEXT("-LOG -foo"), TEXT("-log")), TEXT("-foo -log"));
	TestEqual("A new value replaces the old one", AddOptions(TEXT("-culture=fr -foo"), TEXT("-culture=de")), TEXT("-foo -culture=de"));
	TestEqual("Config overrides of different keys are all kept",
			  AddOptions(TEXT("-ini:Engine:[/Script/A.B]:C=1"), TEXT("-ini:Engine:[/Script/A.B]:D=2")),
			  TEXT("-ini:Engine:[/Script/A.B]:C=1 -ini:Engine:[/Script/A.B]:D=2"));
	TestEqual("A favorite's map replaces the current map", AddOptions(TEXT("/Game/A -foo"), TEXT("/Game/B")), TEXT("-foo /Game/B"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsRhiOptionsTest, "ScooterUtils.Restart.OneRHI",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsRhiOptionsTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsCommandLine;

	// The engine exits with a fatal error when it's given more than one RHI.
	TestEqual("A new RHI replaces the old one", AddOptions(TEXT("-d3d12 -foo"), TEXT("-dx11")), TEXT("-foo -dx11"));
	TestEqual("The old RHI's feature level goes with it", AddOptions(TEXT("-dx12 -sm6 -foo"), TEXT("-dx11")), TEXT("-foo -dx11"));
	TestEqual("A new feature level keeps the RHI", AddOptions(TEXT("-dx12 -sm6"), TEXT("-sm5")), TEXT("-dx12 -sm5"));
	TestEqual("An RHI and feature level can be added together", AddOptions(TEXT("-vulkan"), TEXT("-sm6 -dx12")), TEXT("-sm6 -dx12"));
	TestEqual("The last of two RHIs in one favorite wins", AddOptions(TEXT(""), TEXT("-dx11 -vulkan")), TEXT("-vulkan"));
	TestEqual("Removing one RHI option removes any of them", RemoveOption(TEXT("-vulkan -sm5 -foo"), TEXT("-dx11")), TEXT("-foo"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsRestartProjectTest, "ScooterUtils.Restart.ProjectNotRepeated",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsRestartProjectTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsCommandLine;

	TestEqual("Project file", RemoveProject(TEXT("\"C:/My Projects/Game.uproject\" -foo"), TEXT("Game")), TEXT("-foo"));
	TestEqual("Project name", RemoveProject(TEXT("Game /Game/Map -foo"), TEXT("Game")), TEXT("/Game/Map -foo"));
	TestEqual("Project option", RemoveProject(TEXT("-foo -project=\"C:/My Projects/Game.uproject\""), TEXT("Game")), TEXT("-foo"));
	TestEqual("Arguments from the environment", RemoveProject(TEXT("-foo -EnvAfterHere -bar"), TEXT("Game")), TEXT("-foo"));
	TestEqual("A favorite can't bring its own project", AddOptions(TEXT("-foo"), TEXT("Other.uproject -log")), TEXT("-foo -log"));
	TestEqual("Switching project drops the old project's map", RemoveProjectAndMap(TEXT("/Game/Map -log"), TEXT("Game")), TEXT("-log"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsRestartEntriesTest, "ScooterUtils.Restart.Entries",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsRestartEntriesTest::RunTest(const FString& Parameters)
{
	auto GetCommandLines = [](const TArray<FScooterUtilsRestartEntry>& Entries)
	{
		TMap<FName, FString> CommandLines;
		for (const FScooterUtilsRestartEntry& Entry : Entries)
		{
			CommandLines.Add(Entry.Name, Entry.CommandLine);
		}
		return CommandLines;
	};

	const TMap<FName, FString> Plain = GetCommandLines(FScooterUtilsRestartOptions::GetBuiltInEntries(TEXT("-foo")));
	TestEqual("Log window", Plain.FindRef("RestartWithLog"), TEXT("-foo -log"));
	TestFalse("Nothing to turn off", Plain.Contains("RestartWithoutLog"));

	const TMap<FName, FString> Changed = GetCommandLines(FScooterUtilsRestartOptions::GetBuiltInEntries(TEXT("-foo -log -dx11 -LiveCoding=false")));
	TestEqual("The log window can be turned off again", Changed.FindRef("RestartWithoutLog"), TEXT("-foo -dx11 -LiveCoding=false"));

#if PLATFORM_WINDOWS
	TestEqual("DX11", Plain.FindRef("RestartDX11"), TEXT("-foo -dx11"));
	TestEqual("DX12", Plain.FindRef("RestartDX12"), TEXT("-foo -dx12"));
	TestEqual("Vulkan", Plain.FindRef("RestartVulkan"), TEXT("-foo -vulkan"));
	TestFalse("No RHI to undo", Plain.Contains("RestartDefaultRHI"));
	TestEqual("The RHI can be undone", Changed.FindRef("RestartDefaultRHI"), TEXT("-foo -log -LiveCoding=false"));

	bool bLiveCoding = true;
	TestTrue("The engine can read the Live Coding option", FParse::Bool(*Plain.FindRef("RestartWithoutLiveCoding"), TEXT("-LiveCoding="), bLiveCoding));
	TestFalse("Live Coding is off", bLiveCoding);
	TestEqual("Live Coding can be restored", Changed.FindRef("RestartDefaultLiveCoding"), TEXT("-foo -log -dx11"));

	const TMap<FName, FString> Forced = GetCommandLines(FScooterUtilsRestartOptions::GetBuiltInEntries(TEXT("-LiveCoding")));
	TestEqual("Forced Live Coding can be turned off", Forced.FindRef("RestartWithoutLiveCoding"), TEXT("-LiveCoding=false"));
#endif

	const TArray<FScooterUtilsRestartEntry> Favorites = FScooterUtilsRestartOptions::GetFavoriteEntries(TEXT("-dx12 -foo"), {{TEXT("Old GPU"), TEXT(" -dx11 -log ")}, {TEXT("Empty"), TEXT(" ")}, {TEXT(""), TEXT("-bar")}});
	if (TestEqual("Favorites without arguments are left out", Favorites.Num(), 2))
	{
		TestEqual("Favorite name", Favorites[0].Label.ToString(), TEXT("Old GPU"));
		TestEqual("Favorite command line", Favorites[0].CommandLine, TEXT("-foo -dx11 -log"));
		TestEqual("An unnamed favorite shows its arguments", Favorites[1].Label.ToString(), TEXT("-bar"));
		TestNotEqual("Favorites have their own menu names", Favorites[0].Name, Favorites[1].Name);
	}

	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Restart with Options is in the menu", Menu->ContainsEntry("RestartWithOptions"));
	UToolMenu* SubMenu = UToolMenus::Get()->GenerateSubMenu(Menu, "RestartWithOptions");
	TestTrue("Restart with Options lists its choices", SubMenu && SubMenu->ContainsEntry("EditLaunchOptions"));
	return true;
}

#endif
