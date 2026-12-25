// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "ScooterUtilsScript.generated.h"

/** A script the user can run from the Scooter Utils menu. */
USTRUCT()
struct FScooterUtilsScript
{
	GENERATED_BODY()

	/** Name shown in the menu. Leave empty to use the file name. */
	UPROPERTY(EditAnywhere, config, Category = "Script")
	FString Name;

	/** The script or program to run. {ProjectDir}, {ProjectFile}, {ProjectName} and {EngineDir} are filled in. */
	UPROPERTY(EditAnywhere, config, Category = "Script")
	FFilePath Script;

	/** Arguments for the script. {ProjectDir}, {ProjectFile}, {ProjectName} and {EngineDir} are filled in. */
	UPROPERTY(EditAnywhere, config, Category = "Script")
	FString Arguments;
};
