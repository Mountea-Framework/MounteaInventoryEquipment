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
#include "UObject/Interface.h"
#include "MounteaAdvancedInventoryLoadoutItemInterface.generated.h"

class UMounteaInventoryItemTemplate;

UINTERFACE(MinimalAPI, Blueprintable, BlueprintType)
class UMounteaAdvancedInventoryLoadoutItemInterface : public UInterface
{
	GENERATED_BODY()
};

class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryLoadoutItemInterface
{
	GENERATED_BODY()

public:
	
	/**
	 * Returns the inventory item template referenced by this loadout entry.
	 *
	 * @return Item template, or nullptr if none is assigned.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Loadouts|Item",
		DisplayName="Get Item Template")
	UMounteaInventoryItemTemplate* GetItemTemplate() const;
	virtual UMounteaInventoryItemTemplate* GetItemTemplate_Implementation() const = 0;
	
	/**
	 * Returns the configured base quantity for this loadout entry.
	 *
	 * @return Base item quantity to grant when random quantity is disabled.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Loadouts|Item",
		DisplayName="Get Quantity")
	int32 GetQuantity() const;
	virtual int32 GetQuantity_Implementation() const = 0;
	
	/**
	 * Checks whether the loadout entry uses a random quantity instead of its base quantity.
	 *
	 * @return True if random quantity is enabled; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Loadouts|Item",
		DisplayName="Is Using Random Quantity")
	bool IsUsingRandomQuantity() const;
	virtual bool IsUsingRandomQuantity_Implementation() const = 0;
	
	/**
	 * Returns the quantity bounds used when random quantity is enabled.
	 *
	 * @return Quantity range with the minimum in X and maximum in Y.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Loadouts|Item",
		DisplayName="Get Random Quantity Range")
	FVector2f GetRandomQuantityRange() const;
	virtual FVector2f GetRandomQuantityRange_Implementation() const = 0;
};
