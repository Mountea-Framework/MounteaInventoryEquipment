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


#include "Definitions/MounteaInventoryItem.h"

#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Statics/MounteaInventoryStatics.h"

FInventoryItemSnapshot::FInventoryItemSnapshot(const struct FMounteaInventoryItem& Item)
	: Quantity(Item.GetQuantity())
	, Durability(Item.GetDurability())
	, CustomData(Item.GetCustomData())
{}

bool FInventoryItemSnapshot::HasQuantityChanged(const FMounteaInventoryItem& Current) const
{
	return Quantity != Current.GetQuantity();
}

int32 FInventoryItemSnapshot::GetQuantityDelta(const FMounteaInventoryItem& Current) const
{
	return Current.GetQuantity() - Quantity;
}

bool FInventoryItemSnapshot::HasDurabilityChanged(const FMounteaInventoryItem& Current) const
{
	return !FMath::IsNearlyEqual(Durability, Current.GetDurability());
}

float FInventoryItemSnapshot::GetDurabilityDelta(const FMounteaInventoryItem& Current) const
{
	return Current.GetDurability() - Durability;
}

bool FInventoryItemSnapshot::HasCustomDataChanged(const FMounteaInventoryItem& Current) const
{
	return CustomData != Current.GetCustomData();
}

FMounteaInventoryItem::FMounteaInventoryItem() : Guid(FGuid()),  Template(nullptr), OwningInventory(nullptr), Quantity(-1), Durability(-1.f)
{
}

FMounteaInventoryItem::FMounteaInventoryItem(UMounteaInventoryItemTemplate* InTemplate, const int32 InQuantity, const float InDurability, TScriptInterface<IMounteaAdvancedInventoryInterface> InOwningInventory)
	: Guid(FGuid())
	, Template(nullptr)
	, OwningInventory(InOwningInventory)
{
	if (!IsValid(InTemplate))
		return;
			
	Template = InTemplate;
	Guid = FGuid::NewGuid();
		
	Template = InTemplate;
	Quantity = FMath::Clamp(InQuantity, 0, Template->MaxQuantity);
			
	if (Template->bHasDurability)
		Durability = FMath::Clamp(InDurability, 0.f, Template->MaxDurability);
}

bool FMounteaInventoryItem::IsItemValid() const
{
	return Guid.IsValid() && IsValid(Template);
}

bool FMounteaInventoryItem::IsItemInInventory() const
{
	return OwningInventory != nullptr;
}

bool FMounteaInventoryItem::HasSameStackState(const FMounteaInventoryItem& Other) const
{
	return *this == Other && this->Quantity == Other.Quantity && this->Durability == Other.Durability
		&& this->OwningInventory.GetObject() == Other.OwningInventory.GetObject() && this->CustomData == Other.CustomData
		&& this->AffectorSlots.OrderIndependentCompareEqual(Other.AffectorSlots);
}

bool FMounteaInventoryItem::CanStackWith(const FMounteaInventoryItem& Other) const
{
	if (!IsValid(this->Template) || this->Template != Other.Template)
		return false;

	const uint8 itemFlags = static_cast<uint8>(this->Template->ItemFlags);
	const bool isStackable = (itemFlags & static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable)) != 0;
	const bool isUnique = (itemFlags & static_cast<uint8>(EInventoryItemFlags::EIIF_Unique)) != 0;

	return isStackable && !isUnique && this->Durability == Other.Durability
		&& this->CustomData == Other.CustomData && this->AffectorSlots.IsEmpty() && Other.AffectorSlots.IsEmpty();
}

FString FMounteaInventoryItem::ToString() const
{
	//FString Builder;
	TStringBuilder<512> Builder;

	if (!IsItemValid())
		return TEXT("Invalid Item!");
	
	Builder.Appendf(TEXT("Item [%s] (GUID: %s)\n"), 
		*GetTemplate()->DisplayName.ToString(), 
		*GetGuid().ToString());
	
	Builder.Appendf(TEXT("Quantity: %d/%d\n"), 
		GetQuantity(), 
		GetTemplate()->MaxQuantity);
	
	if (static_cast<uint8>(GetTemplate()->ItemFlags) & static_cast<uint8>(EInventoryItemFlags::EIIF_Durable))
	{
		Builder.Appendf(TEXT("Durability: %.1f/%.1f\n"), 
			GetDurability(), 
			GetTemplate()->MaxDurability);
	}
	
	if (!CustomData.IsEmpty())
	{
		Builder.Append(TEXT("Custom Data: "));
		Builder.Append(CustomData.ToString());
		Builder.Append(TEXT("\n"));
	}
	
	if (AffectorSlots.Num() > 0)
	{
		Builder.Append(TEXT("Affectors:\n"));
		for (const auto& Pair : AffectorSlots)
		{
			Builder.Appendf(TEXT("  - %s: %s\n"), 
				*Pair.Key.ToString(), 
				*Pair.Value.ToString());
		}
	}
	
	return Builder.ToString();
}

