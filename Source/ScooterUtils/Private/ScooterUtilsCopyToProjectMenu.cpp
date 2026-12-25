// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCopyToProjectMenu.h"
#include "ScooterUtilsCopyToProject.h"

#include "ContentBrowserMenuContexts.h"
#include "ContentBrowserModule.h"
#include "Dialogs/DlgPickPath.h"
#include "FileHelpers.h"
#include "Framework/Notifications/NotificationManager.h"
#include "IContentBrowserSingleton.h"
#include "ISourceControlModule.h"
#include "Logging/MessageLog.h"
#include "Misc/MessageDialog.h"
#include "ToolMenus.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsCopyToProjectMenu"

DEFINE_LOG_CATEGORY_STATIC(LogScooterUtilsCopyToProject, Log, All);

namespace ScooterUtilsCopyToProjectMenu
{
	const FName Owner("ScooterUtilsCopyToProject");
	const FName MessageLogName("AssetTools");
	FString LastFolder = TEXT("/Game");

	/** Duplicate saves right away when revision control is on, so that the user can revert; otherwise it leaves saving to the user. */
	bool SavesImmediately()
	{
		return ISourceControlModule::Get().IsEnabled();
	}

	void SaveIfDuplicateWould(ScooterUtilsCopyToProject::FResult &Result)
	{
		const TArray<UPackage *> Packages = Result.GetPackages();
		if (Packages.Num() == 0 || !SavesImmediately())
		{
			return;
		}

		TArray<UPackage *> Unsaved;
		FEditorFileUtils::PromptForCheckoutAndSave(Packages, /*bCheckDirty=*/false, /*bPromptToSave=*/false, &Unsaved);
		for (const UPackage *Package : Unsaved)
		{
			Result.Warnings.Add(FText::Format(LOCTEXT("NotSaved", "{0} was copied, but could not be saved."), FText::FromName(Package->GetFName())));
		}
	}

	void Report(const ScooterUtilsCopyToProject::FResult &Result, const FString &Folder)
	{
		const int32 NumProblems = Result.Failures.Num() + Result.Warnings.Num();
		FNotificationInfo Info(FText::Format(LOCTEXT("Copied", "Copied {0} {0}|plural(one=asset,other=assets) to {1}"),
											 Result.Copies.Num(), FText::FromString(Folder)));
		Info.ExpireDuration = 5.0f;

		if (NumProblems > 0)
		{
			FMessageLog Log(MessageLogName);
			Log.NewPage(LOCTEXT("LogPage", "Copy to Project"));
			for (const FText &Failure : Result.Failures)
			{
				Log.Error(Failure);
				UE_LOG(LogScooterUtilsCopyToProject, Error, TEXT("%s"), *Failure.ToString());
			}
			for (const FText &Warning : Result.Warnings)
			{
				Log.Warning(Warning);
				UE_LOG(LogScooterUtilsCopyToProject, Warning, TEXT("%s"), *Warning.ToString());
			}

			Info.SubText = NumProblems == 1
							   ? (Result.Failures.Num() ? Result.Failures[0] : Result.Warnings[0])
							   : FText::Format(LOCTEXT("Problems", "{0} problems. See the Message Log."), NumProblems);
			Info.ExpireDuration = 15.0f;
			Info.Hyperlink = FSimpleDelegate::CreateLambda([]()
														   { FMessageLog(MessageLogName).Open(EMessageSeverity::Info, true); });
			Info.HyperlinkText = LOCTEXT("ShowMessageLog", "Show Message Log");
		}

		if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
		{
			Item->SetCompletionState(NumProblems > 0 ? SNotificationItem::CS_Fail : SNotificationItem::CS_Success);
		}
	}

