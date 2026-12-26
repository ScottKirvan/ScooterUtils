// DebugPrint.cpp
#include "DebugPrint.h"

DEFINE_LOG_CATEGORY(LogDebugPrint);

bool USUDebugPrint::LogMessage(const FString &LogFile, EDebugLevel Level, const FString &Content, const FString &Context)
{
    const FString Timestamp = GetFormattedTimestamp();
    const FString LevelStr = GetLevelString(Level);

    // Create the full log message with stardate timestamp and context
    FString FullMessage = FString::Printf(TEXT("[%s] %s%s%s: %s"),
                                          *Timestamp,
                                          *Context,
                                          Context.IsEmpty() ? TEXT("") : TEXT(": "),
                                          *LevelStr,
                                          *Content);

    // Critical maps to Error rather than Fatal: a Fatal log terminates the process.
    switch (Level)
    {
    case EDebugLevel::Warning:
        UE_LOG(LogDebugPrint, Warning, TEXT("%s"), *FullMessage);
        break;
    case EDebugLevel::Error:
    case EDebugLevel::Critical:
        UE_LOG(LogDebugPrint, Error, TEXT("%s"), *FullMessage);
        break;
    default:
        UE_LOG(LogDebugPrint, Log, TEXT("%s"), *FullMessage);
        break;
    }

    // Append to log file if specified
    if (!LogFile.IsEmpty())
    {
        const FString OutputPath = FPaths::ProjectLogDir() / LogFile;
        const FString FileMessage = FullMessage + LINE_TERMINATOR;

        return FFileHelper::SaveStringToFile(
            FileMessage,
            *OutputPath,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(),
            FILEWRITE_Append);
    }

    return true;
}

FString USUDebugPrint::GetLevelString(EDebugLevel Level)
{
    switch (Level)
    {
    case EDebugLevel::Info:
        return TEXT("INFO");
    case EDebugLevel::Warning:
        return TEXT("WARNING");
    case EDebugLevel::Error:
        return TEXT("ERROR");
    case EDebugLevel::Critical:
        return TEXT("CRITICAL");
    default:
        return TEXT("UNKNOWN");
    }
}

FString USUDebugPrint::GetFormattedTimestamp()
{
    const FDateTime Now = FDateTime::Now();
    return FString::Printf(TEXT("%04d.%03d.%02d%02d%02d"),
                           Now.GetYear(),
                           Now.GetDayOfYear(),
                           Now.GetHour(),
                           Now.GetMinute(),
                           Now.GetSecond());
}

FString USUDebugPrint::FormatVarArgs(const TCHAR *Format, va_list Args)
{
    // GetVarArgs signals a too-small buffer with -1 or a length >= the buffer size, so grow and retry.
    // The cap stops the loop if a malformed format makes it fail for a reason other than size.
    constexpr int32 MaxBufferSize = 1024 * 1024;
    TArray<TCHAR> Buffer;
    for (int32 BufferSize = 1024;; BufferSize *= 2)
    {
        Buffer.SetNumUninitialized(BufferSize);
        va_list ArgsCopy;
        va_copy(ArgsCopy, Args);
        const int32 Result = FCString::GetVarArgs(Buffer.GetData(), BufferSize, Format, ArgsCopy);
        va_end(ArgsCopy);

        if (Result >= 0 && Result < BufferSize)
        {
            return FString(Buffer.GetData());
        }
        if (BufferSize >= MaxBufferSize)
        {
            Buffer[BufferSize - 1] = TEXT('\0');
            return FString(Buffer.GetData());
        }
    }
}