FText FMounteaInventoryItem::GetItemName() const
{
	return IsValid(Template) ? Template->DisplayName : NSLOCTEXT("InventoryItem", "InvalidName", "Invalid");
}

FText FMounteaInventoryItem::GetItemShortInfo() const
{
	return IsValid(Template) ? Template->ItemShortInfo : NSLOCTEXT("InventoryItem", "InvalidShortInfo", "Invalid");
}

FText FMounteaInventoryItem::GetItemLongInfo() const
{
	return IsValid(Template) ? Template->ItemLongInfo : NSLOCTEXT("InventoryItem", "ItemLongInfo", "Invalid");
}

UTexture2D* FMounteaInventoryItem::GetCover() const
{
	return IsValid(Template) ? Template->ItemCover.LoadSynchronous() : nullptr;
}

bool FMounteaInventoryItem::SetTemplate(UMounteaInventoryItemTemplate* InTemplate)
{
	if (InTemplate != Template && IsValid(InTemplate))
	{
		Template = InTemplate;
		return true;
	}
	return false;
}

bool FMounteaInventoryItem::SetQuantity(const int32 InQuantity)
{
	if (InQuantity == Quantity || !IsValid(Template))
		return false;

	if (InQuantity >= 0 && InQuantity <= Template->MaxQuantity)
	{
		Quantity = InQuantity;
		return true;
	}
	
	return false;
}

bool FMounteaInventoryItem::SetDurability(const float InDurability)
{
	if (InDurability == Durability || !IsValid(Template))
		return false;

	if (!Template->bHasDurability)
		return false;

	if ((FMath::IsNearlyZero(InDurability) || InDurability > 0.0f) && InDurability <= Template->MaxDurability)
	{
		Durability = InDurability;
		return true;
	}
	
	return false;
}

bool FMounteaInventoryItem::SetAffectorSlots(const TMap<FGameplayTag, FGuid>& InAffectorSlots)
{
	if (InAffectorSlots.Num() != AffectorSlots.Num())
	{
		for (const auto& Pair : InAffectorSlots)
		{
			if (!Pair.Value.IsValid())
				return false;
		}
		
		AffectorSlots = InAffectorSlots;
		return true;
	}
	
	bool bHasDifference = false;
	
	for (const auto& Pair : InAffectorSlots)
	{
		const FGuid* ExistingGuid = AffectorSlots.Find(Pair.Key);
		
		if (!ExistingGuid || *ExistingGuid != Pair.Value)
		{
			if (!Pair.Value.IsValid())
				return false;
			
			bHasDifference = true;
			break;
		}
	}

	if (bHasDifference)
	{
		AffectorSlots = InAffectorSlots;
		return true;
	}

	return false;
}

bool FMounteaInventoryItem::SetOwningInventory(const TScriptInterface<IMounteaAdvancedInventoryInterface>& InOwningInventory)
{
	if (InOwningInventory == OwningInventory)
		return false;

	OwningInventory = InOwningInventory;
	return true;
}

bool FMounteaInventoryItem::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	Ar << Guid;
	Ar << Template;
	Ar << Quantity;
	Ar << Durability;
	CustomData.NetSerialize(Ar, Map, bOutSuccess);

	// Handle TScriptInterface serialization
	UObject* OwningInventoryObj = nullptr;
	if (Ar.IsSaving())
		OwningInventoryObj = OwningInventory.GetObject();
	Ar << OwningInventoryObj;
	if (Ar.IsLoading())
		OwningInventory = TScriptInterface<IMounteaAdvancedInventoryInterface>(OwningInventoryObj);

	if (Ar.IsLoading())
		AffectorSlots.Empty();
		
	int32 NumPairs = AffectorSlots.Num();
	Ar << NumPairs;

	if (Ar.IsLoading())
	{
		for (int32 i = 0; i < NumPairs; ++i)
		{
			FGameplayTag Key;
			FGuid Value;
			Ar << Key;
			Ar << Value;
			AffectorSlots.Add(Key, Value);
		}
	}
	else
	{
		for (const auto& Pair : AffectorSlots)
		{
			FGameplayTag Key = Pair.Key;
			FGuid Value = Pair.Value;
			Ar << Key;
			Ar << Value;
		}
	}
	
	bOutSuccess = true;
	return true;
}

