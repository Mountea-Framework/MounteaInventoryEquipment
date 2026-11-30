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
#include "MounteaAdvancedEquipmentItemInterface.generated.h"

class UAnimMontage;
enum class EEquipmentItemState : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipmentItemStateChanged, const TScriptInterface<IMounteaAdvancedEquipmentItemInterface>&, EquipmentItem, const EEquipmentItemState, NewState);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FMounteaEquipmentItemStateChangedBinding, const TScriptInterface<IMounteaAdvancedEquipmentItemInterface>&, EquipmentItem, const EEquipmentItemState, NewState);

UINTERFACE(MinimalAPI, Blueprintable, BlueprintType)
class UMounteaAdvancedEquipmentItemInterface : public UInterface
{
	GENERATED_BODY()
};

class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedEquipmentItemInterface
{
	GENERATED_BODY()
	
public:
	
	/**
	 * Returns the preferred named slot for this equipment item.
	 *
	 * @return Preferred equipment slot identifier, or NAME_None if unspecified.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Item Preferred Slot")
	FName GetEquipmentItemPreferredSlot() const;
	virtual FName GetEquipmentItemPreferredSlot_Implementation() const = 0;
	
	/**
	 * Returns the gameplay tag used to find a compatible preferred equipment slot.
	 *
	 * @return Preferred slot gameplay tag.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Preferred Slot Tag")
	FGameplayTag GetEquipmentPreferredSlotTag() const;
	virtual FGameplayTag GetEquipmentPreferredSlotTag_Implementation() const = 0;
	
	/**
	 * Returns this equipment item's current runtime state.
	 *
	 * @return Current equipment item state.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Item State")
	EEquipmentItemState GetEquipmentItemState() const;
	virtual EEquipmentItemState GetEquipmentItemState_Implementation() const = 0;
	
	/**
	 * Changes this equipment item's runtime state.
	 *
	 * @param NewEquipmentItemState State to apply to the equipment item.
	 * @return True if the state changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Equipment Item State")
	bool SetEquipmentItemState(const EEquipmentItemState NewEquipmentItemState);
	virtual bool SetEquipmentItemState_Implementation(const EEquipmentItemState NewEquipmentItemState) = 0;
	
	/**
	 * Checks whether the item should activate automatically when equipped.
	 *
	 * @return True if automatic activation is enabled; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Auto Active")
	bool DoesAutoActive() const;
	virtual bool DoesAutoActive_Implementation() const = 0;
	
	/**
	 * Sets whether the item should activate automatically when equipped.
	 *
	 * @param bValue Whether to enable automatic activation.
	 * @return True if the automatic activation setting changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Auto Active")
	bool SetAutoActive(const bool bValue);
	virtual bool SetAutoActive_Implementation(const bool bValue) = 0;	
	
	/**
	 * Checks whether item activation requires an activation event.
	 *
	 * @return True if an activation event is required; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Require Activation Event")
	bool DoesRequireActivationEvent() const;
	virtual bool DoesRequireActivationEvent_Implementation() const = 0;
	
	/**
	 * Sets whether item activation requires an activation event.
	 *
	 * @param bValue Whether activation should require an event.
	 * @return True if the activation-event setting changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Requires Activation Event")
	bool SetRequiresActivationEvent(const bool bValue);
	virtual bool SetRequiresActivationEvent_Implementation(const bool bValue) = 0;
	
	/**
	 * Returns the animation montage used to activate this equipment item.
	 *
	 * @return Activation montage, or nullptr if none is available.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Activation Animation")
	UAnimMontage* GetActivationAnimation() const;
	virtual UAnimMontage* GetActivationAnimation_Implementation() const = 0;

	/**
	 * Sets the animation montage used to activate this equipment item.
	 *
	 * @param NewActivateAnimation Activation montage to assign; nullptr clears the assignment.
	 * @return True if the assigned montage changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Activation Animation")
	bool SetActivationAnimation(UAnimMontage* NewActivateAnimation);
	virtual bool SetActivationAnimation_Implementation(UAnimMontage* NewActivateAnimation) = 0;

	/**
	 * Checks whether the activation animation should be replicated to other clients.
	 *
	 * @return True if activation animation replication is enabled; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Should Replicate Activation Animation")
	bool ShouldReplicateActivationAnimation() const;
	virtual bool ShouldReplicateActivationAnimation_Implementation() const = 0;

	/**
	 * Checks whether a separate deactivation animation is enabled.
	 *
	 * @return True if a separate deactivation animation should be used; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Use Deactivation Animation")
	bool DoesUseDeactivationAnimation() const;
	virtual bool DoesUseDeactivationAnimation_Implementation() const
	{ return false; }

	/**
	 * Sets whether a separate deactivation animation should be used.
	 *
	 * @param bValue Whether to enable the separate deactivation animation.
	 * @return True if the setting changed; otherwise false, including when unsupported.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Use Deactivation Animation")
	bool SetUseDeactivationAnimation(const bool bValue);
	virtual bool SetUseDeactivationAnimation_Implementation(const bool bValue)
	{ return false; }

	/**
	 * Returns the montage used for deactivation, which may fall back to the activation montage.
	 *
	 * @return Resolved deactivation montage, or nullptr if none is available.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Deactivation Animation")
	UAnimMontage* GetDeactivationAnimation() const;
	virtual UAnimMontage* GetDeactivationAnimation_Implementation() const
	{ return nullptr; }

	/**
	 * Sets the separate animation montage used to deactivate this equipment item.
	 *
	 * @param NewDeactivateAnimation Deactivation montage to assign; nullptr clears the assignment.
	 * @return True if the assigned montage changed; otherwise false, including when unsupported.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Deactivation Animation")
	bool SetDeactivationAnimation(UAnimMontage* NewDeactivateAnimation);
	virtual bool SetDeactivationAnimation_Implementation(UAnimMontage* NewDeactivateAnimation)
	{ return false; }

	/**
	 * Returns the identifier of the inventory item represented by this equipment item.
	 *
	 * @return Associated inventory item GUID.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipped Item ID")
	FGuid GetEquippedItemId() const;
	virtual FGuid GetEquippedItemId_Implementation() const = 0;
	
	/**
	 * Associates this equipment item with an inventory item identifier.
	 *
	 * @param NewEquippedItemId Inventory item GUID to store.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Equipped Item ID")
	void SetEquippedItemId(const FGuid& NewEquippedItemId);
	virtual void SetEquippedItemId_Implementation(const FGuid& NewEquippedItemId) = 0;
	
	virtual FOnEquipmentItemStateChanged& GetOnEquipmentItemStateChangedHandle() = 0;
};
