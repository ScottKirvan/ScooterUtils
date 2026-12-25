// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "Framework/Docking/TabManager.h"
#include "Misc/EngineVersionComparison.h"
#include "UnrealEdMisc.h"

/** Keeps tests that open editor windows from changing the user's window layout, which every project shares. */
class FScooterUtilsLayoutGuard
{
public:
	FScooterUtilsLayoutGuard()
		: bCouldSave(CanSave())
	{
		SetCanSave(false);
	}

	~FScooterUtilsLayoutGuard()
	{
		SetCanSave(bCouldSave);
	}

	UE_NONCOPYABLE(FScooterUtilsLayoutGuard);

private:
	const bool bCouldSave;

#if UE_VERSION_OLDER_THAN(5, 6, 0)
	static bool CanSave() { return FUnrealEdMisc::Get().IsSavingLayoutOnClosedAllowed(); }
	static void SetCanSave(bool bCanSave) { FUnrealEdMisc::Get().AllowSavingLayoutOnClose(bCanSave); }
#else
	static bool CanSave() { return FGlobalTabmanager::Get()->CanSavePersistentLayouts(); }
	static void SetCanSave(bool bCanSave) { FGlobalTabmanager::Get()->SetCanSavePersistentLayouts(bCanSave); }
#endif
};
