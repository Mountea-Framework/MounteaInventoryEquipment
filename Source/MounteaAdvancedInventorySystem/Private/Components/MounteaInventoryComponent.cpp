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

#include "Components/MounteaInventoryComponent.h"

#include "Algo/Copy.h"
#include "Definitions/MounteaAdvancedInventoryNotification.h"
#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Net/UnrealNetwork.h"
#include "Statics/MounteaInventoryDropPlacement.h"
#include "Statics/MounteaInventoryPickupStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "TimerManager.h"
#include "Statics/MounteaInventorySystemStatics.h"

UMounteaInventoryComponent::UMounteaInventoryComponent() : InventoryTypeFlag(EInventoryFlags::EIF_Private)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	UMounteaInventoryComponent::SetComponentTickEnabled(false);
	
	bAutoActivate = true;
	
	SetIsReplicatedByDefault(true);
	SetActiveFlag(true);

	ComponentTags.Append( { TEXT("Mountea"), TEXT("Inventory") } );
}

void UMounteaInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UMounteaInventoryComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UMounteaInventoryComponent, InventoryItems, COND_Dynamic);
}

void UMounteaInventoryComponent::GetReplicatedCustomConditionState(FCustomPropertyConditionState& OutActiveState) const
{
	Super::GetReplicatedCustomConditionState(OutActiveState);

	// The lifetime layout is shared by every component of this class. Access is configured per inventory.
	const ELifetimeCondition condition = this->AllowsNonOwnerAccess() ? COND_None : COND_InitialOrOwner;
	DOREPDYNAMICCONDITION_INITCONDITION_FAST(UMounteaInventoryComponent, InventoryItems, condition);
}

bool UMounteaInventoryComponent::AllowsNonOwnerAccess() const
{
	return this->InventoryTypeFlag == EInventoryFlags::EIF_Public || this->InventoryTypeFlag == EInventoryFlags::EIF_Lootable;
}

AActor* UMounteaInventoryComponent::GetOwningActor_Implementation() const
{
	return GetOwner();
}

bool UMounteaInventoryComponent::AddItem_Implementation(const FMounteaInventoryItem& Item)
{
	if (!Execute_CanAddItem(this, Item))
	{
		auto notificationData =  UMounteaInventoryStatics::CreateNotificationDataFromItem(
			MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
			this,
			Item,
			0
		);
		Execute_ProcessInventoryNotification(this, notificationData);
		return false;
	}

	if (!IsAuthority())
	{
		AddItem_Server(Item);
		return true;
	}
	
	auto existingItem = Execute_FindItem(this, FInventoryItemSearchParams(Item.GetGuid()));
	if (!existingItem.IsItemValid())
		existingItem = Execute_FindItem(this, FInventoryItemSearchParams(Item.GetTemplate()));

	if (existingItem.IsItemValid())
	{
		const auto existingTemplate = existingItem.GetTemplate();
		const auto newTemplate = Item.GetTemplate();
		if (UMounteaInventorySystemStatics::HasFlag(existingTemplate->ItemFlags, EInventoryItemFlags::EIIF_Unique)
			|| UMounteaInventorySystemStatics::HasFlag(newTemplate->ItemFlags, EInventoryItemFlags::EIIF_Unique)
			/*|| !UMounteaInventorySystemStatics::HasFlag(newTemplate->ItemFlags, EInventoryItemFlags::EIIF_Stackable)
			|| !UMounteaInventorySystemStatics::HasFlag(existingTemplate->ItemFlags, EInventoryItemFlags::EIIF_Stackable)*/)
		{
			Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
				MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
				this,
				Item,
				0
			));
			return false;
		}
		
		const int32 AvailableSpace = Item.GetTemplate()->MaxQuantity - existingItem.GetQuantity();
		const int32 AmountToAdd = FMath::Min(Item.GetQuantity(), AvailableSpace);

		if (Item.IsItemInInventory())
		{
			if (!Execute_DecreaseItemQuantity(Item.GetOwningInventory().GetObject(), Item.GetGuid(), AmountToAdd))
			{
				Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
					MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
					this,
					Item,
					0
				));
				return false;
			}
		}

		if (Execute_IncreaseItemQuantity(this, existingItem.GetGuid(), AmountToAdd))
		{
			InventoryItems.MarkArrayDirty();
			return true;
		}
	}
	else
	{
		const int32 AmountToAdd = FMath::Min(Item.GetQuantity(), Item.GetTemplate()->MaxQuantity);
		
		if (Item.IsItemInInventory())
		{
			if (!Execute_DecreaseItemQuantity(Item.GetOwningInventory().GetObject(), Item.GetGuid(), AmountToAdd))
			{
				Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
					MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
					this,
					Item,
					0
				));
				return false;
			}
		}

		FMounteaInventoryItem newItem = Item;
		if (AmountToAdd != Item.GetQuantity())
			newItem.Quantity += AmountToAdd;

		auto& storedItem = this->InventoryItems.Items.Add_GetRef(newItem);
		storedItem.SetOwningInventory(this);
		this->InventoryItems.MarkItemDirty(storedItem);

		OnItemAdded.Broadcast(newItem);
		PostItemAdded_Client(newItem);
		return true;
	}

	return false;
}

