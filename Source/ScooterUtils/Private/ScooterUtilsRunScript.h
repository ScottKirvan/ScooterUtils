// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"
#include "ScooterUtilsScript.h"

/** What to start to run a script. */
struct FScooterUtilsScriptCommand
{
	/** The program to start. Empty means opening the script with whatever the operating system uses for it. */
	FString Program;
	FString Arguments;
};

struct FScooterUtilsScriptEntry
{
	FName Name;
	FText Label;
	FString ScriptFile;
	FString Arguments;
	bool bExists = false;
};

/** The Run Script submenu. Scripts only run when the user picks one. */
class FScooterUtilsRunScript : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	/** Values for the {placeholders} in script paths and arguments. */
	static TMap<FString, FString> GetPlaceholders();
	static TArray<FScooterUtilsScriptEntry> GetEntries(const TArray<FScooterUtilsScript> &Scripts, const TMap<FString, FString> &Placeholders);
	static FScooterUtilsScriptCommand GetCommand(const FString &ScriptFile, const FString &Arguments);
};
