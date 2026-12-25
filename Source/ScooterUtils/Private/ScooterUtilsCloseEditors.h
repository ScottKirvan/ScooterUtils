// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

/** Menu action that closes every open asset editor. */
class FScooterUtilsCloseEditors : public IScooterUtilsModuleListenerInterface
{
public:
	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	static bool HasOpenEditors();
	static void CloseAll();
};
