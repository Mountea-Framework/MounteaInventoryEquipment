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
#include "MounteaAdvancedInventoryItemActionWidgetInterface.generated.h"

struct FMounteaItemActionData;

class UWidget;
class UMounteaJsonObject;
class UMounteaInventoryScriptableAction;
class UMounteaSelectableInventoryItemAction;
class IMounteaAdvancedInventoryUIManagerInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemActionSelected, const UUserWidget*, SelectedItemActionWidget);

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryItemActionWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedInventoryItemActionWidgetInterface defines individual item action widget functionality.
 * Item action interfaces manage individual actionable buttons and controls for inventory item operations
 * such as use, equip, drop, and other context-specific item interactions.
 *
 * @see [Item Actions](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 * @see IMounteaAdvancedInventoryItemActionsContainerWidgetInterface
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryItemActionWidgetInterface
{
	GENERATED_BODY()

public:

	/**
	 * Initializes this action widget for the selected item identified by the payload.
	 *
	 * @param Payload ItemSelected_ItemAction JSON containing "groupId" and "action" with optional "order" and "itemActionWidgetClass". Supply both "inventory" and "itemGuid" for item-targeted actions.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Item Actions",
		DisplayName="Initialize Inventory Action")
	void InitializeInventoryAction(const UMounteaJsonObject* Payload);
	virtual void InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload) = 0;

	/**
	 * Checks whether the action represented by this widget is currently enabled.
	 *
	 * @return True if the action is enabled; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Item Actions",
		DisplayName="Is Action Enabled")
	bool IsActionEnabled() const;
	virtual bool IsActionEnabled_Implementation() const = 0;

	/**
	 * Checks if the item action is valid for execution.
	 * 
	 * @return True if the action is valid, false otherwise.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Item Actions",
		DisplayName="Is Action Valid")
	bool IsActionValid() const;
	virtual bool IsActionValid_Implementation() const = 0;

	/**
	 * Executes the item action when triggered by the user.
	 * 
	 * This function is typically called when the user clicks or interacts with the item action button.
	 * It should handle the logic for performing the action, such as using, equipping, or dropping the item.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Item Actions",
		DisplayName="Execute Item Action")
	void ExecuteItemAction();
	virtual void ExecuteItemAction_Implementation() = 0;

	/**
	 * Retrieves the item action class associated with this widget.
	 * 
	 * @return The soft class reference to the item action.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Item Actions",
		DisplayName="Get Item Action")
	TSoftClassPtr<UMounteaInventoryScriptableAction> GetItemAction() const;
	virtual TSoftClassPtr<UMounteaInventoryScriptableAction> GetItemAction_Implementation() const = 0;
};
