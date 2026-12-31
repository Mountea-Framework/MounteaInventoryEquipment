// Copyright (C) 2026 Dominik (Pavlicek) Morse. All rights reserved.
//
// Developed for the Mountea Framework as a free tool. This solution is provided
// for use and sharing without charge. Redistribution is allowed under the following conditions:
//
// - You may use this solution in commercial products, provided the product is not
//   this solution itself (or unless significant modifications have been made to the solution).
// - You may not resell or redistribute the original, unmodified solution.
//
// For more information, visit: https://mountea.tools

#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMounteaAdvancedInventorySystemEditor, Log, All);

// Editor module logging, filtered by Log Verbosity in UMounteaAdvancedInventorySettingsEditor. Safe in StartupModule and ShutdownModule.
// Message codes follow the convention in the runtime module's Logs/MounteaAdvancedInventoryLog.h.
void PrintEditorLog(const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration);

#define EDITORLOG_INFO(Format, ...) \
PrintEditorLog(ELogVerbosity::Log, FString::Printf(Format, ##__VA_ARGS__), FLinearColor(0.0f, 1.0f, 0.0f), 5.0f)

#define EDITORLOG_WARNING(Format, ...) \
PrintEditorLog(ELogVerbosity::Warning, FString::Printf(Format, ##__VA_ARGS__), FLinearColor(1.0f, 1.0f, 0.0f), 10.0f)

#define EDITORLOG_ERROR(Format, ...) \
PrintEditorLog(ELogVerbosity::Error, FString::Printf(Format, ##__VA_ARGS__), FLinearColor(1.0f, 0.0f, 0.0f), 15.0f)
