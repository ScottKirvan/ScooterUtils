// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsRunScript.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsScriptEntriesTest, "ScooterUtils.RunScript.Entries",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsScriptEntriesTest::RunTest(const FString& Parameters)
{
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir() / TEXT("ScooterUtilsScripts"));
	const FString Script = Folder / TEXT("build.bat");
	ON_SCOPE_EXIT
	{
		IFileManager::Get().Delete(*Script);
	};
	FFileHelper::SaveStringToFile(TEXT("rem"), *Script);

	const TMap<FString, FString> Placeholders = {{TEXT("{ProjectDir}"), Folder}, {TEXT("{ProjectName}"), TEXT("Game")}};
	const TArray<FScooterUtilsScript> Scripts = {
		{TEXT("Build It"), {TEXT("{ProjectDir}/build.bat")}, TEXT("-project={ProjectName} -out=\"{ProjectDir}/out\"")},
		{TEXT(""), {Script}, TEXT("")},
		{TEXT("No file"), {TEXT("")}, TEXT("-x")},
		{TEXT("Gone"), {Folder / TEXT("gone.bat")}, TEXT("")}};
	const TArray<FScooterUtilsScriptEntry> Entries = FScooterUtilsRunScript::GetEntries(Scripts, Placeholders);
	if (!TestEqual("Rows without a script are left out", Entries.Num(), 3))
	{
		return false;
	}

	TestEqual("Name", Entries[0].Label.ToString(), TEXT("Build It"));
	TestEqual("Placeholders in the path", Entries[0].ScriptFile, Script);
	TestEqual("Placeholders in the arguments", Entries[0].Arguments, TEXT("-project=Game -out=\"") + Folder + TEXT("/out\""));
	TestTrue("The script exists", Entries[0].bExists);
	TestEqual("An unnamed script shows its file name", Entries[1].Label.ToString(), TEXT("build.bat"));
	TestFalse("A deleted script is noticed", Entries[2].bExists);
	TestEqual("The label says it's missing", Entries[2].Label.ToString(), TEXT("Gone (not found)"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsScriptPlaceholdersTest, "ScooterUtils.RunScript.Placeholders",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsScriptPlaceholdersTest::RunTest(const FString& Parameters)
{
	const TMap<FString, FString> Placeholders = FScooterUtilsRunScript::GetPlaceholders();
	const FString ProjectDir = Placeholders.FindRef(TEXT("{ProjectDir}"));
	TestTrue("{ProjectFile}", FPaths::FileExists(Placeholders.FindRef(TEXT("{ProjectFile}"))));
	TestTrue("{ProjectDir} holds the project", FPaths::FileExists(ProjectDir / Placeholders.FindRef(TEXT("{ProjectName}")) + TEXT(".uproject")));
	TestFalse("{ProjectDir} can be put in quotes", ProjectDir.EndsWith(TEXT("/")));
	TestTrue("{EngineDir}", FPaths::FileExists(Placeholders.FindRef(TEXT("{EngineDir}")) / TEXT("Build/Build.version")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsScriptCommandTest, "ScooterUtils.RunScript.Command",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsScriptCommandTest::RunTest(const FString& Parameters)
{
#if PLATFORM_WINDOWS
	const FScooterUtilsScriptCommand Batch = FScooterUtilsRunScript::GetCommand(TEXT("C:/My Scripts/build.BAT"), TEXT("\"a b\" c"));
	TestTrue("Batch files run in the command prompt", Batch.Program.EndsWith(TEXT("cmd.exe")));
	TestEqual("Batch file arguments", Batch.Arguments, TEXT("/k \"\"C:\\My Scripts\\build.BAT\" \"a b\" c\""));

	const FScooterUtilsScriptCommand PowerShell = FScooterUtilsRunScript::GetCommand(TEXT("C:/My Scripts/build.ps1"), TEXT("-x"));
	TestEqual("PowerShell scripts run in PowerShell", PowerShell.Program, TEXT("powershell.exe"));
	TestEqual("PowerShell arguments", PowerShell.Arguments, TEXT("-NoExit -File \"C:\\My Scripts\\build.ps1\" -x"));

	const FScooterUtilsScriptCommand Program = FScooterUtilsRunScript::GetCommand(TEXT("C:/Tools/tool.exe"), TEXT("-x"));
	TestEqual("Programs run directly", Program.Program, TEXT("C:\\Tools\\tool.exe"));
#endif

	const FScooterUtilsScriptCommand Unknown = FScooterUtilsRunScript::GetCommand(TEXT("C:/Tools/tool.xyz"), TEXT("-x"));
	TestTrue("Other files are opened by the system", Unknown.Program.IsEmpty());
	TestEqual("Their arguments are kept", Unknown.Arguments, TEXT("-x"));

	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	TestTrue("Run Script is in the menu", Menu->ContainsEntry("RunScript"));
	UToolMenu* SubMenu = UToolMenus::Get()->GenerateSubMenu(Menu, "RunScript");
	TestTrue("Run Script leads to the settings", SubMenu && SubMenu->ContainsEntry("EditScripts"));
	return true;
}

#endif
