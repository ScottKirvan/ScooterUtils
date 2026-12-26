// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsSettingsTransferMenu.h"
#include "ScooterUtilsMenu.h"
#include "ScooterUtilsSettings.h"
#include "ScooterUtilsSettingsTransfer.h"
#include "DesktopPlatformModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Notifications/NotificationManager.h"
#include "HAL/PlatformProcess.h"
#include "IDesktopPlatform.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "ToolMenus.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsSettingsTransferMenu"

DEFINE_LOG_CATEGORY_STATIC(LogScooterUtilsSettingsTransfer, Log, All);

namespace
{
	const FName SettingsTransferMenuOwner("ScooterUtilsSettingsTransfer");
	const TCHAR* FileTypes = TEXT("ScooterUtils settings (*.json)|*.json");

	enum class EImportChoice : uint8
	{
		Cancel,
		Everything,
		WithoutCommands
	};

	const void* GetParentWindowHandle()
	{
		return FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
	}

	void ShowError(const FText& Message)
	{
		UE_LOG(LogScooterUtilsSettingsTransfer, Error, TEXT("%s"), *Message.ToString());
		FMessageDialog::Open(EAppMsgType::Ok, Message);
	}

	void ShowSuccess(const FText& Message)
	{
		UE_LOG(LogScooterUtilsSettingsTransfer, Log, TEXT("%s"), *Message.ToString());
		FNotificationInfo Info(Message);
		Info.ExpireDuration = 6.0f;
		FSlateNotificationManager::Get().AddNotification(Info);
	}

	EImportChoice AskAboutCommands(const TArray<ScooterUtilsSettingsTransfer::FConfirmation>& Confirmations)
	{
		TArray<FString> Lines;
		for (const ScooterUtilsSettingsTransfer::FConfirmation& Confirmation : Confirmations)
		{
			Lines.Add(FString::Printf(TEXT("%s (%d):"), *Confirmation.DisplayName.ToString(), Confirmation.Lines.Num()));
			for (const FString& Line : Confirmation.Lines)
			{
				Lines.Add(TEXT("    ") + Line);
			}
			Lines.Add(FString());
		}

		EImportChoice Choice = EImportChoice::Cancel;
		const TSharedRef<SWindow> Window = SNew(SWindow)
											   .Title(LOCTEXT("ConfirmTitle", "Import ScooterUtils Settings"))
											   .ClientSize(FVector2D(640.0f, 420.0f))
											   .AutoCenter(EAutoCenter::PreferredWorkArea)
											   .SupportsMaximize(false)
											   .SupportsMinimize(false);

		const auto MakeButton = [&Choice, &Window](const FText& Label, EImportChoice ButtonChoice)
		{
			return SNew(SButton)
				.Text(Label)
				.OnClicked_Lambda([&Choice, &Window, ButtonChoice]()
								  {
									  Choice = ButtonChoice;
									  Window->RequestDestroyWindow();
									  return FReply::Handled(); });
		};
		const TSharedRef<SButton> CancelButton = MakeButton(LOCTEXT("Cancel", "Cancel"), EImportChoice::Cancel);

		// clang-format off
		Window->SetContent(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(16.0f, 16.0f, 16.0f, 8.0f)
				[SNew(STextBlock)
					 .AutoWrapText(true)
					 .Text(LOCTEXT("ConfirmMessage", "This file contains commands, scripts or launch options. Startup commands run on their own whenever the editor starts; the others run when you choose them from the menu. They replace your current ones. Only import them if you trust where the file came from."))]
			+ SVerticalBox::Slot().FillHeight(1.0f).Padding(16.0f, 0.0f)
				[SNew(SMultiLineEditableTextBox)
					 .IsReadOnly(true)
					 .AutoWrapText(true)
					 .Text(FText::FromString(FString::Join(Lines, TEXT("\n"))))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(16.0f)
				[SNew(SHorizontalBox)
				 + SHorizontalBox::Slot().AutoWidth()[MakeButton(LOCTEXT("ImportAll", "Import Everything"), EImportChoice::Everything)]
				 + SHorizontalBox::Slot().AutoWidth().Padding(8.0f, 0.0f)[MakeButton(LOCTEXT("ImportWithout", "Import Without These"), EImportChoice::WithoutCommands)]
				 + SHorizontalBox::Slot().AutoWidth()[CancelButton]]);
		// clang-format on
		Window->SetWidgetToFocusOnActivate(CancelButton);

		FSlateApplication::Get().AddModalWindow(Window, FGlobalTabmanager::Get()->GetRootWindow());
		return Choice;
	}
}

void FScooterUtilsSettingsTransferMenu::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(SettingsTransferMenuOwner);
	FToolMenuSection& Section = UToolMenus::Get()->ExtendMenu(ScooterUtilsMenu::MenuName)->AddSection("ScooterUtilsSettingsTransfer", LOCTEXT("Section", "Export and Import"), FToolMenuInsert("ScooterUtilsSettings", EToolMenuInsertType::Before));
	Section.AddMenuEntry(
		"ExportScooterUtilsSettings",
		LOCTEXT("Export", "Export Settings..."),
		LOCTEXT("ExportTooltip", "Save your Scooter Utilities settings to a file, to use on another machine or engine version"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&FScooterUtilsSettingsTransferMenu::ExportSettings)));
	Section.AddMenuEntry(
		"ImportScooterUtilsSettings",
		LOCTEXT("Import", "Import Settings..."),
		LOCTEXT("ImportTooltip", "Load Scooter Utilities settings from a file. Settings the file doesn't mention stay as they are."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&FScooterUtilsSettingsTransferMenu::ImportSettings)));
}

