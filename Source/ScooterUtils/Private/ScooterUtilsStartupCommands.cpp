// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsStartupCommands.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "Editor.h"
#include "Engine/GameViewportClient.h"
#include "LevelEditorViewport.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "ToolMenus.h"
#include "UnrealClient.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsStartupCommands"

DEFINE_LOG_CATEGORY_STATIC(LogScooterUtilsStartupCommands, Log, All);

namespace
{
	const FName StartupCommandsMenuOwner("ScooterUtilsStartupCommands");

	bool HasCommands()
	{
		return GetDefault<UScooterUtilsSettings>()->StartupConsoleCommands.Num() > 0;
	}
}

UWorld *ScooterUtilsStartupCommands::GetTargetWorld()
{
	if (!GEditor)
	{
		return nullptr;
	}
	return GEditor->PlayWorld ? GEditor->PlayWorld.Get() : GEditor->GetEditorWorldContext().World();
}

// Same choice the editor makes for a stat command typed in the console.
FCommonViewportClient *ScooterUtilsStartupCommands::GetTargetViewport()
{
	if (!GEditor)
	{
		return nullptr;
	}
	if (GEditor->GameViewport && !GEditor->GameViewport->IsSimulateInEditorViewport())
	{
		return GEditor->GameViewport;
	}
	if (GLastKeyLevelEditingViewportClient)
	{
		return GLastKeyLevelEditingViewportClient;
	}
	if (GCurrentLevelEditingViewportClient)
	{
		return GCurrentLevelEditingViewportClient;
	}
	for (FLevelEditorViewportClient *Client : GEditor->GetLevelViewportClients())
	{
		if (Client && Client->IsLevelEditorClient())
		{
			return Client;
		}
	}
	return nullptr;
}

FString ScooterUtilsStartupCommands::GetStatName(const FString &Command)
{
	const TCHAR *Stream = *Command;
	FString StatName;
	if (FParse::Command(&Stream, TEXT("stat")))
	{
		FParse::Token(Stream, StatName, false);
		StatName.RemoveFromEnd(TEXT("+"));
	}
	return StatName;
}

bool ScooterUtilsStartupCommands::ClosesEditor(const FString &Command)
{
	const TCHAR *Stream = *Command;
	return FParse::Command(&Stream, TEXT("quit")) || FParse::Command(&Stream, TEXT("exit")) || FParse::Command(&Stream, TEXT("quit_editor"));
}

bool ScooterUtilsStartupCommands::IsStatShown(FCommonViewportClient *Viewport, const FString &StatName)
{
	TGuardValue<FCommonViewportClient *> StatViewport(GStatProcessingViewportClient, Viewport);
	bool bShownHere = false;
	bool bShownElsewhere = false;
	FCoreDelegates::StatCheckEnabled.Broadcast(*StatName, bShownHere, bShownElsewhere);
	return bShownHere;
}

void ScooterUtilsStartupCommands::SetStatShown(UWorld *World, FCommonViewportClient *Viewport, const FString &StatName, bool bShow)
{
	if (bShow)
	{
		if (!IsStatShown(Viewport, StatName))
		{
			GEngine->ExecEngineStat(World, Viewport, *StatName);
		}
		return;
	}

	// A stat can be on but hidden, because the viewport isn't realtime. The engine then takes one toggle to show it and another to turn it off.
	for (int32 Toggle = 0; Toggle < 2 && Viewport->IsStatEnabled(StatName); ++Toggle)
	{
		GEngine->ExecEngineStat(World, Viewport, *StatName);
	}
}

