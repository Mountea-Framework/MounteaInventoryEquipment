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
#include "GameplayTagContainer.h"
#include "UObject/Object.h"

#include "MounteaInventoryScriptableAction.generated.h"

class UMounteaJsonObject;

enum class EInvocationState : uint8
{
	Configured,
	Initializing,
	Ready,
	Executing,
	Pending,
	Finished
};

#define LOCTEXT_NAMESPACE "MounteaInventoryScriptableAction"

/**
 * Shared parent for actions initialized with an inventory, crafting or other provider's payload.
 */
UCLASS(ClassGroup=(Mountea), Abstract, Blueprintable, BlueprintType, DefaultToInstanced, EditInlineNew,
	HideCategories=("Cooking","Collision","Private"),
	meta=(DisplayName="Mountea Scriptable Action"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryScriptableAction : public UObject
{
	GENERATED_BODY()
	
public:
	
	UMounteaInventoryScriptableAction() :
		ActionDisplayName(LOCTEXT("DefaultActionName", "Default Action")),
		ActionPriority(0),
		ActionDescription(LOCTEXT("DefaultActionDescription", "A basic inventory item action"))
	{};
	
	const FGameplayTagContainer& GetItemActionBlockingTags() const
	{
		return this->ItemActionBlockingTags;
	}

	static UMounteaInventoryScriptableAction* CreateInvocation(UObject* Owner, UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Payload,
		const UMounteaJsonObject* Subject = nullptr);
	const UMounteaJsonObject* GetInvocationSubject() const;
	const UMounteaJsonObject* GetContextPayload() const;
	bool ExecuteInvocation();
	bool IsConfiguredAction() const;
	bool IsExecutingInvocation() const;
	bool IsPendingInvocation() const;
	void MarkInvocationPending();
	void FinishInvocation(bool Cancelled);

	/**
	 * Initializes the action with contextual information.
	 * This must be called before executing the action to establish the operating context.
	 * 
	 * @param Payload JSON object which contains Action-specific data.
	 * 
	 * @return True if initialization was successful and action is ready to execute, false if setup failed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Initialize Inventory Action")
	bool InitializeInventoryAction(const UMounteaJsonObject* Payload);
	virtual bool InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload);
	
	/**
	 * Determines whether this action is currently allowed to be executed for the given payload.
	 * 
	 * @param Payload JSON object which contains Action-specific data.
	 * 
	 * @return True if the action can be executed, false if it's currently blocked.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Is Action Allowed")
	bool IsAllowed(const UMounteaJsonObject* Payload) const;
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const;

	/**
	 * Gets a user-friendly reason explaining why the action is not allowed.
	 * 
	 * @param Payload JSON object which contains Action-specific data.
	 * 
	 * @return Localized text explaining why the action is disabled or unavailable.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Get Disallowed Reason")
	FText GetDisallowedReason(const UMounteaJsonObject* Payload) const;
	virtual FText GetDisallowedReason_Implementation(const UMounteaJsonObject* Payload) const;

	/**
	 * Executes the action for the given payload.
	 * 
	 * This is the main entry point for all actions, regardless of implementation type:
	 * - Selectable actions: execute logic and handle UI related work
	 * - Callback actions: Execute logic directly and returns result
	 * 
	 * @param Payload JSON object which contains Action-specific data.
	 * 
	 * @return True if the action was executed successfully, false if it failed.
	 * 
	 * @note Create Initialized Item Action prepares the invocation before Execute Inventory Action dispatches this event.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Execute Inventory Action")
	bool ExecuteInventoryAction(const UMounteaJsonObject* Payload);
	virtual bool ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload);
	
	/**
	 * Cancels the action. Mostly used for delayed actions.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Cancel Inventory Action")
	void CancelInventoryAction();
	virtual void CancelInventoryAction_Implementation();

	/**
	 * Gets the gameplay tag that uniquely identifies this action.
	 * 
	 * @return The gameplay tag used for filtering and identifying this action type.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Get Action Tags")
	FGameplayTagContainer GetInventoryActionTags() const;
	virtual FGameplayTagContainer GetInventoryActionTags_Implementation() const
	{
		return ItemActionTags;
	};
	
	/**
	 * Called once the action has finished or been cancelled, to release its resources.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Inventory Actions",
		DisplayName="Cleanup Action")
	void CleanupInventoryAction();
	virtual void CleanupInventoryAction_Implementation() {};
	
	int32 GetActionPriority() const
	{
		return ActionPriority;
	};
	
protected:
	
	/**
	 * The tag used to identify this action type.
	 * This tag is used for filtering and identifying actions in the UI and logic.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration",
		meta=(Categories="Mountea_Inventory.ItemAction,Mountea_Inventory.ItemActions,ItemAction,Action"))
	FGameplayTagContainer ItemActionTags;

	/**
	 * Logical UI input reserved for this action (for example, Mountea_Inventory.Input.Global.Confirm).
	 * The active UI configuration maps this tag to device keys. Leave empty to allow a positional shortcut.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration",
		meta=(Categories="Input,Mountea_Inventory.Input"))
	FGameplayTag FixedInputTag;
	
	/**
	 * Display name of the action shown in the user interface.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration")
	FText ActionDisplayName;
	
	/**
	 * Priority value used for sorting actions in UI elements.
	 * Higher the value, higher is the priority and earlier is the action displayed.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration")
	int32 ActionPriority = INDEX_NONE;

	/**
	 * Brief description explaining what this action does.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration")
	FText ActionDescription;
	
	/**
	 * List of tags which are disabling the action.
	 * If Item has `QuestItem` tag (temp. quest item), then `Use` would be disabled to avoid soft-locking of the quest.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration",
		meta=(Categories="Mountea_Inventory"))
	FGameplayTagContainer ItemActionBlockingTags;

	/**
	 * ContextPayload is a transient JSON object associated with the inventory action.
	 * It holds contextual information required for initializing or executing the action
	 * and belongs to one activation, from initialization until cleanup.
	 */
	UPROPERTY(Transient, DuplicateTransient, NonTransactional, VisibleAnywhere, BlueprintReadOnly, Category = "Configuration")
	TObjectPtr<UMounteaJsonObject> ContextPayload;

private:

	/** Independent snapshot of the selection captured by the provider for this activation. */
	UPROPERTY(Transient, DuplicateTransient, NonTransactional)
	TObjectPtr<UMounteaJsonObject> InvocationSubject;

	EInvocationState InvocationState = EInvocationState::Configured;
};

#undef LOCTEXT_NAMESPACE
