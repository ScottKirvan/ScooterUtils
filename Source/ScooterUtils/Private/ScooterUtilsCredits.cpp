// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCredits.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Layout/WidgetPath.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Widgets/Colors/SComplexGradient.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

#define LOCTEXT_NAMESPACE "ScooterUtilsCredits"

namespace
{
	constexpr float RollSpeed = 30.0f;
	constexpr float MinRollSeconds = 5.0f;
	constexpr float FadeSeconds = 2.0f;
	constexpr float ViewHeight = 340.0f;
	constexpr float EdgeFadeHeight = ViewHeight * 0.12f;

	bool IsReducedMotionOn()
	{
#if PLATFORM_WINDOWS
		Windows::BOOL bAnimationsOn = 1;
		return ::SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &bAnimationsOn, 0) && !bAnimationsOn;
#else
		return false;
#endif
	}
}

namespace ScooterUtilsCredits
{
	TArray<FSection> GetSections()
	{
		return {
			{LOCTEXT("CreatedBy", "CREATED BY"),
			 {{LOCTEXT("ScottKirvan", "Scott Kirvan"), FText(), TEXT("https://www.scottkirvan.com")}}},
			{LOCTEXT("BuiltWith", "BUILT WITH"),
			 {{LOCTEXT("UnrealEngine", "Unreal Engine"), LOCTEXT("UnrealEngineDetail", "Epic Games \u2014 the editor ScooterUtils extends"), TEXT("https://www.unrealengine.com")},
			  {LOCTEXT("Lucide", "Lucide"), LOCTEXT("LucideDetail", "ISC License \u2014 the icons"), TEXT("https://lucide.dev")},
			  {LOCTEXT("VitePress", "VitePress"), LOCTEXT("VitePressDetail", "MIT License \u2014 the documentation site"), TEXT("https://vitepress.dev")}}},
		};
	}

	FTimeline::FTimeline(float ContentHeight, float InViewHeight)
	{
		EndOffset = FMath::Max(0.0f, InViewHeight) * 0.5f + FMath::Max(0.0f, ContentHeight);
		RollSeconds = FMath::Max(MinRollSeconds, EndOffset / RollSpeed);
		TotalSeconds = RollSeconds + FadeSeconds;
	}

	float FTimeline::GetOffset(float Seconds) const
	{
		return EndOffset * FMath::Min(1.0f, FMath::Fmod(Seconds, TotalSeconds) / RollSeconds);
	}

	float FTimeline::GetOpacity(float Seconds) const
	{
		return FMath::Clamp((TotalSeconds - FMath::Fmod(Seconds, TotalSeconds)) / FadeSeconds, 0.0f, 1.0f);
	}
}

