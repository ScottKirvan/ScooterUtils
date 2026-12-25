// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ScooterUtilsLaunchOption.generated.h"

/** A named set of command line arguments to restart the editor with. */
USTRUCT()
struct FScooterUtilsLaunchOption
{
	GENERATED_BODY()

	/** Name shown in the menu. */
	UPROPERTY(EditAnywhere, config, Category = "Launch Option")
	FString Name;

	/** Command line arguments to restart with, for example: -log -dx12 */
	UPROPERTY(EditAnywhere, config, Category = "Launch Option")
	FString Arguments;
};
