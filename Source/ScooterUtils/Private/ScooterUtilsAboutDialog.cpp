// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsAboutDialog.h"
#include "ScooterUtilsBuildInfo.h"
#include "ScooterUtilsCredits.h"
#include "ScooterUtilsStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Interfaces/IPluginManager.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsAbout"

namespace
{
	const TCHAR* GitHubUrl = TEXT("https://github.com/ScottKirvan/ScooterUtils");
	constexpr float CopiedMessageSeconds = 2.0f;
}

namespace ScooterUtilsAbout
{
	TArray<FLinkRow> GetLinkRows()
	{
		return {
			{TEXT("ScooterUtils.Docs"), LOCTEXT("DocsTitle", "Documentation"), LOCTEXT("DocsDescription", "Official guide and setup instructions."), LOCTEXT("DocsButton", "Visit"), TEXT("https://www.scottkirvan.com/ScooterUtils/"), true},
			{TEXT("ScooterUtils.Discord"), LOCTEXT("DiscordTitle", "Discord"), LOCTEXT("DiscordDescription", "Chat with other ScooterUtils users and get support."), LOCTEXT("DiscordButton", "Join"), TEXT("https://discord.gg/TN6XJSNK5Y"), false},
			{TEXT("ScooterUtils.Report"), LOCTEXT("ReportTitle", "Report a problem"), LOCTEXT("ReportDescription", "Bugs, ideas or feedback."), LOCTEXT("ReportButton", "Report"), FString(GitHubUrl) + TEXT("/issues/new/choose"), false},
			{TEXT("ScooterUtils.Kofi"), LOCTEXT("KofiTitle", "Buy me a coffee"), LOCTEXT("KofiDescription", "Show your love. Support ScooterUtils and the author."), LOCTEXT("KofiButton", "Give"), TEXT("https://ko-fi.com/ScottKirvan"), false},
		};
	}

	TArray<FFooterLink> GetFooterLinks()
	{
		return {
			{TEXT("ScooterUtils.WhatsNew"), LOCTEXT("WhatsNew", "What's new"), FString(GitHubUrl) + TEXT("/releases")},
			{TEXT("ScooterUtils.Credits"), LOCTEXT("Credits", "Credits"), FString()},
			{TEXT("ScooterUtils.GitHub"), LOCTEXT("GitHub", "GitHub"), GitHubUrl},
		};
	}
}

class SScooterUtilsAboutDialog : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SScooterUtilsAboutDialog) {}
	SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		OnClose = InArgs._OnClose;

		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		for (const ScooterUtilsAbout::FLinkRow& Row : ScooterUtilsAbout::GetLinkRows())
		{
			Rows->AddSlot()
				.AutoHeight()
				.Padding(0.0f, 6.0f)
					[MakeLinkRow(Row)];
		}

		TSharedRef<SHorizontalBox> Footer = SNew(SHorizontalBox);
		for (const ScooterUtilsAbout::FFooterLink& Link : ScooterUtilsAbout::GetFooterLinks())
		{
			Footer->AddSlot()
				.AutoWidth()
				.Padding(2.0f, 0.0f)
					[MakeFooterButton(Link)];
		}

		ChildSlot
			[SNew(SBox)
				 .WidthOverride(420.0f)
					 [SNew(SBorder)
						  .BorderImage(FAppStyle::GetBrush("Brushes.Panel"))
						  .Padding(FMargin(24.0f, 20.0f))
							  [SNew(SVerticalBox)
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Center)
										 [SNew(SImage)
											  .Image(FScooterUtilsStyle::Get().GetBrush("ScooterUtils.Logo"))]
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Center)
									 .Padding(0.0f, 10.0f, 0.0f, 4.0f)
										 [SNew(STextBlock)
											  .Text(LOCTEXT("ProductName", "ScooterUtils"))
											  .Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))]
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .Padding(0.0f, 0.0f, 0.0f, 14.0f)
										 [MakeCopyButton()]
							   + SVerticalBox::Slot()
									 .AutoHeight()
										 [Rows]
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Center)
									 .Padding(0.0f, 6.0f, 0.0f, 0.0f)
										 [Footer]
							   + SVerticalBox::Slot()
									 .AutoHeight()
									 .HAlign(HAlign_Right)
									 .Padding(0.0f, 8.0f, 0.0f, 0.0f)
										 [SNew(SButton)
											  .ButtonStyle(FAppStyle::Get(), "SimpleButton")
											  .OnClicked(this, &SScooterUtilsAboutDialog::HandleClose)
												  [SNew(STextBlock)
													   .Text(LOCTEXT("Close", "Close"))
													   .ColorAndOpacity(FStyleColors::Primary)]]]]];
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		if (InKeyEvent.GetKey() == EKeys::Escape)
		{
			return HandleClose();
		}
		return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

