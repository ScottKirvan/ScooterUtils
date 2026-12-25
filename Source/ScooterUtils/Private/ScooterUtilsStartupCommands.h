// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

class FCommonViewportClient;
class UWorld;

namespace ScooterUtilsStartupCommands
{
	/** Returns the stat in "stat <name>", or an empty string for any other command. */
	FString GetStatName(const FString &Command);

	/** True for commands that would close the editor on every start. */
	bool ClosesEditor(const FString &Command);

	/** Whether the viewport is showing the stat, by the same check the engine uses to decide which way to toggle. */
	bool IsStatShown(FCommonViewportClient *Viewport, const FString &StatName);

	/** Runs the commands in order and returns the ones that ran. A stat that is already showing is left on. */
	TArray<FString> Run(const TArray<FString> &Commands, UWorld *World, FCommonViewportClient *Viewport);

	/** Decides, once per frame, when the editor is ready for the commands. */
	class FStartupGate
	{
	public:
		/** Returns true once: on the second frame with a world and a viewport, or after waiting too long for a viewport. */
		bool Tick(bool bHasWorld, bool bHasViewport, double Now);

		static constexpr double MaxViewportWaitSeconds = 10.0;

	private:
		int32 ReadyFrames = 0;
		double WorldReadyTime = -1.0;
		bool bDone = false;
	};
}

/** Runs the user's startup console commands, and adds the menu action that runs them on demand. */
class FScooterUtilsStartupCommands : public IScooterUtilsModuleListenerInterface, public TSharedFromThis<FScooterUtilsStartupCommands>
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

private:
	void OnEndFrame();
	static void RunNow();

	ScooterUtilsStartupCommands::FStartupGate Gate;
	FDelegateHandle EndFrameHandle;
};
