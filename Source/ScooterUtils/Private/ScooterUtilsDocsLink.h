// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

/** Menu action that opens the online user documentation. */
class FScooterUtilsDocsLink : public IScooterUtilsModuleListenerInterface
{
public:
	static constexpr const TCHAR *Url = TEXT("https://www.scottkirvan.com/ScooterUtils/");

	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;
};
