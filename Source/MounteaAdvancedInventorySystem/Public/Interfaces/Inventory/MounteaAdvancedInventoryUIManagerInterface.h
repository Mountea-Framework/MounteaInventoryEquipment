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
#include "MounteaAdvancedInventoryUIManagerInterface.generated.h"

struct FMounteaInventoryItem;
struct FInventoryNotificationData;

class IMounteaAdvancedInventoryInterface;

class UMounteaSelectableInventoryItemAction;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventoryCategorySelected, const FString&, SelectedCategoryId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventoryItemSelected, const FGuid&, SelectedItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FInventoryUIScreenOpened);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FInventoryUIScreenClosed);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaInventoryCategorySelectedBinding, const FString&, SelectedCategoryId);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaInventoryItemSelectedBinding, const FGuid&, SelectedItemId);

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryUIManagerInterface : public UInterface
{
	GENERATED_BODY()
};

// TODO: Extract the wrapper to more generic global interface/subsystem that will live inside local player

/**
 * IMounteaAdvancedInventoryUIManagerInterface manages user interface operations for inventory systems.
 * UI interfaces handle widget creation, visibility management, category selection, item interaction,
 * notification display, and grid slot management for comprehensive inventory interface control.
 *
 * @see [Inventory UI Interface](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/InventorySystem)
 * @see UMounteaInventoryUIComponent
 * @see FMounteaInventoryGridSlot
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryUIManagerInterface
{
	GENERATED_BODY()

public:
	
	// --- Inventory

	/**
	 * Retrieves the parent inventory associated with this UI.
	 * @return The parent inventory interface.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Manager",
		DisplayName="Get Parent Inventory")
	TScriptInterface<IMounteaAdvancedInventoryInterface> GetParentInventory() const;
	virtual TScriptInterface<IMounteaAdvancedInventoryInterface> GetParentInventory_Implementation() const = 0;

	/**
	 * Sets the parent inventory for this UI.
	 * @param NewParentInventory - The inventory interface to associate.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Manager",
		DisplayName="Set Parent Inventory")
	void SetParentInventory(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory);
	virtual void SetParentInventory_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory) = 0;
	
	/**
	 * Creates and initializes the inventory widget inside the wrapper.
	 *
	 * @return True if the inventory widget was created successfully, otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Inventory",
		DisplayName="Create Inventory Widget")
	bool CreateInventoryWidget();
	virtual bool CreateInventoryWidget_Implementation() = 0;

	/**
	 * Returns the currently active inventory widget.
	 *
	 * @return Inventory widget if available, otherwise nullptr.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Inventory",
		DisplayName="Get Inventory Widget")
	UUserWidget* GetInventoryWidget() const;
	virtual UUserWidget* GetInventoryWidget_Implementation() const = 0;
	
	/**
	 * Sets the inventory UI from outside.
	 *
	 * @param NewInventoryWidget Inventory widget to assign; nullptr clears the reference.
	 * @return True if the assigned widget changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Inventory",
		DisplayName="Set Inventory Widget")
	bool SetInventoryWidget(UUserWidget* NewInventoryWidget);
	virtual bool SetInventoryWidget_Implementation(UUserWidget* NewInventoryWidget) = 0;

	/**
	 * Removes and cleans up the inventory widget.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Inventory",
		DisplayName="Remove Inventory Widget")
	void RemoveInventoryWidget();
	virtual void RemoveInventoryWidget_Implementation() = 0;
	
	// --- Categories
	
	/**
	 * Handles the selection of a category in the inventory UI.
	 * @param SelectedCategoryId The ID of the selected category.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Category",
		DisplayName="Category Selected")
	void CategorySelected(const FString& SelectedCategoryId);
	virtual void CategorySelected_Implementation(const FString& SelectedCategoryId) = 0;

	/**
	 * Retrieves the currently selected category ID.
	 * @return The ID of the currently selected category.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Category",
		DisplayName="Get Selected Category ID")
	FString GetSelectedCategoryId() const;
	virtual FString GetSelectedCategoryId_Implementation() const = 0;
	
	// --- Item

	/**
	 * Retrieves the currently active item widget in the inventory UI.
	 *
	 * This function returns a pointer to the active item widget currently being displayed or interacted with.
	 *
	 * @return A pointer to the UWidget representing the active item widget, or nullptr if no widget is active.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Get Active Item Widget")
	UWidget* GetActiveItemWidget() const;
	virtual UWidget* GetActiveItemWidget_Implementation() const = 0;

	/**
	 * Sets the active item widget in the UI.
	 *
	 * @param NewActiveItemWidget The new widget to be set as the active item widget.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Set Active Item Widget")
	void SetActiveItemWidget(UWidget* NewActiveItemWidget);
	virtual void SetActiveItemWidget_Implementation(UWidget* NewActiveItemWidget) = 0;

	/**
	 * Processes an item that has been added to the inventory.
	 * @param AddedItem The item that has been added to the inventory.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Process Item Added")
	void ProcessItemAdded(const FMounteaInventoryItem& AddedItem);
	virtual void ProcessItemAdded_Implementation(const FMounteaInventoryItem& AddedItem) = 0;

	/**
	 * Processes an item that has been removed from the inventory.
	 * @param RemovedItem The item that has been removed from the inventory.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Process Item Removed")
	void ProcessItemRemoved(const FMounteaInventoryItem& RemovedItem);
	virtual void ProcessItemRemoved_Implementation(const FMounteaInventoryItem& RemovedItem) = 0;

	/**
	 * Processes an item that has been modified in the inventory.
	 * @param ModifiedItem The item that has been modified in the inventory.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Process Item Modified")
	void ProcessItemModified(const FMounteaInventoryItem& ModifiedItem);
	virtual void ProcessItemModified_Implementation(const FMounteaInventoryItem& ModifiedItem) = 0;
	
	/**
	 * Handles the selection of an item in the inventory UI.
	 * @param SelectedItem The GUID of the selected item.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Item Selected")
	void ItemSelected(const FGuid& SelectedItem);
	virtual void ItemSelected_Implementation(const FGuid& SelectedItem) = 0;

	/**
	 * Retrieves the currently active item GUID.
	 * @return The GUID of the currently active item.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|Item",
		DisplayName="Get Active Item GUID")
	FGuid GetActiveItemGuid() const;
	virtual FGuid GetActiveItemGuid_Implementation() const = 0;
	
	// --- Item Actions

	/**
	 * Returns a snapshot of Selectable Item Actions currently waiting in the UI Manager queue.
	 *
	 * The returned array represents the current pending actions stored by the UI Manager. The queue does not
	 * execute actions automatically; actions are expected to drive their own completion/cancellation flow and
	 * notify the UI Manager when they should be removed.
	 *
	 * @return Array of queued Selectable Item Actions.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|ItemActions",
		DisplayName="Get Item Actions Queue")
	TArray<UMounteaSelectableInventoryItemAction*> GetItemActionsQueue() const;
	virtual TArray<UMounteaSelectableInventoryItemAction*> GetItemActionsQueue_Implementation() const = 0;

	/**
	 * Registers (enqueues) a Selectable Item Action together with an optional payload object.
	 *
	 * This queue acts as a lightweight registry of pending UI-gated actions. Enqueuing does not start execution,
	 * tick, or advance any processing. The action itself is responsible for initiating UI interaction, waiting for
	 * approval/decline, and then calling CompleteQueuedAction or CancelQueuedAction to remove itself from the queue.
	 *
	 * @param ItemAction Selectable Item Action to register.
	 * @param Payload Optional data container/context associated with this queued action instance.
	 *
	 * @return True if the action was successfully enqueued, false otherwise (invalid action).
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|ItemActions",
		DisplayName="Enqueue Item Action")
	bool EnqueueItemAction(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload);
	virtual bool EnqueueItemAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload) = 0;

	/**
	 * Removes all queued Selectable Item Actions from the UI Manager queue.
	 *
	 * This function clears the queue registry only. It does not attempt to complete or cancel individual actions,
	 * nor does it notify them. Any UI or async work owned by the actions remains their responsibility.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|ItemActions",
		DisplayName="Empty Item Actions Queue")
	void EmptyItemActionsQueue();
	virtual void EmptyItemActionsQueue_Implementation() = 0;

	/**
	 * Marks the specified queued Selectable Item Action as completed and removes it from the queue.
	 *
	 * This function is typically called by the action itself after its UI-gated flow has been approved and the action
	 * has executed its final logic (e.g. consume amount selected in a modal). The UI Manager uses this call to stop
	 * tracking the action in its pending registry.
	 *
	 * @param ItemAction Selectable Item Action to remove from the queue.
	 * @param Payload Optional payload received for completion of the Action. Usually contains "returned" values (eg. how much quantity was requested to consume).
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|ItemActions",
		DisplayName="Complete Queued Action")
	void CompleteQueuedAction(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload);
	virtual void CompleteQueuedAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload) = 0;

	/**
	 * Cancels the specified queued Selectable Item Action and removes it from the queue.
	 *
	 * This function is typically called by the action itself when the UI-gated flow is declined/cancelled
	 * (e.g. modal closed, user pressed cancel). The UI Manager uses this call to stop tracking the action
	 * in its pending registry.
	 *
	 * @param ItemAction Selectable Item Action to remove from the queue.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Manager|ItemActions",
		DisplayName="Cancel Queued Action")
	void CancelQueuedAction(UMounteaSelectableInventoryItemAction* ItemAction);
	virtual void CancelQueuedAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction) = 0;	
	
	// --- Events
	
	virtual FInventoryCategorySelected& GetOnCategorySelectedHandle() = 0;
	virtual FInventoryItemSelected& GetOnItemSelectedHandle() = 0;
	virtual FInventoryUIScreenOpened& GetOnUIScreenOpenedHandle() = 0;
	virtual FInventoryUIScreenClosed& GetOnUIScreenClosedHandle() = 0;
};