bool UMounteaInventoryComponent::AddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity, const float Durability)
{
	if (!IsValid(Template))
	{
		//Invalid item template
		Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationData(
			MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
			this,
			FGuid(),
			0
		));
		return false;
	}

	return Execute_AddItem(this, FMounteaInventoryItem(Template, Quantity, Durability, nullptr));
}

bool UMounteaInventoryComponent::RemoveItem_Implementation(const FGuid& ItemGuid)
{
	if (!IsActive()) return false;
	
	const int32 ItemIndex = Execute_FindItemIndex(this, FInventoryItemSearchParams(ItemGuid));
	if (ItemIndex == INDEX_NONE)
		return false;

	const FMounteaInventoryItem RemovedItem = InventoryItems.Items[ItemIndex];
	
	OnItemRemoved.Broadcast(RemovedItem);
	
	if (!IsAuthority())
	{
		RemoveItem_Server(ItemGuid);
		return true;
	}
	
	PostItemRemoved_Client(RemovedItem);
	
	InventoryItems.Items.RemoveAt(ItemIndex);
	InventoryItems.MarkArrayDirty();

	return true;
}

bool UMounteaInventoryComponent::RemoveItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* const Template, const int32 Quantity)
{
	if (!IsValid(Template))
		return false;

	auto inventoryItem = Execute_FindItem(this, FInventoryItemSearchParams(Template));
	if (!inventoryItem.IsItemValid())
	{
		// Cannot find item matching template with sufficient quantity
		Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationData(
				MounteaInventoryNotificationBaseTypes::ItemNotUpdated,
				this,
				FGuid(),
				0
			));
		return false;
	}
	
	if (inventoryItem.Quantity - Quantity <= 0)
	{
		return Execute_RemoveItem(this, inventoryItem.GetGuid());
	}
	else
	{
		if (!IsAuthority())
			ChangeItemQuantity_Server(inventoryItem.GetGuid(), -Quantity);
		else
			Execute_DecreaseItemQuantity(this, inventoryItem.GetGuid(), Quantity);
		return true;
	}	
}

bool UMounteaInventoryComponent::CanAddItem_Implementation(const FMounteaInventoryItem& Item) const
{
	if (!IsActive()) return false;
	
	if (!Item.IsItemValid() || !Item.GetTemplate())
		return false;
	
	auto existingItem = Execute_FindItem(this, FInventoryItemSearchParams(Item.GetGuid()));
	if (!existingItem.IsItemValid()) 
		existingItem = Execute_FindItem(this, FInventoryItemSearchParams(Item.GetTemplate()));

	if (existingItem.IsItemValid())
		return existingItem.GetQuantity() < existingItem.GetTemplate()->MaxQuantity;

	return true;
}

bool UMounteaInventoryComponent::CanAddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* const Template, const int32 Quantity) const
{
	if (!IsValid(Template))
		return false;

	return Execute_CanAddItem(this, FMounteaInventoryItem(Template, Quantity, Template->BaseDurability, nullptr));
}