private:
	TSharedRef<SWidget> MakeCopyButton()
	{
		return SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.HAlign(HAlign_Center)
			.ToolTipText(LOCTEXT("CopyTooltip", "Copy build information"))
			.OnClicked(this, &SScooterUtilsAboutDialog::HandleCopy)
				[SNew(SVerticalBox)
				 + SVerticalBox::Slot()
					   .AutoHeight()
					   .HAlign(HAlign_Center)
						   [SNew(STextBlock)
								.Text(ScooterUtilsBuildInfo::GetVersionHeading())
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))]
				 + SVerticalBox::Slot()
					   .AutoHeight()
					   .HAlign(HAlign_Center)
					   .Padding(0.0f, 2.0f, 0.0f, 0.0f)
						   [SNew(STextBlock)
								.Text_Lambda([this]()
											 { return bShowCopied ? LOCTEXT("Copied", "Copied to clipboard.") : FText::FromString(ScooterUtilsBuildInfo::GetBuildLine()); })
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
								.ColorAndOpacity(FSlateColor::UseSubduedForeground())]];
	}

	TSharedRef<SWidget> MakeFooterButton(const ScooterUtilsAbout::FFooterLink& Link)
	{
		return SNew(SBox)
			.WidthOverride(44.0f)
			.HeightOverride(44.0f)
				[SNew(SButton)
					 .ButtonStyle(FAppStyle::Get(), "SimpleButton")
					 .HAlign(HAlign_Center)
					 .VAlign(VAlign_Center)
					 .ToolTipText(Link.Label)
					 .AccessibleText(Link.Label)
					 .OnClicked_Lambda([this, Url = Link.Url]()
									   {
						if (Url.IsEmpty())
						{
							ScooterUtilsCredits::Show(AsShared());
						}
						else
						{
							FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
						}
						return FReply::Handled(); })
						 [SNew(SImage)
							  .Image(FScooterUtilsStyle::Get().GetBrush(Link.IconBrush))
							  .ColorAndOpacity(FSlateColor::UseSubduedForeground())]];
	}

	TSharedRef<SWidget> MakeLinkRow(const ScooterUtilsAbout::FLinkRow& Link)
	{
		const FButtonStyle* ButtonStyle = Link.bPrimary
			? &FAppStyle::Get().GetWidgetStyle<FButtonStyle>("FlatButton.Success")
			: &FAppStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
		const FName TextStyle = Link.bPrimary ? FName("FlatButton.DefaultTextStyle") : FName("ButtonText");
		const FString Url = Link.Url;

		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
				  .AutoWidth()
				  .VAlign(VAlign_Center)
				  .Padding(0.0f, 0.0f, 12.0f, 0.0f)
					  [SNew(SImage)
						   .Image(FScooterUtilsStyle::Get().GetBrush(Link.IconBrush))
						   .ColorAndOpacity(FSlateColor::UseSubduedForeground())]
			+ SHorizontalBox::Slot()
				  .FillWidth(1.0f)
				  .VAlign(VAlign_Center)
					  [SNew(SVerticalBox)
					   + SVerticalBox::Slot()
							 .AutoHeight()
								 [SNew(STextBlock)
									  .Text(Link.Title)
									  .Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))]
					   + SVerticalBox::Slot()
							 .AutoHeight()
								 [SNew(STextBlock)
									  .Text(Link.Description)
									  .Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
									  .ColorAndOpacity(FSlateColor::UseSubduedForeground())
									  .AutoWrapText(true)]]
			+ SHorizontalBox::Slot()
				  .AutoWidth()
				  .VAlign(VAlign_Center)
				  .Padding(12.0f, 0.0f, 0.0f, 0.0f)
					  [SNew(SBox)
						   .WidthOverride(72.0f)
							   [SNew(SButton)
									.ButtonStyle(ButtonStyle)
									.TextStyle(FAppStyle::Get(), TextStyle)
									.HAlign(HAlign_Center)
									.Text(Link.ButtonLabel)
									.ToolTipText(FText::FromString(Url))
									.OnClicked_Lambda([Url]()
													  {
								FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
								return FReply::Handled(); })]];
	}

	FReply HandleCopy()
	{
		FPlatformApplicationMisc::ClipboardCopy(*ScooterUtilsBuildInfo::GetBuildString());
		bShowCopied = true;
		if (TSharedPtr<FActiveTimerHandle> Timer = CopiedTimer.Pin())
		{
			UnRegisterActiveTimer(Timer.ToSharedRef());
		}
		CopiedTimer = RegisterActiveTimer(CopiedMessageSeconds, FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
																										 {
			bShowCopied = false;
			return EActiveTimerReturnType::Stop; }));
		return FReply::Handled();
	}

	FReply HandleClose()
	{
		OnClose.ExecuteIfBound();
		return FReply::Handled();
	}

	FSimpleDelegate OnClose;
	TWeakPtr<FActiveTimerHandle> CopiedTimer;
	bool bShowCopied = false;
};

TSharedRef<SWidget> ScooterUtilsAbout::MakeDialog(FSimpleDelegate OnClose)
{
	return SNew(SScooterUtilsAboutDialog)
		.OnClose(OnClose);
}

void ScooterUtilsAbout::Show()
{
	if (!FSlateApplication::IsInitialized() || !IPluginManager::Get().FindPlugin(TEXT("ScooterUtils")).IsValid())
	{
		return;
	}

	TSharedRef<SWindow> Window = SNew(SWindow)
									 .Title(LOCTEXT("WindowTitle", "About ScooterUtils"))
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

	FSlateApplication::Get().AddModalWindow(Window, FGlobalTabmanager::Get()->GetRootWindow());
}

#undef LOCTEXT_NAMESPACE
