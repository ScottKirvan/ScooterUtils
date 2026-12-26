// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsSettingsTransfer.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/EngineVersion.h"
#include "ScooterUtilsVersion.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/EnumProperty.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "ScooterUtilsSettingsTransfer"

namespace
{
	const TCHAR* PluginField = TEXT("Plugin");
	const TCHAR* PluginName = TEXT("ScooterUtils");
	const TCHAR* FormatField = TEXT("FormatVersion");
	const TCHAR* ExportedFromField = TEXT("ExportedFrom");
	const TCHAR* SettingsField = TEXT("Settings");
	constexpr int32 FormatVersion = 1;

	// 0.8f is written as 0.8, not 0.800000011920929.
	TSharedPtr<FJsonValue> ExportShortFloat(FProperty* Property, const void* Value)
	{
		const FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property);
		const float Number = FloatProperty ? FloatProperty->GetPropertyValue(Value) : 0.0f;
		if (!FloatProperty || !FMath::IsFinite(Number))
		{
			return nullptr;
		}
		FString Text = FString::Printf(TEXT("%.6g"), Number);
		if (FCString::Atof(*Text) != Number)
		{
			Text = FString::Printf(TEXT("%.9g"), Number);
		}
		return MakeShared<FJsonValueNumberString>(Text);
	}

	TSharedPtr<FJsonValue> ExportValue(FProperty* Property, const void* Value)
	{
		const FJsonObjectConverter::CustomExportCallback Callback = FJsonObjectConverter::CustomExportCallback::CreateStatic(&ExportShortFloat);
		return FJsonObjectConverter::UPropertyToJsonValue(Property, Value, 0, 0, &Callback, nullptr, EJsonObjectConversionFlags::SkipStandardizeCase);
	}

	bool WrongType(const FString& Path, const TCHAR* Expected, FText& OutError)
	{
		OutError = FText::Format(LOCTEXT("WrongType", "\"{0}\" should be {1}."), FText::FromString(Path), FText::FromString(Expected));
		return false;
	}

	// The engine treats names over this length as a fatal error.
	bool FitsInName(const FString& Text)
	{
		return Text.Len() < NAME_SIZE;
	}

	double ClampLikeEditor(const FProperty* Property, double Number)
	{
		const FString& Min = Property->GetMetaData(TEXT("ClampMin"));
		const FString& Max = Property->GetMetaData(TEXT("ClampMax"));
		if (!Min.IsEmpty())
		{
			Number = FMath::Max(Number, FCString::Atod(*Min));
		}
		if (!Max.IsEmpty())
		{
			Number = FMath::Min(Number, FCString::Atod(*Max));
		}
		return Number;
	}

	bool ImportEnum(const UEnum* Enum, const FString& Path, const FJsonValue& Json, int64& OutValue, FText& OutError)
	{
		if (Json.Type != EJson::String || !FitsInName(Json.AsString()))
		{
			return WrongType(Path, TEXT("the name of an option"), OutError);
		}
		OutValue = Enum->GetValueByName(FName(*Json.AsString()), EGetByNameFlags::CheckAuthoredName);
		if (OutValue == INDEX_NONE)
		{
			OutError = FText::Format(LOCTEXT("UnknownOption", "\"{0}\" has an unknown option, \"{1}\"."), FText::FromString(Path), FText::FromString(Json.AsString()));
			return false;
		}
		return true;
	}

	bool ImportNumber(const FNumericProperty* Property, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		double Number = 0.0;
		if (Json.Type != EJson::Number || !Json.TryGetNumber(Number) || !FMath::IsFinite(Number))
		{
			return WrongType(Path, TEXT("a number"), OutError);
		}
		Number = ClampLikeEditor(Property, Number);

		if (Property->IsFloatingPoint())
		{
			if (Property->IsA<FFloatProperty>() && FMath::Abs(Number) > TNumericLimits<float>::Max())
			{
				return WrongType(Path, TEXT("a number in range"), OutError);
			}
			Property->SetFloatingPointPropertyValue(Value, Number);
			return true;
		}

		constexpr double LargestExactInteger = 9007199254740992.0;
		if (Number != FMath::TruncToDouble(Number) || FMath::Abs(Number) > LargestExactInteger || !Property->CanHoldValue(static_cast<int64>(Number)))
		{
			return WrongType(Path, TEXT("a whole number in range"), OutError);
		}
		Property->SetIntPropertyValue(Value, static_cast<int64>(Number));
		return true;
	}

	bool ImportValue(FProperty* Property, const FString& Path, const TSharedPtr<FJsonValue>& Json, void* Value, FText& OutError);

	bool ImportStruct(const FStructProperty* Property, const FString& Path, const TSharedPtr<FJsonValue>& Json, void* Value, FText& OutError)
	{
		if (Json->Type == EJson::String)
		{
			const FString Text = Json->AsString();
			const UScriptStruct::ICppStructOps* Ops = Property->Struct->GetCppStructOps();
			if (!Ops || !Ops->HasImportTextItem() || !FitsInName(Text) || !Property->ImportText_Direct(*Text, Value, nullptr, PPF_None))
			{
				return WrongType(Path, TEXT("a valid value"), OutError);
			}
			return true;
		}
		if (Json->Type != EJson::Object)
		{
			return WrongType(Path, TEXT("an object"), OutError);
		}

		const TSharedPtr<FJsonObject> Object = Json->AsObject();
		for (TFieldIterator<FProperty> It(Property->Struct); It; ++It)
		{
			const TSharedPtr<FJsonValue> Member = Object->TryGetField(It->GetName());
			if (Member.IsValid() && !ImportValue(*It, Path + TEXT(".") + It->GetName(), Member, It->ContainerPtrToValuePtr<void>(Value), OutError))
			{
				return false;
			}
		}
		return true;
	}

	bool ImportArray(const FArrayProperty* Property, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		if (Json.Type != EJson::Array)
		{
			return WrongType(Path, TEXT("a list"), OutError);
		}

		// Emptied first so that members a list entry leaves out get their defaults, not another entry's values.
		const TArray<TSharedPtr<FJsonValue>>& Entries = Json.AsArray();
		FScriptArrayHelper Array(Property, Value);
		Array.EmptyAndAddValues(Entries.Num());
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			if (!ImportValue(Property->Inner, FString::Printf(TEXT("%s[%d]"), *Path, Index), Entries[Index], Array.GetRawPtr(Index), OutError))
			{
				return false;
			}
		}
		return true;
	}

	bool ImportBool(const FBoolProperty* Property, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		if (Json.Type != EJson::Boolean)
		{
			return WrongType(Path, TEXT("true or false"), OutError);
		}
		Property->SetPropertyValue(Value, Json.AsBool());
		return true;
	}

	bool ImportOption(const FNumericProperty* Property, const UEnum* Enum, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		int64 Option = 0;
		if (!ImportEnum(Enum, Path, Json, Option, OutError))
		{
			return false;
		}
		Property->SetIntPropertyValue(Value, Option);
		return true;
	}

	bool ImportString(const FStrProperty* Property, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		if (Json.Type != EJson::String)
		{
			return WrongType(Path, TEXT("text"), OutError);
		}
		Property->SetPropertyValue(Value, Json.AsString());
		return true;
	}

	bool ImportName(const FNameProperty* Property, const FString& Path, const FJsonValue& Json, void* Value, FText& OutError)
	{
		if (Json.Type != EJson::String || !FitsInName(Json.AsString()))
		{
			return WrongType(Path, TEXT("a name"), OutError);
		}
		Property->SetPropertyValue(Value, FName(*Json.AsString()));
		return true;
	}

	bool ImportValue(FProperty* Property, const FString& Path, const TSharedPtr<FJsonValue>& Json, void* Value, FText& OutError)
	{
		if (!Json.IsValid() || Json->IsNull())
		{
			return WrongType(Path, TEXT("a value"), OutError);
		}
		if (Property->ArrayDim == 1)
		{
			if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
			{
				return ImportBool(BoolProperty, Path, *Json, Value, OutError);
			}
			if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(Property))
			{
				return ImportOption(EnumProperty->GetUnderlyingProperty(), EnumProperty->GetEnum(), Path, *Json, Value, OutError);
			}
			if (const FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property))
			{
				const UEnum* Enum = NumericProperty->GetIntPropertyEnum();
				return Enum ? ImportOption(NumericProperty, Enum, Path, *Json, Value, OutError) : ImportNumber(NumericProperty, Path, *Json, Value, OutError);
			}
			if (const FStrProperty* StringProperty = CastField<FStrProperty>(Property))
			{
				return ImportString(StringProperty, Path, *Json, Value, OutError);
			}
			if (const FNameProperty* NameProperty = CastField<FNameProperty>(Property))
			{
				return ImportName(NameProperty, Path, *Json, Value, OutError);
			}
			if (const FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
			{
				return ImportArray(ArrayProperty, Path, *Json, Value, OutError);
			}
			if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property))
			{
				return ImportStruct(StructProperty, Path, Json, Value, OutError);
			}
		}

		return FJsonObjectConverter::JsonValueToUProperty(Json, Property, Value) || WrongType(Path, TEXT("a valid value"), OutError);
	}

	const FBoolProperty* GetEditCondition(const FProperty* Property)
	{
		return FindFProperty<FBoolProperty>(Property->GetOwnerClass(), *Property->GetMetaData(TEXT("EditCondition")));
	}

	FString DescribeEntry(FProperty* Property, const void* Value)
	{
		// Escaped, so that a line break can't make one command look like two or hide the rest of it.
		if (const FStrProperty* StringProperty = CastField<FStrProperty>(Property))
		{
			return StringProperty->GetPropertyValue(Value).ReplaceCharWithEscapedChar();
		}
		FString Text;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
		FJsonSerializer::Serialize(ExportValue(Property, Value).ToSharedRef(), FString(), Writer);
		return Text;
	}
}

