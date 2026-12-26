// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class SWidget;

/** The layout and wording follow QuKi-Notes' About dialog, so keep the two alike. */
namespace ScooterUtilsAbout
{
	struct FLinkRow
	{
		FName IconBrush;
		FText Title;
		FText Description;
		FText ButtonLabel;
		FString Url;
		bool bPrimary;
	};

	struct FFooterLink
	{
		FName IconBrush;
		FText Label;
		/** Empty for the button that opens the credits. */
		FString Url;
	};

	TArray<FLinkRow> GetLinkRows();
	TArray<FFooterLink> GetFooterLinks();

	TSharedRef<SWidget> MakeDialog(FSimpleDelegate OnClose);

	/** Opens the modal About dialog. Does nothing when Slate or the plugin styles are unavailable. */
	void Show();
}
