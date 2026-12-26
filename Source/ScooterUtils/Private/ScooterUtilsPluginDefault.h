// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class IPlugin;

/** The EnabledByDefault value in a plugin's .uplugin file. */
namespace ScooterUtilsPluginDefault
{
	/** Whether new projects enable the plugin. Packaged plugins don't have the value, and then it depends on where the plugin is installed. */
	bool Read(const IPlugin& Plugin);

	/** The full path of this plugin's .uplugin file, or an empty string if the plugin can't be found. */
	FString GetDescriptorPath();

	/** Changes the value in the file. On failure the file is unchanged, and OutError explains why. */
	bool Write(const FString& DescriptorPath, bool bEnabled, FText& OutError);
}
