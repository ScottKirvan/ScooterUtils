// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsBuildInfo.h"
#include "ScooterUtilsVersion.h"
#include "ScooterUtilsBuildInfo.generated.h"
#include "HAL/PlatformMisc.h"
#include "Misc/EngineVersion.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsBuildInfo"

namespace ScooterUtilsBuildInfo
{
	FText GetVersionHeading()
	{
		return FText::Format(LOCTEXT("VersionHeading", "Version {0}.{1}.{2}"),
							 SCOOTER_UTILS_VERSION_MAJOR, SCOOTER_UTILS_VERSION_MINOR, SCOOTER_UTILS_VERSION_PATCH);
	}

	FString FormatBuildLine(const FString &Branch, const FString &BuiltAtUtc)
	{
		return Branch.IsEmpty()
			? FString::Printf(TEXT("%s UTC"), *BuiltAtUtc)
			: FString::Printf(TEXT("%s \u00B7 %s UTC"), *Branch, *BuiltAtUtc);
	}

	FString FormatBuildString(const FString &Version, const FString &Branch, const FString &BuiltAtUtc, const FString &EngineVersion, const FString &OperatingSystem)
	{
		const FString BranchPart = Branch.IsEmpty() ? FString() : FString::Printf(TEXT("branch %s, "), *Branch);
		FString Result = FString::Printf(TEXT("ScooterUtils %s (%sbuilt %s UTC) \u00B7 Unreal Engine %s"), *Version, *BranchPart, *BuiltAtUtc, *EngineVersion);
		if (!OperatingSystem.IsEmpty())
		{
			Result += FString::Printf(TEXT(" \u00B7 %s"), *OperatingSystem);
		}
		return Result;
	}

	FString GetBuildLine()
	{
		return FormatBuildLine(SCOOTER_UTILS_BUILD_BRANCH, SCOOTER_UTILS_BUILD_TIME_UTC);
	}

	FString GetBuildString()
	{
		const FString Version = FString::Printf(TEXT("%d.%d.%d"), SCOOTER_UTILS_VERSION_MAJOR, SCOOTER_UTILS_VERSION_MINOR, SCOOTER_UTILS_VERSION_PATCH);
		return FormatBuildString(Version, SCOOTER_UTILS_BUILD_BRANCH, SCOOTER_UTILS_BUILD_TIME_UTC,
								 FEngineVersion::Current().ToString(EVersionComponent::Patch), FPlatformMisc::GetOSVersion());
	}
}

#undef LOCTEXT_NAMESPACE
