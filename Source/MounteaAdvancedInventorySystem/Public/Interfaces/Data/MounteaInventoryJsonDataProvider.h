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
#include "UObject/Interface.h"
#include "MounteaInventoryJsonDataProvider.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaInventoryJsonDataProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Contract for objects that keep the JSON they were created or imported from
 * (item templates, recipes, loadouts and loadout items).
 * Read it through UMounteaAdvancedInventoryJsonStatics::GetStoredJson.
 *
 * @see [Inventory JSON](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/Json)
 * @see UMounteaAdvancedInventoryJsonStatics
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaInventoryJsonDataProvider
{
	GENERATED_BODY()

public:
	
	/**
	 * Retrieves the stored JSON data represented by this provider.
	 *
	 * @return Stored JSON string.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Data",
		DisplayName="Get Json")
	FString GetStoredJson() const;
	virtual FString GetStoredJson_Implementation() const = 0;
};