ScooterUtilsSettingsTransfer::FImportedValue::FImportedValue(FProperty* InProperty)
	: Property(InProperty), Data(InProperty->AllocateAndInitializeValue())
{
}

ScooterUtilsSettingsTransfer::FImportedValue::~FImportedValue()
{
	Property->DestroyAndFreeValue(Data);
}

bool ScooterUtilsSettingsTransfer::IsTransferable(const FProperty* Property)
{
	return Property->HasAnyPropertyFlags(CPF_Config) && !Property->HasMetaData(TEXT("ScooterUtilsNoTransfer"));
}

FString ScooterUtilsSettingsTransfer::Export(const UObject& Settings)
{
	const TSharedRef<FJsonObject> Values = MakeShared<FJsonObject>();
	for (TFieldIterator<FProperty> It(Settings.GetClass()); It; ++It)
	{
		if (IsTransferable(*It))
		{
			Values->SetField(It->GetName(), ExportValue(*It, It->ContainerPtrToValuePtr<void>(&Settings)));
		}
	}

	const TSharedRef<FJsonObject> ExportedFrom = MakeShared<FJsonObject>();
	ExportedFrom->SetStringField(TEXT("PluginVersion"), FString::Printf(TEXT("%d.%d.%d"), SCOOTER_UTILS_VERSION_MAJOR, SCOOTER_UTILS_VERSION_MINOR, SCOOTER_UTILS_VERSION_PATCH));
	ExportedFrom->SetStringField(TEXT("EngineVersion"), FEngineVersion::Current().ToString(EVersionComponent::Patch));

	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(PluginField, PluginName);
	Root->SetNumberField(FormatField, FormatVersion);
	Root->SetObjectField(ExportedFromField, ExportedFrom);
	Root->SetObjectField(SettingsField, Values);

	FString Json;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Json);
	FJsonSerializer::Serialize(Root, Writer);
	return Json;
}

