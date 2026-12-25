// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"
#include "ScooterUtilsLaunchOption.h"

/** One way of restarting the editor. */
struct FScooterUtilsRestartEntry
{
	FName Name;
	FText Label;
	FText ToolTip;
	FString CommandLine;
};

/** The Restart with Options submenu. */
class FScooterUtilsRestartOptions : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	/** Restart choices for an editor that was started with the given command line. */
	static TArray<FScooterUtilsRestartEntry> GetBuiltInEntries(const FString &CommandLine);
	static TArray<FScooterUtilsRestartEntry> GetFavoriteEntries(const FString &CommandLine, const TArray<FScooterUtilsLaunchOption> &Favorites);
};
