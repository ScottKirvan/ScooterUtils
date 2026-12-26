// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

namespace ScooterUtilsBuildInfo
{
	/** "Version 1.2.3" for the About dialog heading. */
	FText GetVersionHeading();

	/** "<branch> · <yyyy-MM-dd HH:mm> UTC", or only the time when the branch isn't known. */
	FString FormatBuildLine(const FString &Branch, const FString &BuiltAtUtc);

	FString GetBuildLine();

	/** One line that identifies this build in a bug report. */
	FString FormatBuildString(const FString &Version, const FString &Branch, const FString &BuiltAtUtc, const FString &EngineVersion, const FString &OperatingSystem);

	FString GetBuildString();
}
