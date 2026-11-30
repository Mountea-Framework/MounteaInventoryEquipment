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
#include "MounteaAdvancedInventoryFooterToolbarWidgetInterface.generated.h"

struct FMounteaActionsGroup;

class UMounteaInventoryScriptableAction;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryFooterToolbarWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * MounteaAdvancedInventoryFooterToolbarWidgetInterface
 * Bottom bar widget: screen actions and toast messages. Empty marker for now.
 *
 * @see [User Interface](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryFooterToolbarWidgetInterface
{
	GENERATED_BODY()

public:

	/**
	 * Gets the action groups currently displayed by the footer toolbar.
	 *
	 * @return Array of footer action groups available for display or execution.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Get Footer Actions")
	TArray<FMounteaActionsGroup> GetFooterActions() const;
	virtual TArray<FMounteaActionsGroup> GetFooterActions_Implementation() const = 0;

	/**
	 * Replaces the footer toolbar actions with the provided scriptable actions.
	 *
	 * @param NewFooterActions Actions to display or execute from the footer toolbar.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Set Footer Actions")
	void SetFooterActions(const TArray<FMounteaActionsGroup>& NewFooterActions);
	virtual void SetFooterActions_Implementation(const TArray<FMounteaActionsGroup>& NewFooterActions) = 0;

	/**
	 * Adds a scriptable action to the footer toolbar under the specified action group.
	 *
	 * @param NewAction Action to add to the footer toolbar.
	 * @param ActionGroup Footer action group used to categorize or place the action.
	 * @param Order Optional insertion order within the action group. Uses INDEX_NONE to append or use the default ordering behavior.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Add Footer Action")
	void AddFooterAction(UMounteaInventoryScriptableAction* NewAction, UPARAM(meta=(Categories="Mountea_Inventory.UI.ActionGroups")) const FGameplayTag& ActionGroup, int32 Order = INDEX_NONE);
	virtual void AddFooterAction_Implementation(UMounteaInventoryScriptableAction* NewAction, UPARAM(meta=(Categories="Mountea_Inventory.UI.ActionGroups")) const FGameplayTag& ActionGroup, int32 Order = INDEX_NONE) = 0;

	/**
	 * Removes a scriptable action from the footer toolbar.
	 *
	 * @param ActionToRemove Action to remove from the footer toolbar.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Remove Footer Action")
	void RemoveFooterAction(UMounteaInventoryScriptableAction* ActionToRemove);
	virtual void RemoveFooterAction_Implementation(UMounteaInventoryScriptableAction* ActionToRemove) = 0;


};