FMounteaInventoryItem UMounteaInventoryComponent::FindItem_Implementation(const FInventoryItemSearchParams& SearchParams) const
{
	const auto foundItem = InventoryItems.Items.FindByPredicate([&SearchParams](const FMounteaInventoryItem& Item)
	{
		if (SearchParams.bSearchByGuid && Item.GetGuid() != SearchParams.ItemGuid)
			return false;

		if (SearchParams.bSearchByTemplate && Item.GetTemplate() != SearchParams.Template)
			return false;

		if (SearchParams.bSearchByTags)
		{
			if (SearchParams.bRequireAllTags)
				return Item.GetCustomData().HasAll(SearchParams.Tags);
			else
				return Item.GetCustomData().HasAny(SearchParams.Tags);
		}
		
		if (SearchParams.bSearchByCategory && Item.GetTemplate()->ItemCategory != SearchParams.CategoryId)
			return false;
		
		if (SearchParams.bSearchByRarity && Item.GetTemplate()->ItemRarity != SearchParams.RarityId)
			return false;

		return true;
	});

	return foundItem ? *foundItem : FMounteaInventoryItem();
}

int32 UMounteaInventoryComponent::FindItemIndex_Implementation(const FInventoryItemSearchParams& SearchParams) const
{
	return InventoryItems.Items.IndexOfByPredicate([&SearchParams](const FMounteaInventoryItem& Item)
	{
		if (SearchParams.bSearchByGuid && Item.GetGuid() != SearchParams.ItemGuid)
			return false;

		if (SearchParams.bSearchByTemplate && Item.GetTemplate() != SearchParams.Template)
			return false;

		if (SearchParams.bSearchByTags)
		{
			if (SearchParams.bRequireAllTags)
				return Item.GetCustomData().HasAll(SearchParams.Tags);
			else
				return Item.GetCustomData().HasAny(SearchParams.Tags);
		}

		return true;
	});
}

TArray<FMounteaInventoryItem> UMounteaInventoryComponent::FindItems_Implementation(const FInventoryItemSearchParams& SearchParams) const
{
	TArray<FMounteaInventoryItem> returnResult;
	
	if (!SearchParams.bSearchByGuid && !SearchParams.bSearchByTemplate && 
		!SearchParams.bSearchByTags && !SearchParams.bSearchByCategory && 
		!SearchParams.bSearchByRarity)
	{
		return InventoryItems.Items;
	}
    
	Algo::CopyIf(InventoryItems.Items, returnResult, [&SearchParams](const FMounteaInventoryItem& Item) -> bool
	{
		if (!Item.IsItemValid())
			return false;
		
		if (SearchParams.bSearchByGuid && Item.GetGuid() == SearchParams.ItemGuid)
			return true;

		if (SearchParams.bSearchByTemplate && Item.GetTemplate() == SearchParams.Template)
			return true;

		if (SearchParams.bSearchByTags)
		{
			if (SearchParams.bRequireAllTags)
			{
				if (Item.GetCustomData().HasAll(SearchParams.Tags))
					return true;
			}
			else
			{
				if (Item.GetCustomData().HasAny(SearchParams.Tags))
					return true;
			}
		}

		if (SearchParams.bSearchByCategory && Item.GetTemplate()->ItemCategory == SearchParams.CategoryId)
			return true;
        
		if (SearchParams.bSearchByRarity && Item.GetTemplate()->ItemRarity == SearchParams.RarityId)
			return true;
		
		return false;
	});
    
	return returnResult;
}

TArray<FMounteaInventoryItem> UMounteaInventoryComponent::GetAllItems_Implementation() const
{
	return InventoryItems.Items;
}

bool UMounteaInventoryComponent::IncreaseItemQuantity_Implementation(const FGuid& ItemGuid, const int32 Amount)
{
	if (!IsActive()) return false;
	
	if (!IsAuthority())
	{
		ChangeItemQuantity_Server(ItemGuid, Amount);
		return true;
	}
	
	const int32 index = Execute_FindItemIndex(this, FInventoryItemSearchParams(ItemGuid));
	if (index != INDEX_NONE && InventoryItems.Items.IsValidIndex(index))
	{
		auto& inventoryItem = InventoryItems.Items[index];
		
		const int32 OldQuantity = inventoryItem.GetQuantity();
		if (inventoryItem.SetQuantity(OldQuantity + Amount))
		{
			InventoryItems.MarkItemDirty(inventoryItem);
			OnItemQuantityChanged.Broadcast(inventoryItem, OldQuantity, inventoryItem.GetQuantity());

			// TODO: Don't spam client if same as server
			PostItemQuantityChanged(inventoryItem, OldQuantity, inventoryItem.GetQuantity());
			return true;
		}
	}
	return false;
}