void FScooterUtilsSettingsTransferMenu::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(SettingsTransferMenuOwner);
}

void FScooterUtilsSettingsTransferMenu::ExportSettings()
{
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	TArray<FString> Files;
	if (!DesktopPlatform || !DesktopPlatform->SaveFileDialog(GetParentWindowHandle(), LOCTEXT("ExportTitle", "Export ScooterUtils Settings").ToString(), FPlatformProcess::UserDir(), TEXT("ScooterUtilsSettings.json"), FileTypes, EFileDialogFlags::None, Files) || Files.Num() == 0)
	{
		return;
	}

	const FString Json = ScooterUtilsSettingsTransfer::Export(*GetDefault<UScooterUtilsSettings>());
	const FText Path = FText::FromString(FPaths::ConvertRelativePathToFull(Files[0]));
	if (!FFileHelper::SaveStringToFile(Json, *Files[0], FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		ShowError(FText::Format(LOCTEXT("ExportFailed", "Couldn't write the settings to {0}."), Path));
		return;
	}
	ShowSuccess(FText::Format(LOCTEXT("Exported", "ScooterUtils settings exported to {0}"), Path));
}

void FScooterUtilsSettingsTransferMenu::ImportSettings()
{
	using namespace ScooterUtilsSettingsTransfer;

	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	TArray<FString> Files;
	if (!DesktopPlatform || !DesktopPlatform->OpenFileDialog(GetParentWindowHandle(), LOCTEXT("ImportTitle", "Import ScooterUtils Settings").ToString(), FPlatformProcess::UserDir(), FString(), FileTypes, EFileDialogFlags::None, Files) || Files.Num() == 0)
	{
		return;
	}

	UScooterUtilsSettings* Settings = GetMutableDefault<UScooterUtilsSettings>();
	const FText Path = FText::FromString(FPaths::ConvertRelativePathToFull(Files[0]));
	FString Json;
	if (!FFileHelper::LoadFileToString(Json, *Files[0]))
	{
		ShowError(FText::Format(LOCTEXT("ReadFailed", "Couldn't read {0}."), Path));
		return;
	}

	FImport Import;
	FText Error;
	if (!Parse(Json, *Settings, Import, Error))
	{
		ShowError(FText::Format(LOCTEXT("ImportFailed", "Couldn't import {0}.\n\n{1}\n\nYour settings haven't changed."), Path, Error));
		return;
	}

	TSet<FName> Skipped;
	const TArray<FConfirmation> Confirmations = GetConfirmations(Import, *Settings);
	if (Confirmations.Num() > 0)
	{
		const EImportChoice Choice = AskAboutCommands(Confirmations);
		if (Choice == EImportChoice::Cancel)
		{
			return;
		}
		if (Choice == EImportChoice::WithoutCommands)
		{
			for (const FConfirmation& Confirmation : Confirmations)
			{
				Skipped.Add(Confirmation.PropertyName);
			}
		}
	}

	if (Import.IgnoredKeys.Num() > 0)
	{
		UE_LOG(LogScooterUtilsSettingsTransfer, Log, TEXT("Ignored settings this version doesn't import: %s"), *FString::Join(Import.IgnoredKeys, TEXT(", ")));
	}
	const TArray<FName> Changed = Apply(Import, *Settings, Skipped);
	if (Changed.Num() > 0)
	{
		Settings->SaveConfig();
	}
	ShowSuccess(FText::Format(LOCTEXT("Imported", "ScooterUtils settings imported: {0} changed"), Changed.Num()));
}

#undef LOCTEXT_NAMESPACE
