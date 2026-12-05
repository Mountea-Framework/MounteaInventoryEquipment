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

class UMounteaJsonObject;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryFooterToolbarWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * MounteaAdvancedInventoryFooterToolbarWidgetInterface
 * Bottom bar widget that presents JSON-backed groups of screen actions.
 *
 * @see [User Interface](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryFooterToolbarWidgetInterface
{
	GENERATED_BODY()

public:

	/**
	 * Gets a FooterActionsSnapshot of the action groups currently displayed by the footer toolbar.
	 * Each entry in "groups" contains "groupId" and "entries", an array of ItemSelected_ItemAction payloads.
	 *
	 * @return JSON snapshot preserving the displayed order and each configured action's context provider and captured subject, or nullptr when unavailable.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Get Footer Actions")
	UMounteaJsonObject* GetFooterActions() const;
	virtual UMounteaJsonObject* GetFooterActions_Implementation() const = 0;

	/**
	 * Replaces the actions in the group identified by an ItemSelected_ItemActions payload.
	 * Other groups remain unchanged. An empty "actions" array clears the identified group.
	 *
	 * @param Payload JSON containing "groupId", "actions" and optional "itemActionWidgetClass". Supply "actionContext" and the captured "subject" for activation.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Set Footer Actions")
	void SetFooterActions(const UMounteaJsonObject* Payload);
	virtual void SetFooterActions_Implementation(const UMounteaJsonObject* Payload) = 0;

	/**
	 * Adds an action to a footer group using an ItemSelected_ItemAction payload.
	 *
	 * @param Payload JSON containing "groupId" and "action" with optional "order" and "itemActionWidgetClass". Supply "actionContext" and the captured "subject" for activation.
	 * Omitted "order" or INDEX_NONE appends the action to the group.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Add Footer Action")
	void AddFooterAction(const UMounteaJsonObject* Payload);
	virtual void AddFooterAction_Implementation(const UMounteaJsonObject* Payload) = 0;

	/**
	 * Removes the action identified by a FooterActionRemove payload from its footer group.
	 *
	 * @param Payload JSON containing "groupId" and "action" identifying the entry to remove.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Remove Footer Action")
	void RemoveFooterAction(const UMounteaJsonObject* Payload);
	virtual void RemoveFooterAction_Implementation(const UMounteaJsonObject* Payload) = 0;

	/**
	 * Clears one footer action group, or all groups when no payload is supplied.
	 *
	 * @param Payload FooterActionsReset JSON containing "groupId", or nullptr to clear every group.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Footer",
		DisplayName="Reset Footer Actions")
	void ResetFooterActions(const UMounteaJsonObject* Payload = nullptr);
	virtual void ResetFooterActions_Implementation(const UMounteaJsonObject* Payload = nullptr) = 0;

};
