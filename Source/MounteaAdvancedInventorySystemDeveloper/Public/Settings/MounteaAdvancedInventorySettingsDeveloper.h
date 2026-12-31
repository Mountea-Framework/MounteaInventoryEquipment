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
#include "Engine/DeveloperSettings.h"
#include "Logs/MounteaAdvancedInventorySystemLogTypes.h"
#include "MounteaAdvancedInventorySettingsDeveloper.generated.h"

/**
 * Project settings of the developer module (Blueprint graph extensions).
 */
UCLASS(config = MounteaSettings, defaultconfig, meta = (DisplayName = "Mountea Inventory System Settings (Developer)"))
class MOUNTEAADVANCEDINVENTORYSYSTEMDEVELOPER_API UMounteaAdvancedInventorySettingsDeveloper : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UMounteaAdvancedInventorySettingsDeveloper();

	/**
	 * Defines which developer module messages are shown, in the log and on screen.
	 * Independent of the logging verbosity of the other plugin modules.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Logging",
		meta = (Bitmask, BitmaskEnum = "/Script/MounteaAdvancedInventorySystem.EMounteaAdvancedInventoryLoggingVerbosity"))
	uint8 LogVerbosity = static_cast<uint8>(EMounteaAdvancedInventoryLoggingVerbosity::Warning | EMounteaAdvancedInventoryLoggingVerbosity::Error);

public:

#if WITH_EDITOR
	virtual FText GetSectionText() const override
	{
		return NSLOCTEXT("MounteaAdvancedInventorySystemDeveloper", "MounteaSettingsDeveloperName", "Mountea Inventory System (Developer)");
	}

	virtual FText GetSectionDescription() const override
	{
		return NSLOCTEXT("MounteaAdvancedInventorySystemDeveloper", "MounteaSettingsDeveloperDescription", "Default values for Developer Mountea Advanced Inventory Plugin.");
	}

	virtual FName GetContainerName() const override
	{
		return "Project";
	}
#endif
};
