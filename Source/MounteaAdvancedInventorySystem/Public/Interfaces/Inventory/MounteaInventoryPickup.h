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

#include "Definitions/MounteaInventoryItem.h"
#include "UObject/Interface.h"
#include "MounteaInventoryPickup.generated.h"

class UMounteaInventoryPickupComponent;
class IMounteaAdvancedInventoryInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPickupDepleted, UMounteaInventoryPickupComponent*, PickupComponent, const FMounteaInventoryItem&, LastItem);

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaInventoryPickup : public UInterface
{
	GENERATED_BODY()
};

/** Contract for a world pickup actor or one of its components. A pickup inventory on the same actor owns the dropped stack. */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaInventoryPickup
{
	GENERATED_BODY()

public:
	/**
	 * Allows a provider to veto initialization before native storage commits the detached stack.
	 * @param Item Detached stack proposed for the pickup, including its GUID and instance data.
	 * @return True when initialization is permitted; false leaves native storage unchanged.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Pickup",
		DisplayName="Can Initialize Pickup")
	bool CanInitializePickup(const FMounteaInventoryItem& Item) const;

	/**
	 * Identifies the single-stack inventory that holds the dropped item.
	 * @return A pickup inventory component owned by the same actor as this provider.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Pickup",
		DisplayName="Get Pickup Inventory")
	UMounteaInventoryPickupComponent* GetPickupInventory() const;

	/**
	 * Adds a detached stack to this pickup's empty inventory on authority.
	 * @param Item Detached stack to initialize, preserving its identity and instance data.
	 * @return True when the stack has been accepted.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Pickup",
		DisplayName="Initialize Pickup")
	bool InitializePickup(const FMounteaInventoryItem& Item);

	/**
	 * Changes the authoritative pickup quantity; zero removes the exhausted pickup.
	 * @param Quantity New stack quantity within the item's stack limit.
	 * @return True when the requested quantity was applied.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Pickup",
		DisplayName="Update Pickup Quantity")
	bool UpdatePickupQuantity(int32 Quantity);

	/**
	 * Queries how many units of this storage component's stack the receiving inventory can accept.
	 * @param Target Inventory receiving the pickup stack.
	 * @param Quantity Maximum number of units requested.
	 * @return Number of transferable units on authority, or zero when unavailable.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Pickup",
		DisplayName="Get Pickup Capacity")
	int32 GetPickupCapacity(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, int32 Quantity) const;

	/**
	 * Exposes the native storage depletion event for statics-based subscription.
	 * @return Mutable event fired after the final stack is removed on authority.
	 */
	virtual FOnPickupDepleted& GetOnPickupDepletedEventHandle() = 0;
};
