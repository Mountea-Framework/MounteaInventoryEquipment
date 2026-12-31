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

#include "MounteaAdvancedInventoryLog.h"

#include "MounteaAdvancedInventorySystemLogTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Settings/MounteaAdvancedInventorySettings.h"

// Log category definition
DEFINE_LOG_CATEGORY(LogMounteaAdvancedInventorySystem);

void PrintLog(const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration)
{
	// Keeps the last known value: the settings object no longer exists when modules shut down on exit.
	static EMounteaAdvancedInventoryLoggingVerbosity allowedLogging =
		EMounteaAdvancedInventoryLoggingVerbosity::Warning | EMounteaAdvancedInventoryLoggingVerbosity::Error;

	if (UObjectInitialized())
		allowedLogging = GetDefault<UMounteaAdvancedInventorySettings>()->GetAllowedLoggVerbosity();

	PrintFilteredLog(LogMounteaAdvancedInventorySystem, allowedLogging, Verbosity, Message, Color, Duration);
}

void PrintFilteredLog(const FLogCategoryBase& Category, EMounteaAdvancedInventoryLoggingVerbosity AllowedLogging,
	const ELogVerbosity::Type Verbosity, const FString& Message, FLinearColor Color, float Duration)
{
	EMounteaAdvancedInventoryLoggingVerbosity requiredFlag = EMounteaAdvancedInventoryLoggingVerbosity::None;

	switch (Verbosity)
	{
	case ELogVerbosity::Fatal:
	case ELogVerbosity::Error:
		requiredFlag = EMounteaAdvancedInventoryLoggingVerbosity::Error;
		break;
	case ELogVerbosity::Warning:
	case ELogVerbosity::Verbose:
		requiredFlag = EMounteaAdvancedInventoryLoggingVerbosity::Warning;
		break;
	case ELogVerbosity::Display:
	case ELogVerbosity::Log:
		requiredFlag = EMounteaAdvancedInventoryLoggingVerbosity::Info;
		break;
	default:
		break;
	}

	if (!EnumHasAnyFlags(AllowedLogging, requiredFlag))
		return;

	FMsg::Logf(__FILE__, __LINE__, Category.GetCategoryName(), Verbosity, TEXT("%s"), *Message);

	if (UObjectInitialized() && GWorld)
		UKismetSystemLibrary::PrintString(GWorld, Message, true, true, Color, Duration);
}
