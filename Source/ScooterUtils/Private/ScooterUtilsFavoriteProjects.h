// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

enum class EScooterUtilsProjectState : uint8
{
	Available,
	Current,
	Missing
};

struct FScooterUtilsProjectEntry
{
	FName Name;
	FText Label;
	FString ProjectFile;
	EScooterUtilsProjectState State;
};

/** The Favorite Projects submenu, which reopens the editor in another project. */
class FScooterUtilsFavoriteProjects : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	static TArray<FScooterUtilsProjectEntry> GetEntries(const TArray<FFilePath>& Projects, const FString& CurrentProjectFile);

	/** Whether a project is set to open with a different engine than this one. */
	static bool UsesOtherEngine(const FString& ProjectFile, FString& OutEngine);
};
