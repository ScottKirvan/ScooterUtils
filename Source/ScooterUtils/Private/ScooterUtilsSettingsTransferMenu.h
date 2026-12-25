// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

/** The Export Settings and Import Settings menu actions, with their file pickers and dialogs. */
class FScooterUtilsSettingsTransferMenu : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

private:
	static void ExportSettings();
	static void ImportSettings();
};
