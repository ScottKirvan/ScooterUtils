// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsRunScript.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "ScooterUtilsEditorUI.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsRunScript"

namespace
{
	const FName RunScriptOwner("ScooterUtilsRunScript");

	void RunScript(FString ScriptFile, FString Arguments)
	{
		bool bStarted = false;
		if (IFileManager::Get().FileExists(*ScriptFile))
		{
			const FScooterUtilsScriptCommand Command = FScooterUtilsRunScript::GetCommand(ScriptFile, Arguments);
			if (Command.Program.IsEmpty())
			{
				bStarted = FPlatformProcess::LaunchFileInDefaultExternalApplication(*ScriptFile, *Command.Arguments, ELaunchVerb::Open);
			}
			else
			{
				// A detached process gets no console window, which would hide the script's output.
				const bool bLaunchDetached = false;
				FProcHandle Handle = FPlatformProcess::CreateProc(*Command.Program, *Command.Arguments, bLaunchDetached, false, false, nullptr, 0, *FPaths::GetPath(ScriptFile), nullptr);
				bStarted = Handle.IsValid();
				FPlatformProcess::CloseProc(Handle);
			}
		}

		if (!bStarted)
		{
			ScooterUtilsEditorUI::ShowWarning(FText::Format(LOCTEXT("ScriptFailed", "Couldn't run this script:\n{0}"), FText::FromString(ScriptFile)));
		}
	}

	void PopulateScriptMenu(UToolMenu* Menu)
	{
		FToolMenuSection& Section = Menu->AddSection("ScooterUtilsScripts", LOCTEXT("ScriptsSection", "Scripts"));
		for (const FScooterUtilsScriptEntry& Entry : FScooterUtilsRunScript::GetEntries(GetDefault<UScooterUtilsSettings>()->Scripts, FScooterUtilsRunScript::GetPlaceholders()))
		{
			const bool bExists = Entry.bExists;
			Section.AddMenuEntry(
				Entry.Name,
				Entry.Label,
				FText::FromString((Entry.ScriptFile + TEXT(" ") + Entry.Arguments).TrimEnd()),
				FSlateIcon(),
				FUIAction(
					FExecuteAction::CreateStatic(&RunScript, Entry.ScriptFile, Entry.Arguments),
					FCanExecuteAction::CreateLambda([bExists]()
													{ return bExists; })));
		}

		// clang-format off
		Menu->AddSection("ScooterUtilsEditScripts").AddMenuEntry(
			"EditScripts",
			LOCTEXT("EditScripts", "Edit Scripts..."),
			LOCTEXT("EditScriptsTooltip", "Set up your list of scripts in Editor Preferences"),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"),
			FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsEditorUI::OpenSettings)));
		// clang-format on
	}
}

TMap<FString, FString> FScooterUtilsRunScript::GetPlaceholders()
{
	auto GetFolder = [](const FString& Path)
	{
		FString Folder = FPaths::ConvertRelativePathToFull(Path);
		// A trailing slash would escape the closing quote in "{ProjectDir}" once Windows turns it into a backslash.
		FPaths::NormalizeDirectoryName(Folder);
		return Folder;
	};
	return {
		{TEXT("{ProjectDir}"), GetFolder(FPaths::ProjectDir())},
		{TEXT("{ProjectFile}"), FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath())},
		{TEXT("{ProjectName}"), FApp::GetProjectName()},
		{TEXT("{EngineDir}"), GetFolder(FPaths::EngineDir())},
	};
}

TArray<FScooterUtilsScriptEntry> FScooterUtilsRunScript::GetEntries(const TArray<FScooterUtilsScript>& Scripts, const TMap<FString, FString>& Placeholders)
{
	auto FillIn = [&Placeholders](FString Text)
	{
		for (const TPair<FString, FString>& Placeholder : Placeholders)
		{
			Text.ReplaceInline(*Placeholder.Key, *Placeholder.Value);
		}
		return Text.TrimStartAndEnd();
	};

	TArray<FScooterUtilsScriptEntry> Entries;
	for (int32 Index = 0; Index < Scripts.Num(); ++Index)
	{
		const FString Path = FillIn(Scripts[Index].Script.FilePath);
		if (Path.IsEmpty())
		{
			continue;
		}

		FScooterUtilsScriptEntry Entry;
		Entry.Name = FName("Script", Index + 1);
		Entry.ScriptFile = FPaths::ConvertRelativePathToFull(Path);
		Entry.Arguments = FillIn(Scripts[Index].Arguments);
		Entry.bExists = IFileManager::Get().FileExists(*Entry.ScriptFile);
		const FString Name = Scripts[Index].Name.TrimStartAndEnd();
		const FText Label = FText::FromString(Name.IsEmpty() ? FPaths::GetCleanFilename(Entry.ScriptFile) : Name);
		Entry.Label = Entry.bExists ? Label : FText::Format(LOCTEXT("MissingScript", "{0} (not found)"), Label);
		Entries.Add(MoveTemp(Entry));
	}
	return Entries;
}

FScooterUtilsScriptCommand FScooterUtilsRunScript::GetCommand(const FString& ScriptFile, const FString& Arguments)
{
	const FString Extension = FPaths::GetExtension(ScriptFile).ToLower();
#if PLATFORM_WINDOWS
	const FString NativeFile = ScriptFile.Replace(TEXT("/"), TEXT("\\"));
	if (Extension == TEXT("bat") || Extension == TEXT("cmd"))
	{
		// /k keeps the window open to show the result. cmd removes the outer pair of quotes.
		return {FPlatformMisc::GetEnvironmentVariable(TEXT("ComSpec")), FString::Printf(TEXT("/k \"\"%s\" %s\""), *NativeFile, *Arguments)};
	}
	if (Extension == TEXT("ps1"))
	{
		return {TEXT("powershell.exe"), FString::Printf(TEXT("-NoExit -File \"%s\" %s"), *NativeFile, *Arguments)};
	}
	if (Extension == TEXT("exe"))
	{
		return {NativeFile, Arguments};
	}
#else
	if (Extension == TEXT("sh") || Extension == TEXT("command"))
	{
		return {TEXT("/bin/sh"), FString::Printf(TEXT("\"%s\" %s"), *ScriptFile, *Arguments)};
	}
#endif
	return {FString(), Arguments};
}

void FScooterUtilsRunScript::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(RunScriptOwner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection& Section = Menu->FindOrAddSection("ScooterUtilsTools", LOCTEXT("ToolsSection", "Tools"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddSubMenu(
		"RunScript",
		LOCTEXT("RunScript", "Run Script"),
		LOCTEXT("RunScriptTooltip", "Run one of your own scripts"),
		FNewToolMenuDelegate::CreateStatic(&PopulateScriptMenu));
}

void FScooterUtilsRunScript::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(RunScriptOwner);
}

#undef LOCTEXT_NAMESPACE
