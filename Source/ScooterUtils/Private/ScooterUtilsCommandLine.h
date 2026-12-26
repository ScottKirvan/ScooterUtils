// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Edits an editor command line for a relaunch. The engine puts the project in front of whatever it is given and
 * uses the rest as is, so the result has to hold every argument the next session needs, exactly once.
 */
namespace ScooterUtilsCommandLine
{
	/** Removes what the engine adds back by itself: the project, and arguments from the UE-CmdLineArgs environment variable. */
	FString RemoveProject(const FString& CommandLine, const FString& ProjectName);

	/** As RemoveProject, and also removes the map or URL to open, which belongs to the old project. */
	FString RemoveProjectAndMap(const FString& CommandLine, const FString& ProjectName);

	/** Adds options, replacing any existing ones they repeat or contradict. */
	FString AddOptions(const FString& CommandLine, const FString& Options);

	/** Removes an option and its alternatives: removing -dx11 removes any choice of RHI. */
	FString RemoveOption(const FString& CommandLine, const FString& Option);

	bool HasOption(const FString& CommandLine, const FString& Option);
}
