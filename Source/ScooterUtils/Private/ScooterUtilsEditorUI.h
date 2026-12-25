// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Small pieces of editor UI shared by the Scooter Utils menu actions. */
namespace ScooterUtilsEditorUI
{
	/** Logs a warning and shows it as a notification in the corner of the editor. */
	void ShowWarning(const FText &Message);

	/** Opens the Scooter Utilities page in Editor Preferences. */
	void OpenSettings();
}
