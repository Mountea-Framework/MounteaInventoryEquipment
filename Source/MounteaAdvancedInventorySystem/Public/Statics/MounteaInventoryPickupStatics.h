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
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MounteaInventoryPickupStatics.generated.h"

class UMounteaInventoryPickupComponent;
class IMounteaAdvancedInventoryInterface;

DECLARE_DYNAMIC_DELEGATE_TwoParams(FMounteaPickupDepletedBinding, UMounteaInventoryPickupComponent*, PickupComponent, const FMounteaInventoryItem&, LastItem);

/** Blueprint operations for a world actor's single-stack pickup inventory. */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryPickupStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Requests that the inventory drop a stack, forwarding client requests through its inventory implementation.
	 * @param Target Inventory that owns the stack to drop.
	 * @param ItemGuid Identifier of the source stack.
	 * @param Quantity Number of units to detach into the world pickup.
	 * @return True when the inventory accepts the drop request; client results do not confirm server completion.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaSetter),
		meta=(BlueprintInternalUseOnly="true"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Drop Item")
	static bool DropItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity = 1);

	/**
	 * Requests each inventory drop independently, forwarding client requests through its inventory implementation.
	 * @param Target Inventory that owns the stacks to drop.
	 * @param Quantities Number of units requested for each stack identifier.
	 * @return Request results keyed by source stack identifier; client results do not confirm server completion.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaSetter),
		DisplayName="Drop Items")
	static TMap<FGuid, bool> DropItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const TMap<FGuid, int32>& Quantities);

	/**
	 * Checks whether a template's soft actor class can be spawned as an inventory pickup.
	 * @param PickupClass Actor class configured on the item template.
	 * @return True when the class is spawnable and the actor or a default component implements the pickup interface.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaValidate),
		DisplayName="Is Valid Pickup Class")
	static bool IsValidPickupClass(TSoftClassPtr<AActor> PickupClass);

	/**
	 * Resolves the actor's pickup interface first, then its first component implementing the interface.
	 * @param Target World actor or pickup provider component to inspect.
	 * @return The pickup component owned by this actor, or nullptr if unavailable.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaGetter),
		DisplayName="Get Pickup Inventory")
	static UMounteaInventoryPickupComponent* GetPickupInventory(const UObject* Target);

	/**
	 * Checks whether an empty pickup can receive the supplied stack on authority.
	 * @param Target World actor or pickup provider component to inspect.
	 * @param Item Detached item stack proposed for initialization.
	 * @return True when the pickup accepts the stack.
	 */
	UFUNCTION(BlueprintPure, BlueprintAuthorityOnly, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaValidate),
		DisplayName="Can Initialize Pickup")
	static bool CanInitializePickup(UObject* Target, const FMounteaInventoryItem& Item);

	/**
	 * Adds the supplied stack to an empty pickup inventory on authority.
	 * @param Target World actor or pickup provider component to initialize.
	 * @param Item Detached item stack to hand over with its original instance data.
	 * @return True when the pickup has accepted the stack.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaSetter),
		DisplayName="Initialize Pickup")
	static bool InitializePickup(UObject* Target, const FMounteaInventoryItem& Item);

	/**
	 * Reads the world stack from the actor or its pickup component.
	 * @param Target World actor or pickup component to inspect.
	 * @return Current stack owned by the pickup inventory, or an invalid item when empty.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaGetter),
		DisplayName="Get Pickup Item")
	static FMounteaInventoryItem GetPickupItem(const UObject* Target);

	/**
	 * Changes the quantity of an initialized world stack on authority. Zero removes the exhausted pickup actor.
	 * @param Target World actor or pickup component to update.
	 * @param Quantity New stack quantity within the item's stack limit.
	 * @return True when the requested quantity was applied.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaSetter),
		DisplayName="Update Pickup Quantity")
	static bool UpdatePickupQuantity(UObject* Target, int32 Quantity);

	/**
	 * Queries how many units the receiving inventory can currently accept from this pickup on authority.
	 * @param Target Pickup actor or component that owns the world stack.
	 * @param Interactor Actor or context that provides the receiving inventory.
	 * @param Quantity Maximum number of units requested.
	 * @return Number of units that fit, or zero when collection is unavailable.
	 */
	UFUNCTION(BlueprintPure, BlueprintAuthorityOnly, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaGetter),
		DisplayName="Get Pickup Capacity")
	static int32 GetPickupCapacity(UObject* Target, UObject* Interactor, int32 Quantity = 1);

	/**
	 * Transfers up to the requested quantity into the interactor's inventory, forwarding client requests through its owned inventory.
	 * The pickup keeps the unaccepted remainder and is removed when exhausted.
	 * @param Target World actor or pickup component being collected.
	 * @param Interactor Actor, inventory component or context used to resolve the receiving inventory.
	 * @param Quantity Maximum number of units to collect.
	 * @return Number of units moved on authority. Asynchronous client requests return zero.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Pickup",
		meta=(MounteaSetter),
		DisplayName="Collect Pickup")
	static int32 CollectPickup(UObject* Target, UObject* Interactor, int32 Quantity = 1);

	/**
	 * Subscribes to authoritative depletion after the last item is removed and before the pickup actor is destroyed.
	 * @param Target Pickup actor or pickup inventory component to observe.
	 * @param Binding Event to receive the component and the last removed stack.
	 * @return True when the binding is installed.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Pickup|Bindings",
		meta=(MounteaBinding),
		DisplayName="Bind to On Pickup Depleted")
	static bool BindToOnPickupDepleted(UObject* Target, const FMounteaPickupDepletedBinding& Binding);

	/**
	 * Removes a subscription from a pickup's depletion event.
	 * @param Target Pickup actor or pickup inventory component being observed.
	 * @param Binding Previously bound event to remove.
	 * @return True when the supplied binding was valid for removal.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Pickup|Bindings",
		meta=(MounteaBinding),
		DisplayName="Unbind from On Pickup Depleted")
	static bool UnbindFromOnPickupDepleted(UObject* Target, const FMounteaPickupDepletedBinding& Binding);
};
