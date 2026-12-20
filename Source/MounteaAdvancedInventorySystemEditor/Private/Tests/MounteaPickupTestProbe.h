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

#include "Components/MounteaInventoryPickupComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Statics/MounteaInventoryPickupStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Inventory/MounteaInventoryPickup.h"
#include "MounteaPickupTestProbe.generated.h"

/** Minimal actor contract: all stack state lives in its default pickup inventory. */
UCLASS(Transient, NotBlueprintable)
class AMounteaPickupTestProbe : public AActor, public IMounteaInventoryPickup
{
	GENERATED_BODY()

public:
	AMounteaPickupTestProbe()
	{
		bReplicates = true;
		bAlwaysRelevant = true;
		SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
		PickupInventory = CreateDefaultSubobject<UMounteaInventoryPickupComponent>(TEXT("PickupInventory"));
		auto* inventoryInterface = static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get());
		inventoryInterface->GetOnItemRemovedEventHandle().AddDynamic(this, &AMounteaPickupTestProbe::RecordItemRemoved);
	}

	bool bAcceptPickup = true;
	bool bExposeToObservers = true;
	mutable int32 InitializeCalls = 0;
	FGuid LastRemovedGuid;
	int32 DepletedCalls = 0;
	bool bAliveDuringDepletion = false;
	bool bEmptyDuringDepletion = false;

	UPROPERTY()
	TObjectPtr<UMounteaInventoryPickupComponent> PickupInventory;

	UPROPERTY()
	FMounteaInventoryItem LastDepletedItem;

	virtual bool CanInitializePickup_Implementation(const FMounteaInventoryItem& Item) const override
	{
		++InitializeCalls;
		return bAcceptPickup && Item.IsItemValid() && Item.GetQuantity() > 0 && !Item.GetOwningInventory().GetObject();
	}

	virtual UMounteaInventoryPickupComponent* GetPickupInventory_Implementation() const override
	{
		return PickupInventory;
	}

	virtual FOnPickupDepleted& GetOnPickupDepletedEventHandle() override
	{
		return static_cast<IMounteaInventoryPickup*>(PickupInventory.Get())->GetOnPickupDepletedEventHandle();
	}

	virtual bool IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const override
	{
		return bExposeToObservers && Super::IsNetRelevantFor(RealViewer, ViewTarget, SrcLocation);
	}

	/**
	 * Records the stack and lifecycle state visible inside the depletion callback.
	 * @param Component Inventory that just removed its final stack.
	 * @param LastItem Stack state immediately before depletion.
	 */
	UFUNCTION()
	void RecordDepleted(UMounteaInventoryPickupComponent* Component, const FMounteaInventoryItem& LastItem)
	{
		++DepletedCalls;
		bAliveDuringDepletion = IsValid(this) && !IsActorBeingDestroyed();
		bEmptyDuringDepletion = UMounteaInventoryStatics::GetAllItems(Component).IsEmpty();
		LastDepletedItem = LastItem;
	}

	/** Records the stack reported by the inventory's removal notification. @param Item Removed stack. */
	UFUNCTION()
	void RecordItemRemoved(const FMounteaInventoryItem& Item)
	{
		LastRemovedGuid = Item.GetGuid();
	}
};

/** Opted-in pickup whose actor inventory takes precedence over its storage component. */
UCLASS(Transient, NotBlueprintable)
class AMounteaPickupActorInventoryTestProbe : public AMounteaPickupTestProbe, public IMounteaAdvancedInventoryInterface
{
	GENERATED_BODY()

public:
	int32 ActorAddCalls = 0;
	int32 ActorTransferCalls = 0;
	int32 ActorDropCalls = 0;

	virtual AActor* GetOwningActor_Implementation() const override
	{ return const_cast<AMounteaPickupActorInventoryTestProbe*>(this); }

	virtual bool AddItem_Implementation(const FMounteaInventoryItem& Item) override
	{
		++ActorAddCalls;
		return IMounteaAdvancedInventoryInterface::Execute_AddItem(PickupInventory, Item);
	}

