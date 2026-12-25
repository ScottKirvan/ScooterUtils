// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "ScooterUtils.h"

class ScooterUtilsMenu : public IScooterUtilsModuleListenerInterface, public TSharedFromThis<ScooterUtilsMenu>
{
public:
	virtual ~ScooterUtilsMenu() {};

	virtual void OnStartupModule() override;
	virtual void OnShutdownModule() override;

	/** The menu shown in the toolbar dropdown and in every window's File menu. Extend it to add actions. */
	static const FName MenuName;

protected:
	TSharedPtr<FUICommandList> CommandList;
	FDelegateHandle SettingsChangedHandle;

	void MapCommands();
	void RegisterMenus();
	static TSharedRef<SWidget> GenerateMenuWidget();
	void OnSettingsChanged(FName PropertyName);
	void UpdateToolbarButton();

	//************************
	// UI Command functions
	void MenuRestartEditor(); // restart editor
	void MenuShowExplorer();  // open project folder
};
