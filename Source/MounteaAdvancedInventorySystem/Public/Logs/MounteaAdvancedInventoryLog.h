// Copyright (C) 2025 Dominik (Pavlicek) Morse. All rights reserved.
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
#include "MounteaAdvancedInventorySystemLogTypes.h"

// Log category declaration
MOUNTEAADVANCEDINVENTORYSYSTEM_API DECLARE_LOG_CATEGORY_EXTERN(LogMounteaAdvancedInventorySystem, Log, All);

MOUNTEAADVANCEDINVENTORYSYSTEM_API void PrintLog(const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration);

// Prints to the log and the screen if AllowedLogging permits the verbosity. Shared by the log macros of every plugin module.
// Safe during module shutdown, when UObjects are already destroyed: only the on-screen message is skipped then.
MOUNTEAADVANCEDINVENTORYSYSTEM_API void PrintFilteredLog(const FLogCategoryBase& Category, EMounteaAdvancedInventoryLoggingVerbosity AllowedLogging,
	const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration);

// Log message convention
//
// Every LOG_INFO / LOG_WARNING / LOG_ERROR message starts with a contextual code:
//
//   [MAI-<AREA>-<NNN>] [<Scope>] <Message>
//
// - MAI: fixed prefix for this plugin.
// - AREA: the feature that owns the code path (table below). Pick it by feature, not by the file the call happens to live in.
// - NNN: three-digit number, unique within its AREA. Assign the next free number once and never reuse it. A removed message retires its number.
// - Scope: optional bracketed function or operation name, e.g. [ProcessItemAdded]. Keep it equal to the function that emits the message.
// - Message: states what happened and, for a failure, what the system did instead.
//
// Severity:
// - LOG_INFO: normal state change or early return that is worth seeing.
// - LOG_WARNING: something was skipped, ignored or fell back; the feature still runs.
// - LOG_ERROR: the feature cannot run as configured, or an invariant is broken.
//
// Areas:
// - ATT: attachments (slots, containers)
// - EQP: equipment
// - LDT: loadouts
// - CRF: crafting
// - UIM: inventory UI managers, widgets and their statics
// - HUD: shared HUD and notifications
// - ITM: items and item templates
// - CFG: global configuration
// - SYS: system statics and utilities
// - PRV: item preview
// - IMP: import and factories
// - EDT: editor tooling, module lifecycle, editor tests (help pages, editor module UI)
// - SET: setup utilities
//
// Example:
// LOG_WARNING(TEXT("[MAI-EQP-001] [Equip Item]: Item Data not valid. No equipment will happen."));

// Logging macro definitions
#define LOG_INFO(Format, ...) \
{ \
FString FormattedMessage = FString::Printf(Format, ##__VA_ARGS__); \
PrintLog(ELogVerbosity::Log, FormattedMessage, FLinearColor(0.0f, 1.0f, 0.0f), 5.0f); \
}

#define LOG_WARNING(Format, ...) \
{ \
FString FormattedMessage = FString::Printf(Format, ##__VA_ARGS__); \
PrintLog(ELogVerbosity::Warning, FormattedMessage, FLinearColor(1.0f, 1.0f, 0.0f), 10.0f); \
}

#define LOG_ERROR(Format, ...) \
{ \
FString FormattedMessage = FString::Printf(Format, ##__VA_ARGS__); \
PrintLog(ELogVerbosity::Error, FormattedMessage, FLinearColor(1.0f, 0.0f, 0.0f), 15.0f); \
}