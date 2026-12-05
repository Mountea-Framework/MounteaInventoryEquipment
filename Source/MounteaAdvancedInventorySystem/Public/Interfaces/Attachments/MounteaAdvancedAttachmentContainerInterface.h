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
#include "GameplayTagContainer.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "MounteaAdvancedAttachmentContainerInterface.generated.h"

class UMounteaAttachableComponent;
class UMounteaAdvancedAttachmentSlot;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAttachmentChanged, const FName&, SlotId, UObject*, NewAttachment, UObject*, OldAttachment);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlotStateChanged, const FName&, SlotId, bool, bIsEnabled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnContainerCleared);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FMounteaAttachmentChangedBinding, const FName&, SlotId, UObject*, NewAttachment, UObject*, OldAttachment);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FMounteaSlotStateChangedBinding, const FName&, SlotId, bool, bIsEnabled);
DECLARE_DYNAMIC_DELEGATE(FMounteaContainerClearedBinding);

UINTERFACE(MinimalAPI, Blueprintable, BlueprintType)
class UMounteaAdvancedAttachmentContainerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedAttachmentContainerInterface defines the contract for managing attachment slots and operations.
 * Container interfaces provide slot management, attachment validation, event broadcasting, and comprehensive
 * attachment system operations for equipment containers and inventory attachment systems.
 *
 * @see [Container Interface](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/AttachmentSystem)
 * @see IMounteaAdvancedAttachmentAttachableInterface
 * @see UMounteaAttachmentContainerComponent
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedAttachmentContainerInterface
{
	GENERATED_BODY()

public:

	/**
	 * Returns the actor that owns this attachment container.
	 *
	 * @return Owning actor, or nullptr if no actor can be resolved.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Owning Actor")
	AActor* GetOwningActor() const;
	virtual AActor* GetOwningActor_Implementation() const = 0;

	/**
	 * Returns the configured name of the default attachment target component.
	 *
	 * @return Default attachment target component name.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Default Attachment Target")
	FName GetDefaultAttachmentTarget() const;
	virtual FName GetDefaultAttachmentTarget_Implementation() const = 0;

	/**
	 * Returns the scene component used as the default attachment target.
	 *
	 * @return Resolved attachment target component, or nullptr if unavailable.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Attachment Target Component")
	USceneComponent* GetAttachmentTargetComponent() const;
	virtual USceneComponent* GetAttachmentTargetComponent_Implementation() const = 0;

	/**
	 * Sets the scene component used as the default attachment target.
	 *
	 * @param NewTarget Scene component to use as the default attachment target.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Set Default Attachment Target Component")
	void SetDefaultAttachmentTargetComponent(USceneComponent* NewTarget);
	virtual void SetDefaultAttachmentTargetComponent_Implementation(USceneComponent* NewTarget) = 0;

	/**
	 * Checks whether the specified attachment slot exists and is valid.
	 *
	 * @param SlotId Identifier of the slot to validate.
	 * @return True if the slot exists and passes its validity checks; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Is Valid Slot")
	bool IsValidSlot(const FName& SlotId) const;
	virtual bool IsValidSlot_Implementation(const FName& SlotId) const = 0;

	/**
	 * Finds an attachment slot by its identifier.
	 *
	 * @param SlotId Identifier of the slot to find.
	 * @return Matching attachment slot, or nullptr if none exists.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Slot")
	UMounteaAdvancedAttachmentSlot* GetSlot(const FName& SlotId) const;
	virtual UMounteaAdvancedAttachmentSlot* GetSlot_Implementation(const FName& SlotId) const = 0;

	/**
	 * Checks whether the specified slot contains an attachment.
	 *
	 * @param SlotId Identifier of the slot to inspect.
	 * @return True if the slot exists and is occupied; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Is Slot Occupied")
	bool IsSlotOccupied(const FName& SlotId) const;
	virtual bool IsSlotOccupied_Implementation(const FName& SlotId) const = 0;

	/**
	 * Disables the specified attachment slot.
	 *
	 * @param SlotId Identifier of the slot to disable.
	 * @return True if the slot was found and disabled; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Disable Slot")
	bool DisableSlot(const FName& SlotId);
	virtual bool DisableSlot_Implementation(const FName& SlotId) = 0;

	/**
	 * Attempts to detach the object occupying the specified slot using the slot's detachment rules.
	 *
	 * @param SlotId Identifier of the slot to detach from.
	 * @return True if detachment succeeds or a server request is submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Try Detach")
	bool TryDetach(const FName& SlotId);
	virtual bool TryDetach_Implementation(const FName& SlotId) = 0;

	/**
	 * Attempts to attach an object to the specified slot using the slot's attachment rules.
	 *
	 * @param SlotId Identifier of the destination slot.
	 * @param Attachment Object to attach to the slot.
	 * @return True if attachment succeeds or a server request is submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Try Attach")
	bool TryAttach(const FName& SlotId, UObject* Attachment);
	virtual bool TryAttach_Implementation(const FName& SlotId, UObject* Attachment) = 0;
	
	/**
	 * Directly assigns an attachment and marks the slot occupied, bypassing normal slot attachment rules.
	 *
	 * @param SlotId Identifier of the destination slot.
	 * @param Attachment Non-null object to assign to the slot.
	 * @return True if the attachment was assigned to an existing slot; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Force Attach")
	bool ForceAttach(const FName& SlotId, UObject* Attachment);
	virtual bool ForceAttach_Implementation(const FName& SlotId, UObject* Attachment) = 0;

	/**
	 * Directly clears a slot's attachment and marks it empty, bypassing normal slot detachment rules.
	 *
	 * @param SlotId Identifier of the slot to clear.
	 * @return True if the slot was found and cleared; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Force Detach")
	bool ForceDetach(const FName& SlotId);
	virtual bool ForceDetach_Implementation(const FName& SlotId) = 0;

	/**
	 * Finds the first unoccupied, attachable slot matching all required tags and not blocked by current attachments.
	 *
	 * @param RequiredTags Gameplay tags that the slot must match.
	 * @return Matching slot identifier, or NAME_None if no suitable slot exists.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Find First Free Slot With Tags")
	FName FindFirstFreeSlotWithTags(const FGameplayTagContainer& RequiredTags) const;
	virtual FName FindFirstFreeSlotWithTags_Implementation(const FGameplayTagContainer& RequiredTags) const = 0;

	/**
	 * Finds the occupied slot containing the specified attachable component.
	 *
	 * @param Attachable Component whose current slot should be located.
	 * @return Matching slot identifier, or NAME_None if the component is not attached to this container.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Slot ID For Attachable")
	FName GetSlotIdForAttachable(const UMounteaAttachableComponent* Attachable) const;
	virtual FName GetSlotIdForAttachable_Implementation(const UMounteaAttachableComponent* Attachable) const = 0;

	/**
	 * Returns the first slot that is not occupied. This does not validate attachment compatibility.
	 *
	 * @return First unoccupied slot identifier, or NAME_None if none exists.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get First Empty Slot")
	FName GetFirstEmptySlot() const;
	virtual FName GetFirstEmptySlot_Implementation() const = 0;

	/**
	 * Attempts to detach the attachment from every slot using each slot's normal detachment rules.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Clear All")
	void ClearAll();
	virtual void ClearAll_Implementation() = 0;

	/**
	 * Returns the attachment slots configured for this container.
	 *
	 * @return Array of configured attachment slots.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Attachment",
		DisplayName="Get Attachment Slots")
	TArray<UMounteaAdvancedAttachmentSlot*> GetAttachmentSlots() const;
	virtual TArray<UMounteaAdvancedAttachmentSlot*> GetAttachmentSlots_Implementation() const = 0;

	virtual FOnAttachmentChanged& GetOnAttachmentChangedEventHandle() = 0;
	virtual FOnSlotStateChanged& GetOnSlotStateChangedEventHandle() = 0;
	virtual FOnContainerCleared& GetOnContainerClearedEventHandle() = 0;
};
