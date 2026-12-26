// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsEditorUI.h"
#include "Framework/Notifications/NotificationManager.h"
#include "ISettingsModule.h"
#include "Modules/ModuleManager.h"
#include "ScooterUtils.h"
#include "Widgets/Notifications/SNotificationList.h"

DEFINE_LOG_CATEGORY_STATIC(LogScooterUtilsTools, Log, All);

void ScooterUtilsEditorUI::ShowWarning(const FText& Message)
{
	UE_LOG(LogScooterUtilsTools, Warning, TEXT("%s"), *Message.ToString());

	FNotificationInfo Info(Message);
	Info.ExpireDuration = 6.0f;
	if (const TSharedPtr<SNotificationItem> Notification = FSlateNotificationManager::Get().AddNotification(Info))
	{
		Notification->SetCompletionState(SNotificationItem::CS_Fail);
	}
}

void ScooterUtilsEditorUI::OpenSettings()
{
	FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer("Editor", "Plugins", FScooterUtilsModule::SettingsSectionName);
}
