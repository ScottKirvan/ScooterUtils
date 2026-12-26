// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtils.h"
#include "Interfaces/IPluginManager.h"
#include "PluginDescriptor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	class FRecordingListener : public IScooterUtilsModuleListenerInterface
	{
	public:
		FRecordingListener(const FString& InName, TArray<FString>& InCalls) : Name(InName), Calls(InCalls) {}

		virtual void OnStartupModule() override { Calls.Add(Name + TEXT(" started")); }
		virtual void OnShutdownModule() override { Calls.Add(Name + TEXT(" stopped")); }

	private:
		FString Name;
		TArray<FString>& Calls;
	};

	class FRecordingModule : public FScooterUtilsModule
	{
	public:
		virtual void AddModuleListeners() override
		{
			ModuleListeners.Add(MakeShared<FRecordingListener>(TEXT("A"), Calls));
			ModuleListeners.Add(MakeShared<FRecordingListener>(TEXT("B"), Calls));
		}

		using FScooterUtilsModule::StartListeners;
		using FScooterUtilsModule::StopListeners;

		TArray<FString> Calls;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsModuleListenersTest, "ScooterUtils.Module.ListenersShutDown",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsModuleListenersTest::RunTest(const FString& Parameters)
{
	FRecordingModule Module;
	Module.StartListeners();
	Module.StopListeners();
	Module.StopListeners();
	return TestEqual("Each listener starts once and stops once, last started first", FString::Join(Module.Calls, TEXT(", ")),
					 FString("A started, B started, B stopped, A stopped"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScooterUtilsIndependentTest, "ScooterUtils.Module.DoesNotReferenceScooterJSON",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FScooterUtilsIndependentTest::RunTest(const FString& Parameters)
{
	// Unreal treats even an optional reference as a dependency: it turns ScooterJSON on when the project turned it off,
	// and turning ScooterJSON off in the Plugins window turns ScooterUtils off too.
	const TSharedPtr<IPlugin> ScooterUtils = IPluginManager::Get().FindPlugin(TEXT("ScooterUtils"));
	if (TestTrue("ScooterUtils is found", ScooterUtils.IsValid()))
	{
		TestFalse("It references ScooterJSON", ScooterUtils->GetDescriptor().Plugins.ContainsByPredicate([](const FPluginReferenceDescriptor& Reference)
																										 { return Reference.Name == TEXT("ScooterJSON"); }));
	}
	return true;
}

#endif