class SScooterUtilsCreditsDialog : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SScooterUtilsCreditsDialog) {}
	SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		OnClose = InArgs._OnClose;
		bRolling = !IsReducedMotionOn();

		ChildSlot
			[SNew(SBox)
				 .WidthOverride(340.0f)
					 [SNew(SBorder)
						  .BorderImage(FAppStyle::GetBrush("Brushes.Panel"))
						  .Padding(FMargin(20.0f, 16.0f))
							  [SNew(SVerticalBox)
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Center)
									 .Padding(0.0f, 0.0f, 0.0f, 8.0f)
										 [SNew(STextBlock)
											  .Text(LOCTEXT("Heading", "Credits"))
											  .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))]
							   + SVerticalBox::Slot()
									 .AutoHeight()
										 [SNew(SBox)
											  .HeightOverride(ViewHeight)
												  [SNew(SOverlay)
												   + SOverlay::Slot()
													   [SAssignNew(ScrollBox, SScrollBox)
															.ScrollBarVisibility(bRolling ? EVisibility::Collapsed : EVisibility::Visible)
															.OnUserScrolled(this, &SScooterUtilsCreditsDialog::HandleUserScrolled)
														+ SScrollBox::Slot()
															[MakeSpacer(1.0f)]
														+ SScrollBox::Slot()
															[SAssignNew(Track, SBox)
																 .RenderOpacity(bRolling ? 0.0f : 1.0f)
																	 [MakeTrack()]]
														+ SScrollBox::Slot()
															[MakeSpacer(0.5f)]]
												   + SOverlay::Slot()
														 .VAlign(VAlign_Top)
															 [MakeEdgeFade(true)]
												   + SOverlay::Slot()
														 .VAlign(VAlign_Bottom)
															 [MakeEdgeFade(false)]]]
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Right)
									 .Padding(0.0f, 12.0f, 0.0f, 0.0f)
										 [SNew(SButton)
											  .ButtonStyle(FAppStyle::Get(), "SimpleButton")
											  .OnClicked(this, &SScooterUtilsCreditsDialog::HandleClose)
												  [SNew(STextBlock)
													   .Text(LOCTEXT("Close", "Close"))
													   .ColorAndOpacity(FStyleColors::Primary)]]]]];

		if (bRolling)
		{
			RegisterActiveTimer(0.0f, FWidgetActiveTimerDelegate::CreateSP(this, &SScooterUtilsCreditsDialog::Roll));
		}
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		if (InKeyEvent.GetKey() == EKeys::Escape)
		{
			return HandleClose();
		}
		if (InKeyEvent.GetKey() == EKeys::Down)
		{
			StopRolling();
			return FReply::Handled();
		}
		return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

	virtual FReply OnPreviewMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (ScrollBox->GetTickSpaceGeometry().IsUnderLocation(MouseEvent.GetScreenSpacePosition()))
		{
			StopRolling();
		}
		return FReply::Unhandled();
	}

	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override
	{
		if (NewWidgetPath.ContainsWidget(ScrollBox.Get()))
		{
			StopRolling();
		}
	}

