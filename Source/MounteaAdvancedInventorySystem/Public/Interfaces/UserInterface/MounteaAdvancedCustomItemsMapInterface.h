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
#include "Definitions/MounteaInventoryBaseUIDataTypes.h"
#include "UObject/Interface.h"
#include "MounteaAdvancedCustomItemsMapInterface.generated.h"

struct FGameplayTag;

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedCustomItemsMapInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedCustomItemsMapInterface exposes a small, gameplay-system-agnostic key/value store
 * (GameplayTag -> set of Guids) that any UI Manager (Inventory, Crafting, or future systems) can implement
 * to let Blueprint mark items as belonging to an arbitrary named container (e.g. Favorites, Recently Used).
 *
 * @see [Custom Items Map](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/InventorySystem)
 * @see UMounteaInventoryUIComponent
 * @see UMounteaCraftingParticipantUIComponent
 * @see UMounteaCustomItemsMapStatics
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedCustomItemsMapInterface
{
	GENERATED_BODY()

public:

	/**
	 * Retrieves local custom items map.
	 *
	 * @return Custom items map if any entries are present.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Get Custom Items Map")
	TMap<FGameplayTag,FInventoryUICustomData> GetCustomItemsMap() const;
	virtual TMap<FGameplayTag,FInventoryUICustomData> GetCustomItemsMap_Implementation() const = 0;

	/**
	 * Adds an item ID to the group identified by the tag. Repeated additions keep a single entry for the item.
	 *
	 * @param ItemTag Gameplay tag identifying the group.
	 * @param ItemId ID of the item to add.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Add Custom Item To Map")
	void AddCustomItemToMap(const FGameplayTag& ItemTag, const FGuid& ItemId);
	virtual void AddCustomItemToMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId) = 0;

	/**
	 * Appends entries from another map into the custom items map.
	 * Existing keys will be overwritten with new values.
	 *
	 * @param OtherItems   Map of custom items to merge in.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Append Custom Items Map")
	void AppendCustomItemsMap(const TMap<FGameplayTag, FInventoryUICustomData>& OtherItems);
	virtual void AppendCustomItemsMap_Implementation(const TMap<FGameplayTag, FInventoryUICustomData>& OtherItems) = 0;

	/**
	 * Clears all entries from the custom items map.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Clear Custom Items Map")
	void ClearCustomItemsMap();
	virtual void ClearCustomItemsMap_Implementation() = 0;

	/**
	 * Removes the item ID from the specified group and drops the group if it becomes empty.
	 *
	 * @param ItemTag Gameplay tag identifying the group.
	 * @param ItemId ID of the item to remove.
	 * @return True if the group contained the item and it was removed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Remove Custom Item From Map")
	bool RemoveCustomItemFromMap(const FGameplayTag& ItemTag, const FGuid& ItemId);
	virtual bool RemoveCustomItemFromMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId) = 0;

	/**
	 * Checks whether the item belongs to the group identified by the tag, such as a favorites list.
	 *
	 * @param ItemTag Gameplay tag identifying the group to search.
	 * @param ItemId ID of the item to look up.
	 * @return True if the group contains the item ID.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Custom Items Map",
		DisplayName="Is Item Stored In Custom Map")
	bool IsItemStoredInCustomMap(const FGameplayTag& ItemTag, const FGuid& ItemId);
	virtual bool IsItemStoredInCustomMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId) = 0;
};
