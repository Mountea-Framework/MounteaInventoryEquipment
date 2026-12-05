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
#include "MounteaAdvancedInventoryItemSlotsWrapperWidgetInterface.generated.h"

class IMounteaAdvancedInventoryUIManagerInterface;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryItemSlotsWrapperWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedInventoryItemSlotsWrapperWidgetInterface manages container widgets for item slots.
 * Item slots wrapper interfaces handle slot collection management, item addition/removal,
 * and slot selection coordination for inventory slot container widgets.
 *
 * @see [Item Slots](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 * @see IMounteaAdvancedInventoryItemSlotWidgetInterface
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryItemSlotsWrapperWidgetInterface
{
	GENERATED_BODY()

public:

	/**
	 * Adds a representation of the identified item to this slot wrapper.
	 *
	 * @param ItemId Unique identifier of the item to display.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Items",
		DisplayName="Add Item")
	void AddItem(const FGuid& ItemId);
	virtual void AddItem_Implementation(const FGuid& ItemId) = 0;

	/**
	 * Refreshes the identified item in this slot wrapper, optionally targeting a specific slot.
	 *
	 * @param ItemId Unique identifier of the item to refresh.
	 * @param OptionalItemSlot Slot index to refresh, or INDEX_NONE when no particular slot is specified.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Items",
		DisplayName="Update Item")
	void UpdateItem(const FGuid& ItemId, const int32 OptionalItemSlot = INDEX_NONE);
	virtual void UpdateItem_Implementation(const FGuid& ItemId, const int32 OptionalItemSlot = INDEX_NONE) = 0;

	/**
	 * Removes the requested quantity of the identified item from this slot wrapper.
	 *
	 * @param ItemId Unique identifier of the item to be removed.
	 * @param Quantity The number of items to remove. If set to -1, all items with the given ID will be removed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Items",
		DisplayName="Remove Item")
	void RemoveItem(const FGuid& ItemId, const int32 Quantity = -1);
	virtual void RemoveItem_Implementation(const FGuid& ItemId, const int32 Quantity = -1) = 0;

	/**
	 * Retrieves the currently selected item widget.
	 *
	 * @return The selected item widget, or nullptr if no item widget is selected.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Items",
		DisplayName="Get Selected Item Widget")
	UWidget* GetSelectedItemWidget() const;
	virtual UWidget* GetSelectedItemWidget_Implementation() const = 0;

	/**
	 * Attempts to set Item Widget as Selected one.
	 *
	 * @param NewSelectedItemWidget The widget to set as the currently selected item widget.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Items",
		DisplayName="Set Selected Item Widget")
	void SetSelectedItemWidget(UWidget* NewSelectedItemWidget);
	virtual void SetSelectedItemWidget_Implementation(UWidget* NewSelectedItemWidget) = 0;

};