bool UMounteaInventoryComponent::DecreaseItemQuantity_Implementation(const FGuid& ItemGuid, const int32 Amount)
{
	if (!IsActive()) return false;
	
	if (!IsAuthority())
	{
		ChangeItemQuantity_Server(ItemGuid, -Amount);
		return true;
	}
	
	const int32 index = Execute_FindItemIndex(this, FInventoryItemSearchParams(ItemGuid));
	if (index != INDEX_NONE && InventoryItems.Items.IsValidIndex(index))
	{
		auto& inventoryItem = InventoryItems.Items[index];
		
		const int32 OldQuantity =inventoryItem.GetQuantity();
		const int32 NewQuantity = OldQuantity - Amount;
				 
		if (NewQuantity <= 0)
			return Execute_RemoveItem(this, ItemGuid);
						 
		if (inventoryItem.SetQuantity(NewQuantity))
		{
			InventoryItems.MarkItemDirty(inventoryItem);
			OnItemQuantityChanged.Broadcast(inventoryItem, OldQuantity, NewQuantity);
			PostItemQuantityChanged(inventoryItem, OldQuantity, NewQuantity);
			return true;
		}
	}
	return false;
}

bool UMounteaInventoryComponent::ModifyItemDurability_Implementation(const FGuid& ItemGuid, const float DeltaDurability)
{
	if (!IsActive()) return false;
	
	if (!IsAuthority())
		return false;
	
	const int32 index = Execute_FindItemIndex(this, FInventoryItemSearchParams(ItemGuid));
	if (index != INDEX_NONE && InventoryItems.Items.IsValidIndex(index))
	{
		auto& inventoryItem = InventoryItems.Items[index];
		const float OldDurability = inventoryItem.GetDurability();
		const float NewDurability = FMath::Clamp(OldDurability + DeltaDurability, 0.f, 1.f);
				 
		if (inventoryItem.SetDurability(NewDurability))
		{
			InventoryItems.MarkItemDirty(inventoryItem);
			OnItemDurabilityChanged.Broadcast(inventoryItem, OldDurability, NewDurability);
			PostItemDurabilityChanged(inventoryItem, OldDurability, NewDurability);
			return true;
		}
	}
	return false;
}

void UMounteaInventoryComponent::ClearInventory_Server_Implementation()
{
	Execute_ClearInventory(this);
}

void UMounteaInventoryComponent::ClearInventory_Implementation()
{
	if (!IsAuthority())
	{
		ClearInventory_Server();
		return;
	}
	
	for (const auto& Item : InventoryItems.Items)
	{
		OnItemRemoved.Broadcast(Item);
	}

	this->InventoryItems.Items.Empty();
	this->InventoryItems.MarkArrayDirty();
}

bool UMounteaInventoryComponent::HasItem_Implementation(const FInventoryItemSearchParams& SearchParams) const
{
	const FMounteaInventoryItem foundItem = Execute_FindItem(this, SearchParams);
	return foundItem.IsItemValid();
}

void UMounteaInventoryComponent::ProcessInventoryNotification_Implementation(const FInventoryNotificationData& Notification)
{
	if (Notification.bIsSuppressed)
		return;

	if (!this->IsAuthority() || UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(this->GetWorld()))
	{
		this->OnNotificationProcessed.Broadcast(Notification);
		return;
	}

	this->ProcessInventoryNotification_Client(Notification.Text, Notification.SubText, Notification.bFireAndForget,
		Notification.ExpireDuration, UMounteaAdvancedInventoryJsonStatics::JsonObjectToString(Notification.Payload), Notification.WidgetClassOverride);
}

bool UMounteaInventoryComponent::IsAuthority() const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetWorld())
		return false;

	if (const ENetMode NetMode = Owner->GetWorld()->GetNetMode(); NetMode == NM_Standalone)
		return true;
	
	if (Owner->HasAuthority())
		return true;
		
	return false;
}

void UMounteaInventoryComponent::ChangeItemQuantity_Server_Implementation(const FGuid& ItemGuid, const int32 DeltaAmount)
{
	if (DeltaAmount < 0)
		Execute_DecreaseItemQuantity(this, ItemGuid, FMath::Abs(DeltaAmount));
	else if (DeltaAmount > 0)
		Execute_IncreaseItemQuantity(this, ItemGuid, FMath::Abs(DeltaAmount));
}

