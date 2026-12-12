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

#include "Components/MounteaInventoryComponent.h"
#include "Interfaces/Inventory/MounteaInventoryPickup.h"
#include "MounteaInventoryPickupComponent.generated.h"

/**
 * UMounteaInventoryPickupComponent gives a world actor a lootable inventory that holds a single item stack.
 * The stack replicates to clients for which the actor is relevant. Other inventories can collect part or all of it.
 * When the final unit is removed, the server broadcasts OnPickupDepleted before destroying the owning actor.
 *
 * @see UMounteaInventoryComponent
 * @see IMounteaInventoryPickup
 * @see UMounteaInventoryPickupStatics
 */
UCLASS(ClassGroup=(Mountea), BlueprintType, Blueprintable,
	AutoExpandCategories=("Mountea","Inventory","Mountea|Inventory"),
	HideCategories=("Cooking","Collision"),
	meta=(BlueprintSpawnableComponent, DisplayName="Mountea Inventory Pickup Component"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryPickupComponent : public UMounteaInventoryComponent, public IMounteaInventoryPickup
{
	GENERATED_BODY()

public:

	UMounteaInventoryPickupComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- IMounteaAdvancedInventoryInterface ------------------------------
protected:

	virtual bool CanAddItem_Implementation(const FMounteaInventoryItem& Item) const override;
	virtual bool RemoveItem_Implementation(const FGuid& ItemGuid) override;
	virtual void ClearInventory_Implementation() override;

	// --- IMounteaInventoryPickup ------------------------------
	virtual bool CanInitializePickup_Implementation(const FMounteaInventoryItem& Item) const override;
	virtual UMounteaInventoryPickupComponent* GetPickupInventory_Implementation() const override;
	virtual bool InitializePickup_Implementation(const FMounteaInventoryItem& Item) override;
	virtual bool UpdatePickupQuantity_Implementation(int32 Quantity) override;
	virtual int32 GetPickupCapacity_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, int32 Quantity) const override;

	// --- Class Functions ------------------------------
public:

	/** Reads the inherited inventory's sole stack, including its pickup inventory ownership. */
	FMounteaInventoryItem GetStack() const;

	// --- Events ------------------------------
protected:

	virtual FOnPickupDepleted& GetOnPickupDepletedEventHandle() override
	{
		return OnPickupDepleted;
	};

protected:

	/** Fired on authority after the final stack has been removed and before owner destruction. */
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Pickup|Events")
	FOnPickupDepleted OnPickupDepleted;
};
