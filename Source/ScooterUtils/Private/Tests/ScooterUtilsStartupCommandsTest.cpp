// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsStartupCommands.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "LevelEditorViewport.h"
#include "Misc/AutomationTest.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FLevelEditorViewportClient* FindLevelViewport()
	{
		for (FLevelEditorViewportClient* Client : GEditor->GetLevelViewportClients())
		{
			if (Client && Client->IsLevelEditorClient())
			{
				return Client;
			}
		}
		return nullptr;
	}

	void HideStat(FLevelEditorViewportClient* Viewport, const TCHAR* Stat)
	{
		if (ScooterUtilsStartupCommands::IsStatShown(Viewport, Stat))
		{
			GEngine->ExecEngineStat(Viewport->GetWorld(), Viewport, Stat);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsStartupCommandsParseTest, "ScooterUtils.StartupCommands.Parsing",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsStartupCommandsParseTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsStartupCommands;
	TestEqual("Stat name", GetStatName("stat unit"), FString("unit"));
	TestEqual("Any case and spacing", GetStatName("STAT   Unit -nodisplay"), FString("Unit"));
	TestEqual("Hierarchical group", GetStatName("stat game+"), FString("game"));
	TestTrue("Not a stat command", GetStatName("r.ScreenPercentage 50").IsEmpty());
	TestTrue("A command that only starts with stat", GetStatName("statistics unit").IsEmpty());

	TestTrue("quit closes the editor", ClosesEditor("QUIT"));
	TestTrue("quit_editor closes the editor", ClosesEditor("quit_editor"));
	TestTrue("exit closes the editor", ClosesEditor("exit"));
	TestFalse("quit in an argument does not", ClosesEditor("stat quit"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsStartupCommandsGateTest, "ScooterUtils.StartupCommands.WaitsForEditor",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsStartupCommandsGateTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsStartupCommands;
	{
		FStartupGate Gate;
		TestFalse("No world", Gate.Tick(false, false, 100.0));
		TestFalse("No viewport yet", Gate.Tick(true, false, 101.0));
		TestTrue("First ready frame runs the commands", Gate.Tick(true, true, 102.0));
		TestFalse("Only once", Gate.Tick(true, true, 104.0));
	}
	{
		FStartupGate Gate;
		Gate.Tick(false, false, 0.0);
		TestFalse("The wait starts when the world exists", Gate.Tick(true, false, 1000.0));
		TestFalse("Still waiting for a viewport", Gate.Tick(true, false, 1009.0));
		TestTrue("A layout without a viewport still gets its commands", Gate.Tick(true, false, 1010.5));
		TestFalse("Only once after the wait", Gate.Tick(true, true, 1011.0));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsStartupCommandsStatTest, "ScooterUtils.StartupCommands.StatsEndUpOn",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsStartupCommandsStatTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsStartupCommands;
	FLevelEditorViewportClient* Viewport = FindLevelViewport();
	if (!TestNotNull("A level viewport is open", Viewport))
	{
		return false;
	}
	UWorld* World = Viewport->GetWorld();
	const bool bFPSWasShown = IsStatShown(Viewport, "fps");
	const bool bUnitWasShown = IsStatShown(Viewport, "unit");

	HideStat(Viewport, TEXT("unit"));
	HideStat(Viewport, TEXT("fps"));
	TestFalse("Unit starts hidden", IsStatShown(Viewport, "unit"));

	Run({"stat unit"}, World, Viewport);
	TestTrue("Listed once: on", IsStatShown(Viewport, "unit"));
	Run({"stat unit"}, World, Viewport);
	TestTrue("Run again: still on", IsStatShown(Viewport, "unit"));

	HideStat(Viewport, TEXT("unit"));
	TestEqual("The repeat is not run", Run({"stat unit", " STAT Unit "}, World, Viewport).Num(), 1);
	TestTrue("Listed twice: on", IsStatShown(Viewport, "unit"));

	// The engine stops realtime viewports, and with them stats, while the editor is in the background.
	const FText Background = FText::FromString("ScooterUtilsTest");
	Viewport->AddRealtimeOverride(false, Background);
	Run({"stat unit"}, World, Viewport);
	Viewport->RemoveRealtimeOverride(Background, false);
	TestTrue("Run while in the background: on when back", IsStatShown(Viewport, "unit"));

	SetStatShown(World, Viewport, "FPS", true);
	TestTrue("Show Viewport FPS turned the stat on", IsStatShown(Viewport, "fps"));
	Run({"stat fps"}, World, Viewport);
	TestTrue("Also listed: still on", IsStatShown(Viewport, "fps"));

	HideStat(Viewport, TEXT("unit"));
	HideStat(Viewport, TEXT("fps"));
	if (bUnitWasShown)
	{
		Run({"stat unit"}, World, Viewport);
	}
	if (bFPSWasShown)
	{
		Run({"stat fps"}, World, Viewport);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsShowViewportFPSTest, "ScooterUtils.ShowViewportFPS.FollowsSetting",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsShowViewportFPSTest::RunTest(const FString& Parameters)
{
	using namespace ScooterUtilsStartupCommands;
	FCommonViewportClient* Viewport = GetTargetViewport();
	if (!TestNotNull("A viewport is open", Viewport))
	{
		return false;
	}
	UScooterUtilsSettings* Settings = GetMutableDefault<UScooterUtilsSettings>();
	const bool bSetting = Settings->GetShowViewportFPS();
	const bool bWasShown = IsStatShown(Viewport, "FPS");

	Settings->SetShowViewportFPS(true);
	TestTrue("On", IsStatShown(Viewport, "FPS"));
	Settings->SetShowViewportFPS(true);
	TestTrue("Still on when it was already showing", IsStatShown(Viewport, "FPS"));
	Settings->SetShowViewportFPS(false);
	TestFalse("Off", IsStatShown(Viewport, "FPS"));
	Settings->SetShowViewportFPS(false);
	TestFalse("Still off when it was already hidden", IsStatShown(Viewport, "FPS"));

	FLevelEditorViewportClient* LevelViewport = FindLevelViewport();
	Settings->SetShowViewportFPS(true);
	const FText Background = FText::FromString("ScooterUtilsTest");
	LevelViewport->AddRealtimeOverride(false, Background);
	SetStatShown(LevelViewport->GetWorld(), LevelViewport, "FPS", false);
	LevelViewport->RemoveRealtimeOverride(Background, false);
	TestFalse("Turned off while in the background", LevelViewport->IsStatEnabled("FPS"));

	Settings->SetShowViewportFPS(bSetting);
	SetStatShown(GetTargetWorld(), Viewport, "FPS", bWasShown);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsStartupCommandsRunTest, "ScooterUtils.StartupCommands.RunsInOrder",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsStartupCommandsRunTest::RunTest(const FString& Parameters)
{
	int32 Value = 0;
	FAutoConsoleVariableRef Variable(TEXT("ScooterUtilsTest.StartupValue"), Value, TEXT("Automation test variable"));

	const TArray<FString> Ran = ScooterUtilsStartupCommands::Run(
		{"ScooterUtilsTest.StartupValue 1", "", "   ", "quit", "stat unit", "  ScooterUtilsTest.StartupValue 2  "},
		GEditor->GetEditorWorldContext().World(), nullptr);

	TestEqual("The last value wins", Value, 2);
	TestEqual("Blank lines, quit, and stats without a viewport are skipped", Ran.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsStartupCommandsMenuTest, "ScooterUtils.StartupCommands.MenuAction",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsStartupCommandsMenuTest::RunTest(const FString& Parameters)
{
	UToolMenu* Menu = UToolMenus::Get()->GenerateMenu(ScooterUtilsMenu::MenuName, FToolMenuContext());
	return TestTrue("Run Startup Console Commands is in the menu", Menu->ContainsEntry("RunStartupCommands"));
}

#endif