IMounteaAdvancedInventoryInterface* FMounteaInventoryItem::GetObserverInventory() const
{
	const auto* owner = UMounteaInventoryStatics::GetOwningActor(this->OwningInventory);

	if (!IsValid(owner) || owner->HasAuthority() || owner->HasLocalNetOwner())
		return nullptr;

	return this->OwningInventory.GetInterface();
}

void FMounteaInventoryItem::PostReplicatedAdd(const FInventoryItemArray& InArraySerializer)
{
	if (!IsValid(this->OwningInventory.GetObject()))
		return;

	this->CapturePreReplicationSnapshot();

	if (auto* inventory = this->GetObserverInventory())
		inventory->GetOnItemAddedEventHandle().Broadcast(*this);

	IMounteaAdvancedInventoryInterface::Execute_ProcessInventoryNotification(this->OwningInventory.GetObject(),
		UMounteaInventoryStatics::CreateNotificationDataFromItem(MounteaInventoryNotificationBaseTypes::ItemAdded,
			this->OwningInventory, *this, this->Quantity));
}

void FMounteaInventoryItem::PostReplicatedChange(const FInventoryItemArray& InArraySerializer)
{
	if (!IsValid(this->OwningInventory.GetObject()))
		return;

	if (!IsValid(this->Template))
	{
		LOG_ERROR(TEXT("[MAI-ITM-001] [Inventory Item Client Update] Invalid Template! Aborting!"))
		return;
	}

	if (this->PreReplicationSnapshot.HasQuantityChanged(*this))
	{
		const int32 quantityDelta = this->PreReplicationSnapshot.GetQuantityDelta(*this);

		if (auto* inventory = this->GetObserverInventory())
			inventory->GetOnItemQuantityChangedEventHandle().Broadcast(*this, this->Quantity - quantityDelta, this->Quantity);

		const FString notificationType = quantityDelta > 0
			? MounteaInventoryNotificationBaseTypes::ItemAdded
			: MounteaInventoryNotificationBaseTypes::ItemRemoved;

		IMounteaAdvancedInventoryInterface::Execute_ProcessInventoryNotification(this->OwningInventory.GetObject(),
			UMounteaInventoryStatics::CreateNotificationDataFromItem(notificationType, this->OwningInventory, *this, quantityDelta));
	}

	if (this->Template->bHasDurability && this->PreReplicationSnapshot.HasDurabilityChanged(*this))
	{
		const float durabilityDelta = this->PreReplicationSnapshot.GetDurabilityDelta(*this);
		FString notificationType;
		int32 displayAmount = static_cast<int32>(durabilityDelta);

		if (durabilityDelta > 0.0f)
		{
			notificationType = FMath::IsNearlyEqual(this->GetDurability(), this->Template->MaxDurability)
				? MounteaInventoryNotificationBaseTypes::DurabilityMax
				: MounteaInventoryNotificationBaseTypes::DurabilityIncreased;
		}
		else if (durabilityDelta < 0.0f)
		{
			const bool isDepleted = FMath::IsNearlyZero(this->GetDurability());
			notificationType = isDepleted
				? MounteaInventoryNotificationBaseTypes::DurabilityZero
				: MounteaInventoryNotificationBaseTypes::DurabilityDecreased;

			if (isDepleted)
				displayAmount = 0;
		}

		if (!notificationType.IsEmpty())
		{
			IMounteaAdvancedInventoryInterface::Execute_ProcessInventoryNotification(this->OwningInventory.GetObject(),
				UMounteaInventoryStatics::CreateNotificationDataFromItem(notificationType, this->OwningInventory, *this, displayAmount, durabilityDelta));
		}
	}

	this->CapturePreReplicationSnapshot();
}

void FMounteaInventoryItem::PreReplicatedRemove(const FInventoryItemArray& InArraySerializer)
{
	if (!IsValid(this->OwningInventory.GetObject()))
		return;

	if (auto* inventory = this->GetObserverInventory())
		inventory->GetOnItemRemovedEventHandle().Broadcast(*this);

	IMounteaAdvancedInventoryInterface::Execute_ProcessInventoryNotification(this->OwningInventory.GetObject(),
		UMounteaInventoryStatics::CreateNotificationDataFromItem(MounteaInventoryNotificationBaseTypes::ItemRemoved,
			this->OwningInventory, *this, -this->Quantity));
}