void UMounteaInventoryComponent::ProcessInventoryNotification_Client_Implementation(const FText& Text, const FText& SubText,
	const bool bFireAndForget, const float ExpireDuration, const FString& PayloadJson, const TSoftClassPtr<UUserWidget>& WidgetClassOverride)
{
	if (!this->GetWorld())
		return;

	// Preserve delivery ordering while retaining event facts even after the subject has been removed.
	this->GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
		[this, Text, SubText, bFireAndForget, ExpireDuration, PayloadJson, WidgetClassOverride]()
		{
			FInventoryNotificationData notification;
			notification.Text = Text;
			notification.SubText = SubText;
			notification.bFireAndForget = bFireAndForget;
			notification.ExpireDuration = ExpireDuration;
			notification.WidgetClassOverride = WidgetClassOverride;

			if (!PayloadJson.IsEmpty())
				notification.Payload = UMounteaAdvancedInventoryJsonStatics::ParseJsonObjectFromString(this, PayloadJson);

			this->OnNotificationProcessed.Broadcast(notification);
		}));
}

void UMounteaInventoryComponent::AddItem_Server_Implementation(const FMounteaInventoryItem& Item)
{
	Execute_AddItem(this, Item);
}

void UMounteaInventoryComponent::RemoveItem_Server_Implementation(const FGuid& ItemGuid)
{
	Execute_RemoveItem(this, ItemGuid);
}

bool UMounteaInventoryComponent::DropItem_Implementation(const FGuid& ItemGuid, const int32 Quantity)
{
	AActor* owner = this->GetOwner();

	if (!IsValid(owner) || !owner->GetWorld() || owner->IsTemplate() || this->IsTemplate() || !ItemGuid.IsValid() || Quantity <= 0)
		return false;

	if (owner->GetNetMode() == NM_Client)
	{
		if (!UMounteaInventorySystemStatics::FindClientRequestComponent<UMounteaInventoryComponent>(this, owner))
			return false;

		this->DropItem_Server(ItemGuid, Quantity);
		return true;
	}

	if (!owner->HasAuthority())
		return false;

	const FMounteaInventoryItem item = Execute_FindItem(this, FInventoryItemSearchParams(ItemGuid));

	if (!item.IsItemValid() || item.GetQuantity() < Quantity || Quantity > item.GetTemplate()->MaxQuantity
		|| !UMounteaInventoryPickupStatics::IsValidPickupClass(item.GetTemplate()->SpawnActor))
		return false;

	UClass* actorClass = item.GetTemplate()->SpawnActor.LoadSynchronous();
	AActor* droppedActor = FMounteaInventoryDropPlacement::SpawnActor(owner, actorClass, UMounteaInventoryStatics::GetDropConfig());

	if (!IsValid(droppedActor))
		return false;

	droppedActor->SetReplicates(true);
	const auto destination = UMounteaInventoryStatics::GetInventoryInterface(droppedActor);
	UObject* destinationObject = destination.GetObject();
	const auto* destinationComponent = Cast<UActorComponent>(destinationObject);

	if (!IsValid(destinationObject) || (destinationObject != droppedActor
		&& (!destinationComponent || destinationComponent->GetOwner() != droppedActor))
		|| !IMounteaAdvancedInventoryInterface::Execute_GetAllItems(destinationObject).IsEmpty())
	{
		droppedActor->Destroy();
		return false;
	}

	const int32 transferred = Execute_ItemTransfer(this, destination, ItemGuid, Quantity);

	if (transferred == Quantity)
		return true;

	if (IsValid(droppedActor) && IsValid(destinationObject)
		&& IMounteaAdvancedInventoryInterface::Execute_GetAllItems(destinationObject).IsEmpty())
		droppedActor->Destroy();

	return false;
}

