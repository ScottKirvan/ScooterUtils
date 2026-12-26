// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsRestartOptions.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ScooterUtilsCommandLine.h"
#include "ScooterUtilsEditorUI.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "ToolMenus.h"
#include "UnrealEdMisc.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsRestartOptions"

namespace
{
	const FName RestartOptionsOwner("ScooterUtilsRestartOptions");

	void RestartWith(FString CommandLine)
	{
		FUnrealEdMisc::Get().RestartEditor(false, CommandLine);
	}

	void AddEntries(FToolMenuSection& Section, const TArray<FScooterUtilsRestartEntry>& Entries)
	{
		for (const FScooterUtilsRestartEntry& Entry : Entries)
		{
			Section.AddMenuEntry(
				Entry.Name,
				Entry.Label,
				Entry.ToolTip,
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateStatic(&RestartWith, Entry.CommandLine)));
		}
	}

	void PopulateRestartMenu(UToolMenu* Menu)
	{
		const FString CommandLine = ScooterUtilsCommandLine::RemoveProject(FCommandLine::Get(), FApp::GetProjectName());

		AddEntries(Menu->AddSection("ScooterUtilsRestartOptions", LOCTEXT("RestartSection", "Restart")), FScooterUtilsRestartOptions::GetBuiltInEntries(CommandLine));

		FToolMenuSection& Favorites = Menu->AddSection("ScooterUtilsRestartFavorites", LOCTEXT("FavoritesSection", "Favorite Launch Options"));
		AddEntries(Favorites, FScooterUtilsRestartOptions::GetFavoriteEntries(CommandLine, GetDefault<UScooterUtilsSettings>()->FavoriteLaunchOptions));
		Favorites.AddMenuEntry(
			"EditLaunchOptions",
			LOCTEXT("EditLaunchOptions", "Edit Favorites..."),
			LOCTEXT("EditLaunchOptionsTooltip", "Set up your own launch options in Editor Preferences"),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"),
			FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsEditorUI::OpenSettings)));
	}
}

TArray<FScooterUtilsRestartEntry> FScooterUtilsRestartOptions::GetBuiltInEntries(const FString& CommandLine)
{
	using namespace ScooterUtilsCommandLine;

	TArray<FScooterUtilsRestartEntry> Entries;
	if (HasOption(CommandLine, TEXT("-log")))
	{
		Entries.Add({"RestartWithoutLog", LOCTEXT("WithoutLog", "Without Log Window"), LOCTEXT("WithoutLogTooltip", "Restart without -log"), RemoveOption(CommandLine, TEXT("-log"))});
	}
	else
	{
		Entries.Add({"RestartWithLog", LOCTEXT("WithLog", "With Log Window"), LOCTEXT("WithLogTooltip", "Restart with -log"), AddOptions(CommandLine, TEXT("-log"))});
	}

#if PLATFORM_WINDOWS
	Entries.Add({"RestartDX11", LOCTEXT("DX11", "On DirectX 11"), LOCTEXT("DX11Tooltip", "Restart with -dx11"), AddOptions(CommandLine, TEXT("-dx11"))});
	Entries.Add({"RestartDX12", LOCTEXT("DX12", "On DirectX 12"), LOCTEXT("DX12Tooltip", "Restart with -dx12"), AddOptions(CommandLine, TEXT("-dx12"))});
	Entries.Add({"RestartVulkan", LOCTEXT("Vulkan", "On Vulkan"), LOCTEXT("VulkanTooltip", "Restart with -vulkan"), AddOptions(CommandLine, TEXT("-vulkan"))});
	if (HasOption(CommandLine, TEXT("-dx11")))
	{
		Entries.Add({"RestartDefaultRHI", LOCTEXT("DefaultRHI", "On the Project's Default RHI"), LOCTEXT("DefaultRHITooltip", "Restart without the graphics API option this session was started with"), RemoveOption(CommandLine, TEXT("-dx11"))});
	}

	// The engine has no -NoLiveCoding option.
	const FString NoLiveCoding(TEXT("-LiveCoding=false"));
	bool bLiveCodingEnabled = true;
	FParse::Bool(*CommandLine, TEXT("-LiveCoding="), bLiveCodingEnabled);
	if (!bLiveCodingEnabled)
	{
		Entries.Add({"RestartDefaultLiveCoding", LOCTEXT("DefaultLiveCoding", "With Live Coding as Set in Preferences"), LOCTEXT("DefaultLiveCodingTooltip", "Restart without the Live Coding option this session was started with"), RemoveOption(CommandLine, NoLiveCoding)});
	}
	else
	{
		Entries.Add({"RestartWithoutLiveCoding", LOCTEXT("WithoutLiveCoding", "Without Live Coding"), LOCTEXT("WithoutLiveCodingTooltip", "Restart with -LiveCoding=false. Your Live Coding preference doesn't change."), AddOptions(CommandLine, NoLiveCoding)});
	}
#endif
	return Entries;
}

TArray<FScooterUtilsRestartEntry> FScooterUtilsRestartOptions::GetFavoriteEntries(const FString& CommandLine, const TArray<FScooterUtilsLaunchOption>& Favorites)
{
	TArray<FScooterUtilsRestartEntry> Entries;
	for (int32 Index = 0; Index < Favorites.Num(); ++Index)
	{
		const FScooterUtilsLaunchOption& Favorite = Favorites[Index];
		const FString Arguments = Favorite.Arguments.TrimStartAndEnd();
		if (Arguments.IsEmpty())
		{
			continue;
		}
		const FString Label = Favorite.Name.TrimStartAndEnd();
		Entries.Add({FName("FavoriteLaunchOption", Index + 1),
					 FText::FromString(Label.IsEmpty() ? Arguments : Label),
					 FText::Format(LOCTEXT("FavoriteTooltip", "Restart with {0}"), FText::FromString(Arguments)),
					 ScooterUtilsCommandLine::AddOptions(CommandLine, Arguments)});
	}
	return Entries;
}

void FScooterUtilsRestartOptions::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(RestartOptionsOwner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection& Section = Menu->FindOrAddSection("ScooterUtilsSession", LOCTEXT("SessionSection", "Session"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddSubMenu(
		"RestartWithOptions",
		LOCTEXT("RestartWithOptions", "Restart with Options"),
		LOCTEXT("RestartWithOptionsTooltip", "Restart the editor, re-opening the current project with different launch options"),
		FNewToolMenuDelegate::CreateStatic(&PopulateRestartMenu));
}

void FScooterUtilsRestartOptions::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(RestartOptionsOwner);
}

#undef LOCTEXT_NAMESPACE
