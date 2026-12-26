// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

/** Adds the Copy to Project actions to the context menu of Engine and plugin assets. */
class FScooterUtilsCopyToProjectMenu : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	/** Adds the actions if the menu's selection has any assets to copy. */
	static void AddEntries(class UToolMenu* Menu);
	static FText GetConfirmationText(int32 NumAssets, const FString& Folder, bool bSavesImmediately);
};
