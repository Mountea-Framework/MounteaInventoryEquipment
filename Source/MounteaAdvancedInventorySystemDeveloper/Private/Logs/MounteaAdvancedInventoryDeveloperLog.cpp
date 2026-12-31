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

#include "Logs/MounteaAdvancedInventoryDeveloperLog.h"

#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Settings/MounteaAdvancedInventorySettingsDeveloper.h"

DEFINE_LOG_CATEGORY(LogMounteaAdvancedInventorySystemDeveloper);

void PrintDeveloperLog(const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration)
{
	// Keeps the last known value: the settings object no longer exists when modules shut down on exit.
	static EMounteaAdvancedInventoryLoggingVerbosity allowedLogging =
		EMounteaAdvancedInventoryLoggingVerbosity::Warning | EMounteaAdvancedInventoryLoggingVerbosity::Error;

	if (UObjectInitialized())
		allowedLogging = static_cast<EMounteaAdvancedInventoryLoggingVerbosity>(GetDefault<UMounteaAdvancedInventorySettingsDeveloper>()->LogVerbosity);

	PrintFilteredLog(LogMounteaAdvancedInventorySystemDeveloper, allowedLogging, Verbosity, Message, Color, Duration);
}
