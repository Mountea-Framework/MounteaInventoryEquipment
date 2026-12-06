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

#include "Components/ActorComponent.h"
#include "Definitions/MounteaInventoryItem.h"
#include "MounteaDroppedItemComponent.generated.h"

/** Carries the inventory stack represented by a dropped world actor. */
UCLASS(ClassGroup=(Mountea), BlueprintType, DisplayName="Dropped Inventory Item")
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaDroppedItemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMounteaDroppedItemComponent();

	/** World stack, including its quantity, durability, and per-item data. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, SaveGame, Category="Mountea|Inventory|Drop")
	FMounteaInventoryItem DroppedItem;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
