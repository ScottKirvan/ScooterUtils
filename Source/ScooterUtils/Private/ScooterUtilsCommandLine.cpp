// Copyright (c) 2020-2026 Scott Kirvan. All Rights Reserved.

#include "ScooterUtilsCommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
	const FString RhiKey(TEXT("rhi"));
	const FString FeatureLevelKey(TEXT("featurelevel"));
	const FString LiveCodingKey(TEXT("livecoding"));
	const FString MapKey(TEXT("map"));

	TArray<FString> Tokenize(const FString& CommandLine)
	{
		TArray<FString> Tokens;
		const TCHAR* Stream = *CommandLine;
		while (true)
		{
			while (FChar::IsWhitespace(*Stream))
			{
				++Stream;
			}
			if (*Stream == TEXT('\0'))
			{
				return Tokens;
			}

			const bool bQuoted = *Stream == TEXT('"');
			FString Token;
			FParse::Token(Stream, Token, false);
			if (bQuoted)
			{
				Token = TEXT("\"") + Token + TEXT("\"");
			}
			Tokens.Add(MoveTemp(Token));
		}
	}

	FString Join(const TArray<FString>& Tokens)
	{
		return FString::Join(Tokens, TEXT(" "));
	}

	bool IsSwitch(const FString& Token)
	{
		return Token.TrimQuotes().StartsWith(TEXT("-"));
	}

	/** Two tokens with the same key can't both be on a command line. */
	FString GetKey(const FString& Token)
	{
		static const TSet<FString> RhiNames = {TEXT("dx11"), TEXT("d3d11"), TEXT("dx12"), TEXT("d3d12"), TEXT("vulkan"), TEXT("opengl"), TEXT("platformrhi")};
		static const TSet<FString> FeatureLevelNames = {TEXT("sm5"), TEXT("sm6"), TEXT("es31"), TEXT("featureleveles31"), TEXT("featureleveles3_1")};

		const FString Unquoted = Token.TrimQuotes().ToLower();
		FString Name = Unquoted;
		const bool bHasPrefix = Name.RemoveFromStart(TEXT("-")) || Name.RemoveFromStart(TEXT("/"));
		const int32 ValueIndex = Name.Find(TEXT("="));
		const bool bHasValue = ValueIndex != INDEX_NONE;
		if (bHasValue)
		{
			Name.LeftInline(ValueIndex);
		}

		if (bHasPrefix && RhiNames.Contains(Name))
		{
			return RhiKey;
		}
		if (bHasPrefix && FeatureLevelNames.Contains(Name))
		{
			return FeatureLevelKey;
		}
		if (bHasPrefix && Name == TEXT("livecoding"))
		{
			return LiveCodingKey;
		}
		if (!Unquoted.StartsWith(TEXT("-")))
		{
			return MapKey;
		}
		// -log opens the log window but -log=<file> names the log file, so a value makes it a different option.
		return bHasValue ? TEXT("-") + Name + TEXT("=") : TEXT("-") + Name;
	}

	void RemoveKeys(TArray<FString>& Tokens, TSet<FString> Keys)
	{
		// A forced feature level was chosen for the RHI it came with, e.g. -sm6 doesn't work on DX11.
		if (Keys.Contains(RhiKey))
		{
			Keys.Add(FeatureLevelKey);
		}
		Tokens.RemoveAll([&Keys](const FString& Token)
						 { return Keys.Contains(GetKey(Token)); });
	}

	TArray<FString> TokenizeWithoutProject(const FString& CommandLine, const FString& ProjectName)
	{
		TArray<FString> Tokens = Tokenize(CommandLine);

		// The engine appends the environment variable's arguments after this marker, and the new process does it again.
		const int32 EnvironmentIndex = Tokens.IndexOfByKey(TEXT("-EnvAfterHere"));
		if (EnvironmentIndex != INDEX_NONE)
		{
			Tokens.SetNum(EnvironmentIndex);
		}

		if (Tokens.Num() > 0 && !ProjectName.IsEmpty() && Tokens[0].TrimQuotes() == ProjectName)
		{
			Tokens.RemoveAt(0);
		}
		Tokens.RemoveAll([](const FString& Token)
						 {
			const FString Unquoted = Token.TrimQuotes();
			return Unquoted.StartsWith(TEXT("-project="))
				|| (!IsSwitch(Token) && FPaths::GetExtension(Unquoted) == TEXT("uproject")); });
		return Tokens;
	}
}

FString ScooterUtilsCommandLine::RemoveProject(const FString& CommandLine, const FString& ProjectName)
{
	return Join(TokenizeWithoutProject(CommandLine, ProjectName));
}

FString ScooterUtilsCommandLine::RemoveProjectAndMap(const FString& CommandLine, const FString& ProjectName)
{
	TArray<FString> Tokens = TokenizeWithoutProject(CommandLine, ProjectName);
	RemoveKeys(Tokens, {MapKey});
	return Join(Tokens);
}

FString ScooterUtilsCommandLine::AddOptions(const FString& CommandLine, const FString& Options)
{
	const TArray<FString> NewTokens = TokenizeWithoutProject(Options, FString());
	TSet<FString> NewKeys;
	TArray<FString> Added;
	for (const FString& Token : NewTokens)
	{
		const FString Key = GetKey(Token);
		if (IsSwitch(Token))
		{
			Added.RemoveAll([&Key](const FString& Other)
							{ return GetKey(Other) == Key; });
		}
		NewKeys.Add(Key);
		Added.Add(Token);
	}

	TArray<FString> Tokens = Tokenize(CommandLine);
	RemoveKeys(Tokens, NewKeys);
	Tokens.Append(Added);
	return Join(Tokens);
}

FString ScooterUtilsCommandLine::RemoveOption(const FString& CommandLine, const FString& Option)
{
	TArray<FString> Tokens = Tokenize(CommandLine);
	RemoveKeys(Tokens, {GetKey(Option)});
	return Join(Tokens);
}

bool ScooterUtilsCommandLine::HasOption(const FString& CommandLine, const FString& Option)
{
	const FString Key = GetKey(Option);
	return Tokenize(CommandLine).ContainsByPredicate([&Key](const FString& Token)
													 { return GetKey(Token) == Key; });
}
