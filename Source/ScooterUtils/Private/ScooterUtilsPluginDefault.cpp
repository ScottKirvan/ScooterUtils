// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsPluginDefault.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsPluginDefault"

bool ScooterUtilsPluginDefault::Read(const IPlugin &Plugin)
{
	return Plugin.IsEnabledByDefault(true);
}

FString ScooterUtilsPluginDefault::GetDescriptorPath()
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("ScooterUtils"));
	return Plugin.IsValid() ? FPaths::ConvertRelativePathToFull(Plugin->GetDescriptorFileName()) : FString();
}

bool ScooterUtilsPluginDefault::Write(const FString &DescriptorPath, bool bEnabled, FText &OutError)
{
	const FText Path = FText::FromString(DescriptorPath);

	FString Json;
	if (!FFileHelper::LoadFileToString(Json, *DescriptorPath))
	{
		OutError = FText::Format(LOCTEXT("ReadFailed", "Couldn't read the plugin's .uplugin file, so the setting wasn't changed.\n\nLocation: {0}"), Path);
		return false;
	}

	if (IFileManager::Get().IsReadOnly(*DescriptorPath))
	{
		OutError = FText::Format(LOCTEXT("ReadOnly", "The plugin's .uplugin file is read-only, so the setting wasn't changed.\n\nLocation: {0}\n\nMake the file writable, or move the plugin to a folder you can write to."), Path);
		return false;
	}

	TSharedPtr<FJsonObject> Descriptor;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Descriptor) || !Descriptor.IsValid())
	{
		OutError = FText::Format(LOCTEXT("ParseFailed", "The plugin's .uplugin file isn't valid JSON, so the setting wasn't changed.\n\nLocation: {0}"), Path);
		return false;
	}

	Descriptor->SetBoolField(TEXT("EnabledByDefault"), bEnabled);

	FString Output;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Output);
	if (!FJsonSerializer::Serialize(Descriptor.ToSharedRef(), Writer) || !FFileHelper::SaveStringToFile(Output, *DescriptorPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutError = FText::Format(LOCTEXT("WriteFailed", "Couldn't save the plugin's .uplugin file, so the setting wasn't changed.\n\nLocation: {0}\n\nThe folder may be protected, or another program may be using the file."), Path);
		return false;
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
