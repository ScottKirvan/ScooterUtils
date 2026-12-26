// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsPluginDefault.h"
#include "ScooterUtilsSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PluginDescriptor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsPluginDefaultReadTest, "ScooterUtils.PluginDefault.MatchesEngine",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsPluginDefaultReadTest::RunTest(const FString& Parameters)
{
	int32 Checked = 0;
	for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetDiscoveredPlugins())
	{
		if (Plugin->GetLoadedFrom() == EPluginLoadedFrom::Engine && Plugin->GetDescriptor().EnabledByDefault == EPluginEnabledByDefault::Unspecified)
		{
			++Checked;
			if (ScooterUtilsPluginDefault::Read(*Plugin))
			{
				AddError(FString::Printf(TEXT("%s is in the engine and doesn't say whether it's enabled, so it's off by default"), *Plugin->GetName()));
				break;
			}
		}
	}
	TestTrue("The engine has plugins without the value", Checked > 0);

	const TSharedPtr<IPlugin> ScooterUtils = IPluginManager::Get().FindPlugin(TEXT("ScooterUtils"));
	if (TestTrue("ScooterUtils is found", ScooterUtils.IsValid()))
	{
		TestEqual("The setting shows the plugin's own value", GetDefault<UScooterUtilsSettings>()->bPluginEnabledByDefault, ScooterUtilsPluginDefault::Read(*ScooterUtils));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsPluginDefaultWriteTest, "ScooterUtils.PluginDefault.Write",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsPluginDefaultWriteTest::RunTest(const FString& Parameters)
{
	const FString Path = FPaths::CreateTempFilename(*FPaths::ProjectIntermediateDir(), TEXT("ScooterUtilsTest"), TEXT(".uplugin"));
	auto GetContents = [&Path]()
	{
		FString Contents;
		FFileHelper::LoadFileToString(Contents, *Path);
		return Contents;
	};
	FText Error;

	FFileHelper::SaveStringToFile(TEXT("{ \"FriendlyName\": \"Test\" }"), *Path);
	TestTrue("Turned off", ScooterUtilsPluginDefault::Write(Path, false, Error));
	TestTrue("The value is saved", GetContents().Contains(TEXT("\"EnabledByDefault\": false")));
	TestTrue("Other values are kept", GetContents().Contains(TEXT("\"FriendlyName\": \"Test\"")));
	TestTrue("Turned on", ScooterUtilsPluginDefault::Write(Path, true, Error));
	TestTrue("The new value is saved", GetContents().Contains(TEXT("\"EnabledByDefault\": true")));

	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	PlatformFile.SetReadOnly(*Path, true);
	TestFalse("A read-only file fails", ScooterUtilsPluginDefault::Write(Path, false, Error));
	TestTrue("and says why", Error.ToString().Contains(TEXT("read-only")));
	PlatformFile.SetReadOnly(*Path, false);

	FFileHelper::SaveStringToFile(TEXT("not json"), *Path);
	TestFalse("A damaged file fails", ScooterUtilsPluginDefault::Write(Path, false, Error));
	TestEqual("and is left alone", GetContents(), FString("not json"));

	IFileManager::Get().Delete(*Path);
	TestFalse("A missing file fails", ScooterUtilsPluginDefault::Write(Path, false, Error));
	TestFalse("A plugin that can't be found fails", ScooterUtilsPluginDefault::Write(FString(), false, Error));
	return true;
}

#endif
