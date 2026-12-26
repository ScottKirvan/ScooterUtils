// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsAboutDialog.h"
#include "ScooterUtilsBuildInfo.h"
#include "ScooterUtilsCredits.h"
#include "ScooterUtilsStyle.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Styling/SlateStyle.h"
#include "Widgets/SWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FReply PressKey(const TSharedRef<SWidget> &Widget, const FKey &Key)
	{
		return Widget->OnKeyDown(FGeometry(), FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsBuildLineTest, "ScooterUtils.About.BuildLine",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsBuildLineTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsBuildInfo;
	const FString Time = TEXT("2026-10-04 00:05");
	TestEqual(TEXT("The line shows the branch and time"), FormatBuildLine(TEXT("main"), Time), TEXT("main \u00B7 2026-10-04 00:05 UTC"));
	TestEqual(TEXT("An unknown branch is left out"), FormatBuildLine(TEXT(""), Time), TEXT("2026-10-04 00:05 UTC"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsBuildStringTest, "ScooterUtils.About.CopiedBuildString",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsBuildStringTest::RunTest(const FString &Parameters)
{
	using namespace ScooterUtilsBuildInfo;
	const FString Time = TEXT("2026-10-04 00:05");
	TestEqual(TEXT("Everything known"), FormatBuildString(TEXT("1.2.3"), TEXT("main"), Time, TEXT("5.8.0"), TEXT("Windows 11")),
			  TEXT("ScooterUtils 1.2.3 (branch main, built 2026-10-04 00:05 UTC) \u00B7 Unreal Engine 5.8.0 \u00B7 Windows 11"));
	TestEqual(TEXT("Unknown branch and system are left out"), FormatBuildString(TEXT("1.2.3"), TEXT(""), Time, TEXT("5.8.0"), TEXT("")),
			  TEXT("ScooterUtils 1.2.3 (built 2026-10-04 00:05 UTC) \u00B7 Unreal Engine 5.8.0"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsAboutLinksTest, "ScooterUtils.About.Links",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsAboutLinksTest::RunTest(const FString &Parameters)
{
	TArray<FString> Rows;
	for (const ScooterUtilsAbout::FLinkRow &Row : ScooterUtilsAbout::GetLinkRows())
	{
		Rows.Add(Row.Title.ToString());
		TestTrue(Row.Title.ToString() + TEXT(" opens a web page"), Row.Url.StartsWith(TEXT("https://")));
		TestNotNull(Row.Title.ToString() + TEXT(" has an icon"), FScooterUtilsStyle::Get().GetOptionalBrush(Row.IconBrush, nullptr, nullptr));
	}
	TestEqual("The rows match QuKi-Notes", FString::Join(Rows, TEXT(", ")), FString(TEXT("Documentation, Discord, Report a problem, Buy me a coffee")));

	TArray<FString> Footer;
	for (const ScooterUtilsAbout::FFooterLink &Link : ScooterUtilsAbout::GetFooterLinks())
	{
		Footer.Add(Link.Label.ToString());
		TestNotNull(Link.Label.ToString() + TEXT(" has an icon"), FScooterUtilsStyle::Get().GetOptionalBrush(Link.IconBrush, nullptr, nullptr));
	}
	TestEqual("The footer has these links", FString::Join(Footer, TEXT(", ")), FString(TEXT("What's new, Credits, GitHub")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsAboutKeysTest, "ScooterUtils.About.EscapeCloses",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsAboutKeysTest::RunTest(const FString &Parameters)
{
	int32 Closed = 0;
	const FSimpleDelegate OnClose = FSimpleDelegate::CreateLambda([&Closed]()
																  { ++Closed; });
	PressKey(ScooterUtilsAbout::MakeDialog(OnClose), EKeys::Escape);
	TestEqual("Escape closes About", Closed, 1);

	const TSharedRef<SWidget> Credits = ScooterUtilsCredits::MakeDialog(OnClose);
	TestTrue("Down stops the credits", PressKey(Credits, EKeys::Down).IsEventHandled());
	TestEqual("Down doesn't close the credits", Closed, 1);
	PressKey(Credits, EKeys::Escape);
	TestEqual("Escape closes the credits", Closed, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsCreditsTimelineTest, "ScooterUtils.About.CreditsTimeline",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsCreditsTimelineTest::RunTest(const FString &Parameters)
{
	const ScooterUtilsCredits::FTimeline Timeline(400.0f, 340.0f);
	TestEqual("The roll starts below the view", Timeline.GetOffset(0.0f), 0.0f);
	TestEqual("The roll moves 30 pixels a second", Timeline.GetOffset(2.0f), 60.0f, 0.01f);
	TestEqual("It ends with the last line in the middle", Timeline.GetOffset(Timeline.RollSeconds), 570.0f, 0.01f);
	TestEqual("The list is solid while it rolls", Timeline.GetOpacity(Timeline.RollSeconds), 1.0f, 0.01f);
	TestEqual("It's half faded a second later", Timeline.GetOpacity(Timeline.RollSeconds + 1.0f), 0.5f, 0.01f);
	TestEqual("It stays in place while it fades", Timeline.GetOffset(Timeline.RollSeconds + 1.0f), 570.0f, 0.01f);
	TestEqual("Then it starts again", Timeline.GetOffset(Timeline.TotalSeconds + 2.0f), 60.0f, 0.01f);
	TestEqual("A short list still takes five seconds", ScooterUtilsCredits::FTimeline(0.0f, 10.0f).RollSeconds, 5.0f);
	return true;
}

#endif
