// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Reads and writes the config properties of a settings object as a JSON settings file.
 *
 * Every UPROPERTY(config) is included automatically. Two metadata keys change that:
 *  - ScooterUtilsNoTransfer: machine-specific or self-describing state. Never exported, ignored on import.
 *  - ScooterUtilsConfirmImport: the value makes the editor run something, so importing it needs the user's consent.
 */
namespace ScooterUtilsSettingsTransfer
{
	/** A value read from a settings file, not yet applied. */
	struct FImportedValue
	{
		explicit FImportedValue(FProperty *InProperty);
		~FImportedValue();
		FImportedValue(const FImportedValue &) = delete;
		FImportedValue &operator=(const FImportedValue &) = delete;

		FProperty *Property;
		void *Data;
	};

	struct FImport
	{
		TArray<TUniquePtr<FImportedValue>> Values;

		/** Keys in the file that aren't transferable settings of this version. */
		TArray<FString> IgnoredKeys;
	};

	/** Something the imported file would make the editor run. */
	struct FConfirmation
	{
		FName PropertyName;
		FText DisplayName;
		TArray<FString> Lines;
	};

	bool IsTransferable(const FProperty *Property);

	FString Export(const UObject &Settings);

	/** Reads a whole file, or fails with a reason. Never changes Current, whose values fill in struct members the file leaves out. */
	bool Parse(const FString &Json, const UObject &Current, FImport &OutImport, FText &OutError);

	/** The changed values that need the user's consent, with their full contents. */
	TArray<FConfirmation> GetConfirmations(const FImport &Import, const UObject &Current);

	/**
	 * Copies the values to the settings, then reports each change through PostEditChangeProperty, as an edit in
	 * Editor Preferences does. Returns the changed properties.
	 */
	TArray<FName> Apply(const FImport &Import, UObject &Settings, const TSet<FName> &SkippedProperties = TSet<FName>());
}