bool ScooterUtilsSettingsTransfer::Parse(const FString& Json, const UObject& Current, FImport& OutImport, FText& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FText::Format(LOCTEXT("NotJson", "It isn't valid JSON. {0}"), FText::FromString(Reader->GetErrorMessage()));
		return false;
	}

	FString Plugin;
	double Format = 0.0;
	const TSharedPtr<FJsonObject>* Values = nullptr;
	if (!Root->TryGetStringField(PluginField, Plugin) || Plugin != PluginName || !Root->TryGetNumberField(FormatField, Format) || Format < 1.0 || !Root->TryGetObjectField(SettingsField, Values))
	{
		OutError = LOCTEXT("NotSettings", "It isn't a ScooterUtils settings file.");
		return false;
	}
	if (Format > FormatVersion)
	{
		OutError = LOCTEXT("NewerFormat", "It was exported by a newer version of ScooterUtils that uses a different file format.");
		return false;
	}

	FImport Import;
	for (const auto& Entry : (*Values)->Values)
	{
		const FString Key(*Entry.Key);
		FProperty* Property = FitsInName(Key) ? FindFProperty<FProperty>(Current.GetClass(), *Key) : nullptr;
		if (!Property || !IsTransferable(Property))
		{
			Import.IgnoredKeys.Add(Key);
			continue;
		}

		TUniquePtr<FImportedValue> Value = MakeUnique<FImportedValue>(Property);
		Property->CopyCompleteValue(Value->Data, Property->ContainerPtrToValuePtr<void>(&Current));
		if (!ImportValue(Property, Property->GetName(), Entry.Value, Value->Data, OutError))
		{
			return false;
		}
		Import.Values.Add(MoveTemp(Value));
	}

	OutImport = MoveTemp(Import);
	return true;
}

