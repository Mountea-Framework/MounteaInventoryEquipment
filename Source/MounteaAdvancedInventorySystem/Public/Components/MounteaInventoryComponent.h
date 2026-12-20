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
#include "Components/ActorComponent.h"
#include "Definitions/MounteaInventoryItem.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "MounteaInventoryComponent.generated.h"

enum class EInventoryNotificationType : uint8;

enum class EInventoryFlags : uint8;
enum class EInventoryType : uint8;

/**
 * UMounteaInventoryComponent manages inventory item collections with network replication support.
 * Inventory components provide item storage, modification, searching, and notification systems
 * with efficient delta replication for multiplayer inventory management.
 *
 * @see [Inventory System](https://mountea.tools/docs/advancedinventoryequipmentsystem/inventorysystem/inventorysystem/)
 * @see IMounteaAdvancedInventoryInterface
 * @see FInventoryItem
 */
UCLASS(ClassGroup=(Mountea), Blueprintable,
    AutoExpandCategories=("Mountea","Inventory","Mountea|Inventory"),
    HideCategories=("Cooking","Collision"),
    meta=(BlueprintSpawnableComponent, DisplayName="Mountea Inventory Component"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryComponent : public UActorComponent, public IMounteaAdvancedInventoryInterface
{
	GENERATED_BODY()

public:

	UMounteaInventoryComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void GetReplicatedCustomConditionState(FCustomPropertyConditionState& OutActiveState) const override;

	// --- Interface Functions ------------------------------
protected:

	virtual AActor* GetOwningActor_Implementation() const override;
	virtual bool AddItem_Implementation(const FMounteaInventoryItem& Item) override;
	virtual bool AddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1, const float Durability = 1.f) override;
	virtual bool RemoveItem_Implementation(const FGuid& ItemGuid) override;
	virtual bool DropItem_Implementation(const FGuid& ItemGuid, int32 Quantity) override;
	virtual int32 ItemTransfer_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
		const FGuid& ItemGuid, int32 Quantity) override;
	virtual bool RemoveItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1) override;
	virtual bool CanAddItem_Implementation(const FMounteaInventoryItem& Item) const override;
	virtual bool CanAddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1) const override;
	virtual FMounteaInventoryItem FindItem_Implementation(const FInventoryItemSearchParams& SearchParams) const override;
	virtual int32 FindItemIndex_Implementation(const FInventoryItemSearchParams& SearchParams) const override;
	virtual TArray<FMounteaInventoryItem> FindItems_Implementation(const FInventoryItemSearchParams& SearchParams) const override;
	virtual TArray<FMounteaInventoryItem> GetAllItems_Implementation() const override;
	virtual bool IncreaseItemQuantity_Implementation(const FGuid& ItemGuid, const int32 Amount = 1) override;
	virtual bool DecreaseItemQuantity_Implementation(const FGuid& ItemGuid, const int32 Amount = 1) override;
	virtual bool ModifyItemDurability_Implementation(const FGuid& ItemGuid, const float DeltaDurability) override;
	virtual void ClearInventory_Implementation() override;
	virtual bool HasItem_Implementation(const FInventoryItemSearchParams& SearchParams) const override;
	virtual void ProcessInventoryNotification_Implementation(const FInventoryNotificationData& Notification) override;

	// --- Class Functions ------------------------------
public:

	bool IsAuthority() const;
	
