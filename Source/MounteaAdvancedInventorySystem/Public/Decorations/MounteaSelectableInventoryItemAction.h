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
#include "MounteaInventoryScriptableAction.h"
#include "MounteaSelectableInventoryItemAction.generated.h"

class UMounteaCallbackInventoryItemAction;

#define LOCTEXT_NAMESPACE "MounteaInventoryItemActionData"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSelectableActionQueueExecuted, UMounteaSelectableInventoryItemAction*, SelectableAction, UObject*, OptionalPayload);

/**
 * UMounteaSelectableInventoryItemAction provides lightweight inventory actions intended purely for
 * local "UI-level" operations.
 *
 * Selectable Actions are executed directly inside the UI layer and should only handle presentation and
 * interaction flow — for example opening a modal window to select a quantity (eg. when consuming an item),
 * toggling an item as Favorite, showing a confirmation dialog, or previewing action details.
 *
 * ⚠ These actions must never perform gameplay logic or cross-system changes by themselves.
 *
 * If the action requires any execution logic (Inventory updates, Equipment changes, GAS interaction, etc.),
 * use the "CallbackAction" property, which defines the "Callable" sibling of this class:
 * "UMounteaCallbackInventoryItemAction".
 *
 * Example workflow:
 * - Selectable Action requests "Consume" and spawns a modal window to pick quantity
 * - Once confirmed, Selectable Action forwards the request to its "CallbackAction"
 * - Callback Action performs the actual Inventory System operation and any other runtime logic
 *
 * @see [Simple Actions](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/ItemActions)
 * @see UMounteaCallbackInventoryItemAction
 * @see UMounteaInventoryScriptableAction
 */
UCLASS(ClassGroup=(Mountea), Abstract, Blueprintable, 
	HideCategories=("Cooking","Collision","Private"),
	meta=(DisplayName="Selectable Item Action"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaSelectableInventoryItemAction : public UMounteaInventoryScriptableAction
{
	GENERATED_BODY()
	
public:
	
	/**
	 * Event called once Action is completed.
	 * The Event has optional Payload of Object type.
	 */
	UPROPERTY(Transient, DuplicateTransient, BlueprintAssignable, BlueprintReadOnly, Category="Events",
		DisplayName="On Selectable Action Queue Executed")
	FOnSelectableActionQueueExecuted OnSelectableActionQueueExecuted;
	
protected:
	
	/**
	 * Action which will be called if Inventory Item Action is required.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration",
		Instanced)
	TObjectPtr<UMounteaCallbackInventoryItemAction> CallbackAction;

public:
	
	/**
	 * Executes this Selectable Item Action after it has been approved/validated by an external UI flow.
	 *
	 * This function is not a general entry point for inventory actions. Instead, it represents the
	 * continuation step of a Selectable Item Action that was previously initiated via ExecuteInventoryAction(),
	 * enqueued through the UI Manager (QueueItemAction), and then gated by an interactive UI element
	 * (for example a modal confirmation window).
	 *
	 * Typical flow:
	 * - ExecuteInventoryAction() prepares UI context and enqueues this action together with a payload container.
	 * - UI (modal/selection widget) is presented to the user and can modify the payload.
	 * - If the UI flow is cancelled, the action is cancelled/invalidated and ExecuteQueuedAction is never called.
	 * - If the UI flow is approved, the UI notifies the action that it is ready, and ExecuteQueuedAction() is invoked.
	 *
	 * ExecuteQueuedAction() should use the payload as the finalized data container (e.g. quantity to consume)
	 * and complete the action’s logic (apply changes, send commands, update UI, etc.).
	 *
	 * @param OptionalPayload Optional context/data container associated with this queued action instance.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		DisplayName="Execute Queued Action")
	void ExecuteQueuedAction(UObject* OptionalPayload);
	virtual void ExecuteQueuedAction_Implementation(UObject* OptionalPayload);

	/** Delivers the response accepted by the queue manager to the Blueprint continuation. */
	void CompleteQueuedInvocation(UObject* Response);

	/** Claims the response once while the queue manager is dispatching this invocation. */
	bool ClaimCallbackResponse(const UObject* Response);
	
	/**
	 * Determines whether this action should be visible in the UI for the given payload.
	 *
	 * @param Payload JSON object with the InventoryActionSubject definition.
	 *
	 * @return True if the action should be shown in the user interface, false otherwise.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		DisplayName="Is Action Visible")
	bool IsActionVisible(const UMounteaJsonObject* Payload) const;
	virtual bool IsActionVisible_Implementation(const UMounteaJsonObject* Payload) const;
	
	UMounteaCallbackInventoryItemAction* GetCallbackItemAction() const
	{
		return CallbackAction;
	};
	
public:
	
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override;
	virtual bool ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload) override;

private:

	UPROPERTY()
	const UObject* PendingCallbackResponse = nullptr;
};

#undef LOCTEXT_NAMESPACE
