// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "Toolkits/AssetEditorToolkit.h"

DECLARE_LOG_CATEGORY_EXTERN(LogScooterUtils, Log, All);

class IScooterUtilsModuleListenerInterface
{
public:
	virtual ~IScooterUtilsModuleListenerInterface() {};

	virtual void OnStartupModule() {};
	virtual void OnShutdownModule() {};
};

class FScooterUtilsModule : public IModuleInterface
{
public:
	static constexpr const TCHAR* SettingsSectionName = TEXT("sk_UE_Utils");

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	virtual void AddModuleListeners();

	static inline FScooterUtilsModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FScooterUtilsModule>("ScooterUtils");
	}

protected:
	void StartListeners();
	/** Shuts the listeners down in reverse order, so each one can still use those started before it. */
	void StopListeners();

	TArray<TSharedRef<IScooterUtilsModuleListenerInterface>> ModuleListeners;
};
