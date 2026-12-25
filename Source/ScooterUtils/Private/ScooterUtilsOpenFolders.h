// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

struct FScooterUtilsFolder
{
	FName Name;
	FText Label;
	FString Path;
};

/** Menu actions that open the folders and log file you'd otherwise dig for. */
class FScooterUtilsOpenFolders : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	static TArray<FScooterUtilsFolder> GetFolders();
	static FString GetLogFile();
};
