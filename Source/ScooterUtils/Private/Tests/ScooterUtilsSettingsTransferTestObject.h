// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "Framework/Commands/InputChord.h"
#include "UObject/Object.h"

#include "ScooterUtilsSettingsTransferTestObject.generated.h"

UENUM()
enum class EScooterUtilsTransferTestOption : uint8
{
	First,
	Second
};

USTRUCT()
struct FScooterUtilsTransferTestEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FString Label = TEXT("Default label");

	UPROPERTY()
	int32 Count = 7;

	UPROPERTY()
	FInputChord Hotkey;
};

/** Stands in for the real settings, which tests must not change. Never saved. */
UCLASS(Transient, config = ScooterUtilsTransferTest)
class UScooterUtilsTransferTestObject : public UObject
{
	GENERATED_BODY()

public:
	virtual void PostEditChangeProperty(FPropertyChangedEvent &Event) override
	{
		Super::PostEditChangeProperty(Event);
		Notified.Add(Event.GetMemberPropertyName());
	}

	UPROPERTY(config)
	bool bOverrideScale = false;

	UPROPERTY(config, meta = (EditCondition = "bOverrideScale", ClampMin = 0.5, ClampMax = 3.0))
	float Scale = 1.0f;

	UPROPERTY(config)
	int32 Whole = 5;

	UPROPERTY(config)
	FName Name = "Original";

	UPROPERTY(config)
	EScooterUtilsTransferTestOption Option = EScooterUtilsTransferTestOption::First;

	UPROPERTY(config)
	FInputChord Chord;

	UPROPERTY(config)
	TArray<FScooterUtilsTransferTestEntry> Entries;

	UPROPERTY(config, meta = (ScooterUtilsConfirmImport))
	TArray<FString> Commands;

	UPROPERTY(config, meta = (ScooterUtilsNoTransfer))
	bool bMachineState = false;

	UPROPERTY()
	int32 NotConfig = 3;

	TArray<FName> Notified;
};
