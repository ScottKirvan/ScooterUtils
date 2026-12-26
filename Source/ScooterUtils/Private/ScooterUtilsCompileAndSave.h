// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"
#include "Templates/Function.h"

class FBlueprintEditor;
class FUICommandList;
class UBlueprint;

enum class EScooterUtilsCompileAndSaveResult : uint8
{
	Saved,
	CompileFailed,
	SaveFailed
};

/** Compiles and saves the Blueprint being edited, from the menu or a hotkey. */
class FScooterUtilsCompileAndSave : public IScooterUtilsModuleListenerInterface, public TSharedFromThis<FScooterUtilsCompileAndSave>
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	/** Runs Compile, then Save only if the Blueprint compiled. */
	static EScooterUtilsCompileAndSaveResult CompileAndSave(const UBlueprint& Blueprint, TFunctionRef<void()> Compile, TFunctionRef<void()> Save);

	/** Compiles and saves as if the buttons in that Blueprint editor had been clicked. */
	static EScooterUtilsCompileAndSaveResult CompileAndSave(FBlueprintEditor& Editor);

	/** The Blueprint editor the user is working in, or null if they're working somewhere else. */
	static FBlueprintEditor* FindActiveEditor();

private:
	static bool CanExecute();
	static void Execute();
	void OnSettingsChanged(FName PropertyName);

	TSharedPtr<FUICommandList> CommandList;
};