	void CopyToProject(TArray<FAssetData> Assets, ScooterUtilsCopyToProject::EDependencies Dependencies)
	{
		// The picker takes a package path and opens at the folder that contains it.
		const TSharedRef<SDlgPickPath> Picker = SNew(SDlgPickPath)
													.Title(LOCTEXT("PickFolder", "Copy to Project"))
													.DefaultPath(FText::FromString(LastFolder / TEXT("Asset")));
		if (Picker->ShowModal() != EAppReturnType::Ok)
		{
			return;
		}

		const FString Folder = Picker->GetPath().ToString();
		ScooterUtilsCopyToProject::FResult Result = ScooterUtilsCopyToProject::CopyAssets(
			Assets, Folder, Dependencies, [&Folder](int32 NumAssets)
			{ return FMessageDialog::Open(EAppMsgType::OkCancel, FScooterUtilsCopyToProjectMenu::GetConfirmationText(NumAssets, Folder, SavesImmediately()),
										  LOCTEXT("ConfirmTitle", "Copy to Project with Dependencies")) == EAppReturnType::Ok; });
		if (Result.bCancelled)
		{
			return;
		}
		SaveIfDuplicateWould(Result);
		Report(Result, Folder);

		TArray<UObject *> Copies;
		for (const FAssetData &Asset : Assets)
		{
			if (UObject *Copy = Result.FindCopyOf(Asset.GetSoftObjectPath()))
			{
				Copies.Add(Copy);
			}
		}
		if (Copies.Num() > 0)
		{
			LastFolder = Folder;
			FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser").Get().SyncBrowserToAssets(Copies);
		}
	}
}

FText FScooterUtilsCopyToProjectMenu::GetConfirmationText(int32 NumAssets, const FString &Folder, bool bSavesImmediately)
{
	const FText Question = FText::Format(LOCTEXT("Confirm", "With their dependencies, {0} assets will be copied to {1}."), NumAssets, FText::FromString(Folder));
	return bSavesImmediately
			   ? FText::Format(LOCTEXT("ConfirmSaved", "{0}\n\nRevision control is on, so the copies will be saved immediately."), Question)
			   : Question;
}

void FScooterUtilsCopyToProjectMenu::AddEntries(UToolMenu *Menu)
{
	const UContentBrowserAssetContextMenuContext *Context = Menu->FindContext<UContentBrowserAssetContextMenuContext>();
	if (!Context)
	{
		return;
	}
	const TArray<FAssetData> Assets = Context->SelectedAssets.FilterByPredicate(&ScooterUtilsCopyToProject::IsCopyable);
	if (Assets.Num() == 0)
	{
		return;
	}

	FToolMenuSection &Section = Menu->FindOrAddSection("CommonAssetActions");
	const FSlateIcon Icon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Duplicate");
	Section.AddMenuEntry(
		"ScooterUtilsCopyToProject",
		LOCTEXT("CopyToProject", "Copy to Project..."),
		LOCTEXT("CopyToProjectTooltip", "Copy the selected assets to a folder in this project. The copies still use the original textures, materials, and other assets. - ScooterUtils"),
		Icon,
		FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsCopyToProjectMenu::CopyToProject, Assets, ScooterUtilsCopyToProject::EDependencies::Ignore)));
	Section.AddMenuEntry(
		"ScooterUtilsCopyToProjectWithDependencies",
		LOCTEXT("CopyWithDependencies", "Copy to Project with Dependencies..."),
		LOCTEXT("CopyWithDependenciesTooltip", "Copy the selected assets, and every Engine or plugin asset they use, to a folder in this project. The copies use each other instead of the originals. - ScooterUtils"),
		Icon,
		FUIAction(FExecuteAction::CreateStatic(&ScooterUtilsCopyToProjectMenu::CopyToProject, Assets, ScooterUtilsCopyToProject::EDependencies::Copy)));
}

void FScooterUtilsCopyToProjectMenu::OnStartupModule()
{
	FToolMenuOwnerScoped Owner(ScooterUtilsCopyToProjectMenu::Owner);
	UToolMenus::Get()->ExtendMenu("ContentBrowser.AssetContextMenu")->AddDynamicSection("ScooterUtilsCopyToProject", FNewToolMenuDelegate::CreateStatic(&FScooterUtilsCopyToProjectMenu::AddEntries));
}

void FScooterUtilsCopyToProjectMenu::OnShutdownModule()
{
	UToolMenus::UnregisterOwner(ScooterUtilsCopyToProjectMenu::Owner);
}

#undef LOCTEXT_NAMESPACE