int32 UMounteaInventoryComponent::ItemTransfer_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
	const FGuid& ItemGuid, const int32 Quantity)
{
	const AActor* owner = this->GetOwner();

	if (!IsValid(owner) || !ItemGuid.IsValid() || Quantity <= 0 || Target.GetObject() == this)
		return 0;

	if (owner->GetNetMode() == NM_Client)
	{
		const AActor* targetOwner = UMounteaInventoryStatics::GetOwningActor(Target);

		if (!IsValid(targetOwner) || owner->GetWorld() != targetOwner->GetWorld())
			return 0;

		auto* sender = UMounteaInventorySystemStatics::FindClientRequestComponent<UMounteaInventoryComponent>(this, owner);

		if (!sender)
			sender = UMounteaInventorySystemStatics::FindClientRequestComponent<UMounteaInventoryComponent>(Target.GetObject(), targetOwner);

		if (sender)
			sender->TransferItem_Server(this, Target, ItemGuid, Quantity);

		return 0;
	}

	const auto item = UMounteaInventoryStatics::PrepareItemForTransfer(this, Target, ItemGuid, Quantity);

	if (!item.IsItemValid() || !Execute_AddItem(Target.GetObject(), item))
		return 0;

	const bool removed = item.GetGuid() == ItemGuid
		? Execute_RemoveItem(this, ItemGuid)
		: Execute_DecreaseItemQuantity(this, ItemGuid, item.GetQuantity());

	return removed ? item.GetQuantity() : 0;
}

void UMounteaInventoryComponent::DropItem_Server_Implementation(const FGuid& ItemGuid, int32 Quantity)
{
	if (ItemGuid.IsValid() && Quantity > 0)
		Execute_DropItem(this, ItemGuid, Quantity);
}

void UMounteaInventoryComponent::TransferItem_Server_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source,
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity)
{
	const auto* sourceOwner = UMounteaInventoryStatics::GetOwningActor(Source);
	const auto* targetOwner = UMounteaInventoryStatics::GetOwningActor(Target);
	const auto* requester = this->GetOwner();

	if (Source.GetObject() == Target.GetObject() || !ItemGuid.IsValid() || Quantity <= 0)
		return;

	if (!IsValid(sourceOwner) || !IsValid(targetOwner) || (sourceOwner != requester && targetOwner != requester))
		return;

	if (sourceOwner->GetWorld() != targetOwner->GetWorld())
		return;

	const auto* otherOwner = sourceOwner == requester ? targetOwner : sourceOwner;
	const bool owned = otherOwner == requester || (requester->GetNetConnection() && requester->GetNetConnection() == otherOwner->GetNetConnection());

	if (!owned)
	{
		UObject* other = sourceOwner == requester ? Target.GetObject() : Source.GetObject();
		const auto* inventory = Cast<UMounteaInventoryComponent>(other);

		if (!inventory && other == otherOwner)
			inventory = otherOwner->FindComponentByClass<UMounteaInventoryComponent>();

		if (!inventory || !inventory->AllowsNonOwnerAccess())
			return;
	}

	Execute_ItemTransfer(Source.GetObject(), Target, ItemGuid, Quantity);
}

void UMounteaInventoryComponent::PostItemAdded_Client_Implementation(const FMounteaInventoryItem& Item)
{
	if (IsAuthority() && UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
	{
		Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
				MounteaInventoryNotificationBaseTypes::ItemAdded,
				this,
				Item,
				Item.Quantity
			));
	}
	
	OnItemAdded.Broadcast(Item);
}

void UMounteaInventoryComponent::PostItemRemoved_Client_Implementation(const FMounteaInventoryItem& Item)
{
	if (IsAuthority() && UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
	{
		Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
				MounteaInventoryNotificationBaseTypes::ItemRemoved,
				this,
				Item,
				Item.GetQuantity()
			));
	}
	
	OnItemRemoved.Broadcast(Item);
}

void UMounteaInventoryComponent::PostItemQuantityChanged_Implementation(const FMounteaInventoryItem& Item, const int32 OldQuantity, const int32 NewQuantity)
{
	if (IsAuthority() && UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
	{
		Execute_ProcessInventoryNotification(this, UMounteaInventoryStatics::CreateNotificationDataFromItem(
				OldQuantity > NewQuantity ? MounteaInventoryNotificationBaseTypes::ItemRemoved : MounteaInventoryNotificationBaseTypes::ItemAdded,
				this,
				Item,
				OldQuantity > NewQuantity ? FMath::Abs(OldQuantity - NewQuantity) : -FMath::Abs(OldQuantity - NewQuantity)
			));
	}
	
	OnItemQuantityChanged.Broadcast(Item, OldQuantity, NewQuantity);
}

void UMounteaInventoryComponent::PostItemDurabilityChanged_Implementation(const FMounteaInventoryItem& Item, const int32 OldDurability, const int32 NewDurability)
{
	OnItemDurabilityChanged.Broadcast(Item, OldDurability, NewDurability);
}
