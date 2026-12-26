// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class SWidget;

namespace ScooterUtilsCredits
{
	struct FEntry
	{
		FText Name;
		FText Detail;
		FString Url;
	};

	struct FSection
	{
		FText Title;
		TArray<FEntry> Entries;
	};

	TArray<FSection> GetSections();

	/**
	 * One loop of the credits, as in QuKi-Notes: roll up from below the view at a constant speed until the last line
	 * reaches the middle, fade out, then start again.
	 */
	struct FTimeline
	{
		float EndOffset = 0.0f;
		float RollSeconds = 0.0f;
		float TotalSeconds = 0.0f;

		FTimeline(float ContentHeight, float ViewHeight);

		/** Scroll offset, where 0 has the list just below the view. */
		float GetOffset(float Seconds) const;
		float GetOpacity(float Seconds) const;
	};

	TSharedRef<SWidget> MakeDialog(FSimpleDelegate OnClose);

	/** Opens the credits on top of the window that contains Parent. */
	void Show(const TSharedRef<SWidget> &Parent);
}