TArray<FString> ScooterUtilsStartupCommands::Run(const TArray<FString> &Commands, UWorld *World, FCommonViewportClient *Viewport)
{
	TArray<FString> Ran;
	for (const FString &Entry : Commands)
	{
		const FString Command = Entry.TrimStartAndEnd();
		if (Command.IsEmpty())
		{
			continue;
		}
		if (ClosesEditor(Command))
		{
			UE_LOG(LogScooterUtilsStartupCommands, Warning, TEXT("Skipped '%s': it would close the editor on every start."), *Command);
			continue;
		}

		const FString StatName = GetStatName(Command);
		if (StatName.IsEmpty())
		{
			UE_LOG(LogScooterUtilsStartupCommands, Log, TEXT("Running '%s'"), *Command);
			if (!GEngine->Exec(World, *Command, *GLog))
			{
				UE_LOG(LogScooterUtilsStartupCommands, Warning, TEXT("'%s' was not recognized as a console command."), *Command);
			}
		}
		else if (!Viewport)
		{
			UE_LOG(LogScooterUtilsStartupCommands, Warning, TEXT("Skipped '%s': no viewport is open to show it in."), *Command);
			continue;
		}
		else if (IsStatShown(Viewport, StatName))
		{
			UE_LOG(LogScooterUtilsStartupCommands, Log, TEXT("Left '%s' on: it is already showing."), *Command);
			continue;
		}
		else
		{
			UE_LOG(LogScooterUtilsStartupCommands, Log, TEXT("Running '%s'"), *Command);
			const TCHAR *Arguments = *Command;
			FParse::Command(&Arguments, TEXT("stat"));
			GEngine->ExecEngineStat(World, Viewport, Arguments);
		}
		Ran.Add(Command);
	}
	return Ran;
}

bool ScooterUtilsStartupCommands::FStartupGate::Tick(bool bHasWorld, bool bHasViewport, double Now)
{
	if (bDone || !bHasWorld)
	{
		return false;
	}
	if (WorldReadyTime < 0.0)
	{
		WorldReadyTime = Now;
	}

	bDone = bHasViewport || Now - WorldReadyTime >= MaxViewportWaitSeconds;
	return bDone;
}

void FScooterUtilsStartupCommands::OnStartupModule()
{
	bRunCommands = !FParse::Param(FCommandLine::Get(), TEXT("NoScooterStartupCommands"));
	if (!bRunCommands)
	{
		UE_LOG(LogScooterUtilsStartupCommands, Log, TEXT("Startup console commands are off for this session (-NoScooterStartupCommands)."));
	}
	EndFrameHandle = FCoreDelegates::OnEndFrame.AddSP(this, &FScooterUtilsStartupCommands::OnEndFrame);

	FToolMenuOwnerScoped Owner(StartupCommandsMenuOwner);
	FToolMenuSection &Section = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName)->AddSection("ScooterUtilsStartupCommands", LOCTEXT("Section", "Console"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddMenuEntry(
		"RunStartupCommands",
		LOCTEXT("RunNow", "Run Startup Console Commands"),
		LOCTEXT("RunNowTooltip", "Run the Startup Console Commands from the Scooter Utilities settings now. Stats that are already showing stay on."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "DebugConsole.Icon"),
		FUIAction(FExecuteAction::CreateStatic(&FScooterUtilsStartupCommands::RunNow), FCanExecuteAction::CreateStatic(&HasCommands)));
}

void FScooterUtilsStartupCommands::OnShutdownModule()
{
	FCoreDelegates::OnEndFrame.Remove(EndFrameHandle);
	UToolMenus::UnregisterOwner(StartupCommandsMenuOwner);
}

void FScooterUtilsStartupCommands::OnEndFrame()
{
	if (Gate.Tick(ScooterUtilsStartupCommands::GetTargetWorld() != nullptr, ScooterUtilsStartupCommands::GetTargetViewport() != nullptr, FPlatformTime::Seconds()))
	{
		FCoreDelegates::OnEndFrame.Remove(EndFrameHandle);
		UScooterUtilsSettings *Settings = GetMutableDefault<UScooterUtilsSettings>();
		if (Settings->GetShowViewportFPS())
		{
			Settings->UpdateViewportFPS();
			FCommonViewportClient *Viewport = ScooterUtilsStartupCommands::GetTargetViewport();
			UE_LOG(LogScooterUtilsStartupCommands, Log, TEXT("Show Viewport FPS: %s"), Viewport && ScooterUtilsStartupCommands::IsStatShown(Viewport, TEXT("FPS")) ? TEXT("on") : TEXT("no viewport is open to show it in"));
		}
		if (bRunCommands)
		{
			RunNow();
		}
	}
}

void FScooterUtilsStartupCommands::RunNow()
{
	const TArray<FString> Commands = GetDefault<UScooterUtilsSettings>()->StartupConsoleCommands;
	ScooterUtilsStartupCommands::Run(Commands, ScooterUtilsStartupCommands::GetTargetWorld(), ScooterUtilsStartupCommands::GetTargetViewport());
}

#undef LOCTEXT_NAMESPACE