	virtual int32 ItemTransfer_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity) override
	{
		++ActorTransferCalls;
		return IMounteaAdvancedInventoryInterface::Execute_ItemTransfer(PickupInventory, Target, ItemGuid, Quantity);
	}

	virtual bool DropItem_Implementation(const FGuid& ItemGuid, int32 Quantity) override
	{
		++ActorDropCalls;
		return IMounteaAdvancedInventoryInterface::Execute_DropItem(PickupInventory, ItemGuid, Quantity);
	}

	virtual bool RemoveItem_Implementation(const FGuid& ItemGuid) override
	{ return IMounteaAdvancedInventoryInterface::Execute_RemoveItem(PickupInventory, ItemGuid); }

	virtual bool CanAddItem_Implementation(const FMounteaInventoryItem& Item) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_CanAddItem(PickupInventory, Item); }

	virtual bool AddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity, const float Durability) override
	{ return IMounteaAdvancedInventoryInterface::Execute_AddItemFromTemplate(PickupInventory, Template, Quantity, Durability); }

	virtual bool RemoveItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity) override
	{ return IMounteaAdvancedInventoryInterface::Execute_RemoveItemFromTemplate(PickupInventory, Template, Quantity); }

	virtual bool CanAddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_CanAddItemFromTemplate(PickupInventory, Template, Quantity); }

	virtual FMounteaInventoryItem FindItem_Implementation(const FInventoryItemSearchParams& SearchParams) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_FindItem(PickupInventory, SearchParams); }

	virtual int32 FindItemIndex_Implementation(const FInventoryItemSearchParams& SearchParams) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_FindItemIndex(PickupInventory, SearchParams); }

	virtual TArray<FMounteaInventoryItem> FindItems_Implementation(const FInventoryItemSearchParams& SearchParams) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_FindItems(PickupInventory, SearchParams); }

	virtual TArray<FMounteaInventoryItem> GetAllItems_Implementation() const override
	{ return IMounteaAdvancedInventoryInterface::Execute_GetAllItems(PickupInventory); }

	virtual void ClearInventory_Implementation() override
	{ IMounteaAdvancedInventoryInterface::Execute_ClearInventory(PickupInventory); }

	virtual bool HasItem_Implementation(const FInventoryItemSearchParams& SearchParams) const override
	{ return IMounteaAdvancedInventoryInterface::Execute_HasItem(PickupInventory, SearchParams); }

	virtual bool IncreaseItemQuantity_Implementation(const FGuid& ItemGuid, int32 Amount) override
	{ return IMounteaAdvancedInventoryInterface::Execute_IncreaseItemQuantity(PickupInventory, ItemGuid, Amount); }

	virtual bool DecreaseItemQuantity_Implementation(const FGuid& ItemGuid, int32 Amount) override
	{ return IMounteaAdvancedInventoryInterface::Execute_DecreaseItemQuantity(PickupInventory, ItemGuid, Amount); }

	virtual bool ModifyItemDurability_Implementation(const FGuid& ItemGuid, float DeltaDurability) override
	{ return IMounteaAdvancedInventoryInterface::Execute_ModifyItemDurability(PickupInventory, ItemGuid, DeltaDurability); }

	virtual void ProcessInventoryNotification_Implementation(const FInventoryNotificationData& Notification) override
	{ IMounteaAdvancedInventoryInterface::Execute_ProcessInventoryNotification(PickupInventory, Notification); }

	virtual FOnItemAdded& GetOnItemAddedEventHandle() override
	{ return static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get())->GetOnItemAddedEventHandle(); }

	virtual FOnItemRemoved& GetOnItemRemovedEventHandle() override
	{ return static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get())->GetOnItemRemovedEventHandle(); }

	virtual FOnItemQuantityChanged& GetOnItemQuantityChangedEventHandle() override
	{ return static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get())->GetOnItemQuantityChangedEventHandle(); }

	virtual FOnItemDurabilityChanged& GetOnItemDurabilityChangedEventHandle() override
	{ return static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get())->GetOnItemDurabilityChangedEventHandle(); }

	virtual FOnNotificationProcessed& GetOnNotificationProcessedEventHandle() override
	{ return static_cast<IMounteaAdvancedInventoryInterface*>(PickupInventory.Get())->GetOnNotificationProcessedEventHandle(); }
};

/** Overrides the ordinary inventory interface to verify transfer dispatch. */
UCLASS(Transient, NotBlueprintable)
class UMounteaPickupInventoryTestProbe : public UMounteaInventoryComponent
{
	GENERATED_BODY()

public:
	bool bRefuseValidation = false;
	bool bRefuseReceipt = false;
	bool bRefuseRemoval = false;
	bool bRefuseTransfer = false;
	bool bRefuseDrop = false;
	int32 TransferCalls = 0;
	int32 DropCalls = 0;
	int32 AddCalls = 0;
	int32 RemoveCalls = 0;
	int32 SourceQuantityDuringReceipt = INDEX_NONE;
	FGuid ReceiptSourceGuid;
	FGuid LastObservedRemoval;

	void SetInventoryAccess(EInventoryFlags Access)
	{
		InventoryTypeFlag = Access;
	}

	void ObserveRemovals()
	{
		OnItemRemoved.AddDynamic(this, &UMounteaPickupInventoryTestProbe::RecordRemoval);
	}

	/**
	 * Records the removal event received by a non-owning inventory listener.
	 * @param Item Stack removed from the replicated inventory.
	 */
	UFUNCTION()
	void RecordRemoval(const FMounteaInventoryItem& Item)
	{
		LastObservedRemoval = Item.GetGuid();
	}

	UPROPERTY()
	TObjectPtr<UMounteaInventoryComponent> ReceiptSource;

	virtual int32 ItemTransfer_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity) override
	{
		++TransferCalls;
		return bRefuseTransfer ? 0 : Super::ItemTransfer_Implementation(Target, ItemGuid, Quantity);
	}

	virtual bool DropItem_Implementation(const FGuid& ItemGuid, int32 Quantity) override
	{
		++DropCalls;
		return !bRefuseDrop && Super::DropItem_Implementation(ItemGuid, Quantity);
	}

	virtual bool CanAddItem_Implementation(const FMounteaInventoryItem& Item) const override
	{
		return !bRefuseValidation && Super::CanAddItem_Implementation(Item);
	}

	virtual bool AddItem_Implementation(const FMounteaInventoryItem& Item) override
	{
		++AddCalls;
		if (ReceiptSource)
			SourceQuantityDuringReceipt = UMounteaInventoryStatics::FindItem(ReceiptSource, FInventoryItemSearchParams(ReceiptSourceGuid)).GetQuantity();

		return !bRefuseReceipt && Super::AddItem_Implementation(Item);
	}

	virtual bool RemoveItem_Implementation(const FGuid& ItemGuid) override
	{
		++RemoveCalls;
		return !bRefuseRemoval && Super::RemoveItem_Implementation(ItemGuid);
	}
};

/** Owns a real replicated inventory; all requests use the production inventory RPCs. */
UCLASS(Transient, NotBlueprintable)
class AMounteaPickupCollectorTestProbe : public AActor
{
	GENERATED_BODY()

public:
	AMounteaPickupCollectorTestProbe();

	UPROPERTY()
	TObjectPtr<UMounteaPickupInventoryTestProbe> Inventory;

	UPROPERTY(Replicated)
	int32 FixtureIndex = INDEX_NONE;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