protected:

	UFUNCTION(Server, Reliable)
	void AddItem_Server(const FMounteaInventoryItem& Item);
	UFUNCTION(Server, Reliable)
	void RemoveItem_Server(const FGuid& ItemGuid);
	UFUNCTION(Server, Reliable)
	void ChangeItemQuantity_Server(const FGuid& ItemGuid, const int32 DeltaAmount);
	UFUNCTION(Server, Reliable)
	void ClearInventory_Server();

	UFUNCTION(Server, Reliable)
	void DropItem_Server(const FGuid& ItemGuid, int32 Quantity);
	UFUNCTION(Server, Reliable)
	void TransferItem_Server(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source, const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity);

	UFUNCTION(Client, Unreliable)
	void ProcessInventoryNotification_Client(const FText& Text, const FText& SubText, const bool bFireAndForget, const float ExpireDuration, const FString& PayloadJson, const TSoftClassPtr<UUserWidget>& WidgetClassOverride);
	UFUNCTION(Client, Unreliable)
	void PostItemAdded_Client(const FMounteaInventoryItem& Item);
	UFUNCTION(Client, Unreliable)
	void PostItemRemoved_Client(const FMounteaInventoryItem& Item);
	UFUNCTION(Client, Unreliable)
	void PostItemQuantityChanged(const FMounteaInventoryItem& Item, const int32 OldQuantity, const int32 NewQuantity);
	UFUNCTION(Client, Unreliable)
	void PostItemDurabilityChanged(const FMounteaInventoryItem& Item, const int32 OldDurability, const int32 NewDurability);

	// --- Events ------------------------------
protected:
	virtual FOnItemAdded& GetOnItemAddedEventHandle() override
	{ return OnItemAdded; };
	virtual FOnItemRemoved& GetOnItemRemovedEventHandle() override
	{ return OnItemRemoved; };
	virtual FOnItemQuantityChanged& GetOnItemQuantityChangedEventHandle() override
	{ return OnItemQuantityChanged; };
	virtual FOnItemDurabilityChanged& GetOnItemDurabilityChangedEventHandle() override
	{ return OnItemDurabilityChanged; };
	virtual FOnNotificationProcessed& GetOnNotificationProcessedEventHandle() override
	{ return OnNotificationProcessed; };

protected:

	/**
	 * Replicated collection of inventory items owned by this component.
	 * Stores the current inventory state for saving, Blueprint inspection, and multiplayer synchronization.
	 * Public and lootable inventories send stack changes to all relevant clients.
	 * Other inventories send subsequent changes only to their owner.
	 *
	 * @see FInventoryItemArray
	 * @see FMounteaInventoryItem
	 */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly,
		Replicated, Category="Inventory",
		meta=(AllowPrivateAccess),
		meta=(DisplayPriority=0))
	FInventoryItemArray InventoryItems;

	/**
	 * Defines the behavioral category of this inventory component.
	 * The inventory type is saved with the component and can be used to distinguish
	 * player inventories, loot containers, storage, vendors, or other inventory roles
	 * when applying interaction, transfer, filtering, and gameplay rules.
	 *
	 * @see EInventoryType
	 * @see UMounteaInventoryComponent
	 */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadOnly, Category="Inventory",
		meta=(AllowPrivateAccess),
		meta=(DisplayPriority=1))
	EInventoryType InventoryType;

	/**
	 * Defines access permissions and interaction rules for this inventory component.
	 * Inventory flags determine whether the inventory is private, public, lootable, or otherwise
	 * available for item transfers and gameplay interactions.
	 *
	 * @see EInventoryFlags
	 * @see UMounteaInventoryComponent
	 */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadOnly, Category="Inventory",
		meta=(AllowPrivateAccess),
		meta=(DisplayPriority=2))
	EInventoryFlags InventoryTypeFlag;
	
protected:
	
	/**
	* Called when item is added to inventory
	*/
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Inventory|Events")
	FOnItemAdded OnItemAdded;

	/**
	* Called when item is removed from inventory
	*/
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Inventory|Events")
	FOnItemRemoved OnItemRemoved;

	/**
	* Called when item quantity changes
	*/
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Inventory|Events")
	FOnItemQuantityChanged OnItemQuantityChanged;

	/**
	* Called when item durability changes
	*/
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Inventory|Events")
	FOnItemDurabilityChanged OnItemDurabilityChanged;

	/**
	* Called when inventory Notification is processed
	*/
	UPROPERTY(BlueprintAssignable, Category="Mountea|Inventory & Equipment|Inventory|Events")
	FOnNotificationProcessed OnNotificationProcessed;

private:
	bool AllowsNonOwnerAccess() const;
};