private:
	TSharedRef<SWidget> MakeSpacer(float ViewFraction)
	{
		return SNew(SBox)
			.HeightOverride_Lambda([this, ViewFraction]()
								   { return FOptionalSize(bRolling ? ViewHeight * ViewFraction : 0.0f); });
	}

	TSharedRef<SWidget> MakeEdgeFade(bool bTop)
	{
		const FLinearColor Solid = FStyleColors::Panel.GetSpecifiedColor();
		const FLinearColor Clear = Solid.CopyWithNewOpacity(0.0f);
		return SNew(SBox)
			.HeightOverride(EdgeFadeHeight)
			.Visibility_Lambda([this]()
							   { return bRolling ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[SNew(SComplexGradient)
					 .GradientColors(bTop ? TArray<FLinearColor>{Solid, Clear} : TArray<FLinearColor>{Clear, Solid})
					 .Orientation(Orient_Horizontal)];
	}

	TSharedRef<SWidget> MakeTrack()
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		for (const ScooterUtilsCredits::FSection& Section : ScooterUtilsCredits::GetSections())
		{
			List->AddSlot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(0.0f, 0.0f, 0.0f, 6.0f)
					[SNew(STextBlock)
						 .Text(Section.Title)
						 .Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						 .ColorAndOpacity(FSlateColor::UseSubduedForeground())];
			for (const ScooterUtilsCredits::FEntry& Entry : Section.Entries)
			{
				List->AddSlot()
					.AutoHeight()
					.HAlign(HAlign_Center)
						[SNew(SHyperlink)
							 .Text(Entry.Name)
							 .ToolTipText(FText::FromString(Entry.Url))
							 .OnNavigate_Lambda([Url = Entry.Url]()
												{ FPlatformProcess::LaunchURL(*Url, nullptr, nullptr); })];
				List->AddSlot()
					.AutoHeight()
					.Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[MakeMutedText(Entry.Detail)];
			}
			List->AddSlot()
				.AutoHeight()
					[SNew(SBox)
						 .HeightOverride(14.0f)];
		}
		List->AddSlot()
			.AutoHeight()
			.Padding(12.0f, 4.0f, 12.0f, 8.0f)
				// Epic's Fan Content Policy requires this exact wording: https://legal.epicgames.com/epicgames/fan-art-policy
				[MakeMutedText(INVTEXT("Portions of the materials used are trademarks and/or copyrighted works of Epic Games, Inc. All rights reserved by Epic. This material is not official and is not endorsed by Epic."))];
		List->AddSlot()
			.AutoHeight()
			.Padding(12.0f, 4.0f, 12.0f, 8.0f)
				[MakeMutedText(LOCTEXT("Notice", "Discord, GitHub, and Ko-fi are trademarks of their respective owners. ScooterUtils is not affiliated with or endorsed by them."))];
		return List;
	}

	TSharedRef<SWidget> MakeMutedText(const FText& Text)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.Justification(ETextJustify::Center)
			.AutoWrapText(true)
			.Visibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}

	EActiveTimerReturnType Roll(double InCurrentTime, float InDeltaTime)
	{
		if (!bRolling)
		{
			return EActiveTimerReturnType::Stop;
		}

		// Text wraps only once it has been laid out, so the height isn't known on the first frame.
		if (Track->GetTickSpaceGeometry().GetLocalSize().Y > 0.0f)
		{
			const ScooterUtilsCredits::FTimeline Timeline(Track->GetDesiredSize().Y, ViewHeight);
			ScrollBox->SetScrollOffset(Timeline.GetOffset(RollTime));
			Track->SetRenderOpacity(Timeline.GetOpacity(RollTime));
			RollTime += InDeltaTime;
		}
		return EActiveTimerReturnType::Continue;
	}

	void HandleUserScrolled(float ScrollOffset)
	{
		StopRolling();
	}

	void StopRolling()
	{
		if (!bRolling)
		{
			return;
		}
		bRolling = false;
		Track->SetRenderOpacity(1.0f);
		ScrollBox->SetScrollBarVisibility(EVisibility::Visible);
		ScrollBox->SetScrollOffset(FMath::Max(0.0f, ScrollBox->GetScrollOffset() - ViewHeight));
	}

	FReply HandleClose()
	{
		OnClose.ExecuteIfBound();
		return FReply::Handled();
	}

	FSimpleDelegate OnClose;
	TSharedPtr<SScrollBox> ScrollBox;
	TSharedPtr<SBox> Track;
	float RollTime = 0.0f;
	bool bRolling = false;
};

TSharedRef<SWidget> ScooterUtilsCredits::MakeDialog(FSimpleDelegate OnClose)
{
	return SNew(SScooterUtilsCreditsDialog)
		.OnClose(OnClose);
}

void ScooterUtilsCredits::Show(const TSharedRef<SWidget>& Parent)
{
	TSharedRef<SWindow> Window = SNew(SWindow)
									 .Title(LOCTEXT("WindowTitle", "ScooterUtils Credits"))
									 .SizingRule(ESizingRule::Autosized)
									 .AutoCenter(EAutoCenter::PreferredWorkArea)
									 .SupportsMaximize(false)
									 .SupportsMinimize(false);
	TWeakPtr<SWindow> WeakWindow = Window;
	TSharedRef<SWidget> Dialog = MakeDialog(FSimpleDelegate::CreateLambda([WeakWindow]()
																		  {
		if (TSharedPtr<SWindow> PinnedWindow = WeakWindow.Pin())
		{
			PinnedWindow->RequestDestroyWindow();
		} }));
	Window->SetContent(Dialog);
	Window->SetWidgetToFocusOnActivate(Dialog);
	FSlateApplication::Get().AddModalWindow(Window, FSlateApplication::Get().FindWidgetWindow(Parent));
}

#undef LOCTEXT_NAMESPACE
