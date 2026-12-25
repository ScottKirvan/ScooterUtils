// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsDocsLink.h"
#include "HAL/PlatformProcess.h"
#include "ScooterUtilsMenu.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsDocsLink"

namespace
{
	const FName DocsLinkOwner("ScooterUtilsDocsLink");
}

void FScooterUtilsDocsLink::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(DocsLinkOwner);
	UToolMenu *Menu = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName);
	FToolMenuSection &Section = Menu->AddSection("ScooterUtilsHelp", LOCTEXT("HelpSection", "Help"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddMenuEntry(
		"OpenUserDocs",
		LOCTEXT("OpenUserDocs", "ScooterUtils Documentation"),
		FText::FromString(Url),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Documentation"),
		FUIAction(FExecuteAction::CreateLambda([]()
											   { FPlatformProcess::LaunchURL(Url, nullptr, nullptr); })));
}

void FScooterUtilsDocsLink::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(DocsLinkOwner);
}

#undef LOCTEXT_NAMESPACE
