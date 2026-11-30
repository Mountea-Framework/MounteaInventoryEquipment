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
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Item Preferred Slot")
	FName GetEquipmentItemPreferredSlot() const;
	virtual FName GetEquipmentItemPreferredSlot_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Preferred Slot Tag")
	FGameplayTag GetEquipmentPreferredSlotTag() const;
	virtual FGameplayTag GetEquipmentPreferredSlotTag_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipment Item State")
	EEquipmentItemState GetEquipmentItemState() const;
	virtual EEquipmentItemState GetEquipmentItemState_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Equipment Item State")
	bool SetEquipmentItemState(const EEquipmentItemState NewEquipmentItemState);
	virtual bool SetEquipmentItemState_Implementation(const EEquipmentItemState NewEquipmentItemState) = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Auto Active")
	bool DoesAutoActive() const;
	virtual bool DoesAutoActive_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Auto Active")
	bool SetAutoActive(const bool bValue);
	virtual bool SetAutoActive_Implementation(const bool bValue) = 0;	
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Require Activation Event")
	bool DoesRequireActivationEvent() const;
	virtual bool DoesRequireActivationEvent_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Requires Activation Event")
	bool SetRequiresActivationEvent(const bool bValue);
	virtual bool SetRequiresActivationEvent_Implementation(const bool bValue) = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Activation Animation")
	UAnimMontage* GetActivationAnimation() const;
	virtual UAnimMontage* GetActivationAnimation_Implementation() const = 0;

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Activation Animation")
	bool SetActivationAnimation(UAnimMontage* NewActivateAnimation);
	virtual bool SetActivationAnimation_Implementation(UAnimMontage* NewActivateAnimation) = 0;

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Should Replicate Activation Animation")
	bool ShouldReplicateActivationAnimation() const;
	virtual bool ShouldReplicateActivationAnimation_Implementation() const = 0;

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Does Use Deactivation Animation")
	bool DoesUseDeactivationAnimation() const;
	virtual bool DoesUseDeactivationAnimation_Implementation() const
	{ return false; }

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Use Deactivation Animation")
	bool SetUseDeactivationAnimation(const bool bValue);
	virtual bool SetUseDeactivationAnimation_Implementation(const bool bValue)
	{ return false; }

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Deactivation Animation")
	UAnimMontage* GetDeactivationAnimation() const;
	virtual UAnimMontage* GetDeactivationAnimation_Implementation() const
	{ return nullptr; }

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Deactivation Animation")
	bool SetDeactivationAnimation(UAnimMontage* NewDeactivateAnimation);
	virtual bool SetDeactivationAnimation_Implementation(UAnimMontage* NewDeactivateAnimation)
	{ return false; }

	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Get Equipped Item ID")
	FGuid GetEquippedItemId() const;
	virtual FGuid GetEquippedItemId_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|EquipmentItem",
		DisplayName="Set Equipped Item ID")
	void SetEquippedItemId(const FGuid& NewEquippedItemId);
	virtual void SetEquippedItemId_Implementation(const FGuid& NewEquippedItemId) = 0;
	
	virtual FOnEquipmentItemStateChanged& GetOnEquipmentItemStateChangedHandle() = 0;
};