TArray<ScooterUtilsSettingsTransfer::FConfirmation> ScooterUtilsSettingsTransfer::GetConfirmations(const FImport& Import, const UObject& Current)
{
	TArray<FConfirmation> Confirmations;
	for (const TUniquePtr<FImportedValue>& Value : Import.Values)
	{
		FProperty* Property = Value->Property;
		if (!Property->HasMetaData(TEXT("ScooterUtilsConfirmImport")) || Property->Identical(Value->Data, Property->ContainerPtrToValuePtr<void>(&Current)))
		{
			continue;
		}

		FConfirmation Confirmation{Property->GetFName(), Property->GetDisplayNameText()};
		if (const FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
		{
			FScriptArrayHelper Array(ArrayProperty, Value->Data);
			for (int32 Index = 0; Index < Array.Num(); ++Index)
			{
				Confirmation.Lines.Add(DescribeEntry(ArrayProperty->Inner, Array.GetRawPtr(Index)));
			}
		}
		else
		{
			Confirmation.Lines.Add(DescribeEntry(Property, Value->Data));
		}

		if (Confirmation.Lines.Num() > 0)
		{
			Confirmations.Add(MoveTemp(Confirmation));
		}
	}
	return Confirmations;
}

TArray<FName> ScooterUtilsSettingsTransfer::Apply(const FImport& Import, UObject& Settings, const TSet<FName>& SkippedProperties)
{
	TArray<FName> Changed;
	for (const TUniquePtr<FImportedValue>& Value : Import.Values)
	{
		void* Target = Value->Property->ContainerPtrToValuePtr<void>(&Settings);
		if (!SkippedProperties.Contains(Value->Property->GetFName()) && !Value->Property->Identical(Value->Data, Target))
		{
			Value->Property->CopyCompleteValue(Target, Value->Data);
			Changed.Add(Value->Property->GetFName());
		}
	}

	for (TFieldIterator<FProperty> It(Settings.GetClass()); It; ++It)
	{
		// Editor Preferences reports switching an override on or off as a change of the value it controls, and doesn't
		// let a value be edited while its override is off.
		const FBoolProperty* Condition = GetEditCondition(*It);
		const bool bConditionChanged = Condition && Changed.Contains(Condition->GetFName());
		const bool bEditable = !Condition || Condition->GetPropertyValue_InContainer(&Settings);
		if (bConditionChanged || (bEditable && Changed.Contains(It->GetFName())))
		{
			FPropertyChangedEvent Event(*It, EPropertyChangeType::ValueSet);
			Settings.PostEditChangeProperty(Event);
		}
	}
	return Changed;
}

#undef LOCTEXT_NAMESPACE
