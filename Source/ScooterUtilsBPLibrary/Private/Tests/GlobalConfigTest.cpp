// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsBPLibrary.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

namespace
{
	const FString TestSection = TEXT("ScooterUtilsAutomationTest");

	EGlobalConfigResult SetString(const FString& Section, const FString& Key, const FString& Value, EGlobalConfigScope Scope, FString& OutReason)
	{
		FString OutSection, OutKey, OutValue;
		EGlobalConfigScope OutScope;
		return UScooterUtilsBPLibrary::SetGlobalConfigFileString(Section, Key, Value, Scope, OutSection, OutKey, OutValue, OutScope, OutReason);
	}

	FString GetString(const FString& Key, EGlobalConfigScope Scope, EGlobalConfigResult& OutResult)
	{
		FString OutSection, OutKey, OutReason;
		EGlobalConfigScope OutScope;
		return UScooterUtilsBPLibrary::GetGlobalConfigFileString(TestSection, Key, Scope, OutSection, OutKey, OutScope, OutResult, OutReason);
	}

	/** Puts the project's DefaultEditor.ini back as it was. */
	class FProjectConfigGuard
	{
	public:
		FProjectConfigGuard() : Path(FPaths::ConvertRelativePathToFull(FPaths::ProjectConfigDir() / TEXT("DefaultEditor.ini")))
		{
			bExisted = FFileHelper::LoadFileToArray(Contents, *Path, FILEREAD_Silent);
			bWasReadOnly = bExisted && IFileManager::Get().IsReadOnly(*Path);
			SetReadOnly(false);
		}

		~FProjectConfigGuard()
		{
			SetReadOnly(false);
			if (bExisted)
			{
				FFileHelper::SaveArrayToFile(Contents, *Path);
				SetReadOnly(bWasReadOnly);
			}
			else
			{
				IFileManager::Get().Delete(*Path);
			}
			GConfig->EmptySection(*TestSection, GEditorIni);
		}

		void SetReadOnly(bool bReadOnly) const
		{
			FPlatformFileManager::Get().GetPlatformFile().SetReadOnly(*Path, bReadOnly);
		}

		const FString Path;

	private:
		TArray<uint8> Contents;
		bool bExisted = false;
		bool bWasReadOnly = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsGlobalConfigInputTest, "ScooterUtils.GlobalConfig.InvalidInput",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsGlobalConfigInputTest::RunTest(const FString& Parameters)
{
	FString Reason;
	TestEqual("Blank section", SetString(TEXT("  "), TEXT("Key"), TEXT("1"), EGlobalConfigScope::Project, Reason), EGlobalConfigResult::InvalidInput);
	TestFalse("Blank section has a reason", Reason.IsEmpty());
	TestEqual("Blank key", SetString(TestSection, TEXT(""), TEXT("1"), EGlobalConfigScope::Project, Reason), EGlobalConfigResult::InvalidInput);
	TestEqual("Unknown scope", SetString(TestSection, TEXT("Key"), TEXT("1"), static_cast<EGlobalConfigScope>(200), Reason), EGlobalConfigResult::InvalidInput);

	EGlobalConfigResult Result = EGlobalConfigResult::Success;
	GetString(TEXT("Missing"), EGlobalConfigScope::Project, Result);
	TestEqual("Missing key", Result, EGlobalConfigResult::KeyNotFound);
	GetString(TEXT(" "), EGlobalConfigScope::Project, Result);
	TestEqual("Reading a blank key", Result, EGlobalConfigResult::InvalidInput);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsGlobalConfigProjectTest, "ScooterUtils.GlobalConfig.ProjectScope",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsGlobalConfigProjectTest::RunTest(const FString& Parameters)
{
	const FProjectConfigGuard Guard;
	FString Reason;
	TestEqual("Saved", SetString(TestSection, TEXT("Name"), TEXT("Some text"), EGlobalConfigScope::Project, Reason), EGlobalConfigResult::Success);
	TestTrue("Success has no reason", Reason.IsEmpty());

	EGlobalConfigResult Result = EGlobalConfigResult::SaveFailed;
	TestEqual("Read back", GetString(TEXT("Name"), EGlobalConfigScope::Project, Result), FString("Some text"));
	TestEqual("Read result", Result, EGlobalConfigResult::Success);

	FString Contents;
	FFileHelper::LoadFileToString(Contents, *Guard.Path);
	TestTrue("DefaultEditor.ini has the value", Contents.Contains(TEXT("[ScooterUtilsAutomationTest]")) && Contents.Contains(TEXT("Name=Some text")));

	Guard.SetReadOnly(true);
	TestEqual("A read-only file fails", SetString(TestSection, TEXT("Name"), TEXT("Other"), EGlobalConfigScope::Project, Reason), EGlobalConfigResult::SaveFailed);
	TestTrue("and says why", Reason.Contains(TEXT("read-only")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsGlobalConfigUserTest, "ScooterUtils.GlobalConfig.UserScope",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsGlobalConfigUserTest::RunTest(const FString& Parameters)
{
	FString Reason;
	TestEqual("Saved", SetString(TestSection, TEXT("Name"), TEXT("Some text"), EGlobalConfigScope::UserGlobal, Reason), EGlobalConfigResult::Success);
	EGlobalConfigResult Result = EGlobalConfigResult::SaveFailed;
	TestEqual("Read back", GetString(TEXT("Name"), EGlobalConfigScope::UserGlobal, Result), FString("Some text"));
	GConfig->EmptySection(*TestSection, GEditorSettingsIni);
	GConfig->Flush(false, GEditorSettingsIni);
	GetString(TEXT("Name"), EGlobalConfigScope::UserGlobal, Result);
	TestEqual("Cleaned up", Result, EGlobalConfigResult::KeyNotFound);
	return true;
}

#endif
