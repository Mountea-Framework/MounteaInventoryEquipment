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

#include "Components/MounteaInventoryPickupComponent.h"

#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"

UMounteaInventoryPickupComponent::UMounteaInventoryPickupComponent()
{
	this->SetIsReplicatedByDefault(true);
	this->InventoryType = EInventoryType::EIT_Loot;
	this->InventoryTypeFlag = EInventoryFlags::EIF_Lootable;
}

bool UMounteaInventoryPickupComponent::CanInitializePickup_Implementation(const FMounteaInventoryItem& Item) const
{
	return Item.IsItemValid() && Item.GetQuantity() > 0 && !Item.GetOwningInventory().GetObject();
}

int32 UMounteaInventoryPickupComponent::GetPickupCapacity_Implementation(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, int32 Quantity) const
{
	const auto item = UMounteaInventoryStatics::PrepareItemForTransfer(this, Target, this->GetStack().GetGuid(), Quantity);

	if (!item.IsItemValid() || !IMounteaAdvancedInventoryInterface::Execute_CanAddItem(Target.GetObject(), item))
		return 0;

	return item.GetQuantity();
}

UMounteaInventoryPickupComponent* UMounteaInventoryPickupComponent::GetPickupInventory_Implementation() const
{
	return const_cast<UMounteaInventoryPickupComponent*>(this);
}

void UMounteaInventoryPickupComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	RESET_REPLIFETIME_CONDITION(UMounteaInventoryPickupComponent, InventoryItems, COND_None);
}

bool UMounteaInventoryPickupComponent::InitializePickup_Implementation(const FMounteaInventoryItem& Item)
{
	return this->IsAuthority() && !Item.GetOwningInventory().GetObject()
		&& this->InventoryItems.Items.IsEmpty() && Execute_AddItem(this, Item);
}

FMounteaInventoryItem UMounteaInventoryPickupComponent::GetStack() const
{
	return this->InventoryItems.Items.IsEmpty() ? FMounteaInventoryItem() : this->InventoryItems.Items[0];
}

bool UMounteaInventoryPickupComponent::CanAddItem_Implementation(const FMounteaInventoryItem& Item) const
{
	if (!Super::CanAddItem_Implementation(Item) || Item.GetQuantity() <= 0)
		return false;

	if (!this->InventoryItems.Items.IsEmpty())
	{
		const auto& stack = this->InventoryItems.Items[0];
		return stack.GetGuid() != Item.GetGuid() && stack.CanStackWith(Item)
			&& Item.GetQuantity() <= Item.GetTemplate()->MaxQuantity - stack.GetQuantity();
	}

	if (Item.GetQuantity() > Item.GetTemplate()->MaxQuantity)
		return false;

	bool found = false;
	UObject* provider = UMounteaInventorySystemStatics::GetSingleInterfaceByClass(this->GetOwner(), UMounteaInventoryPickup::StaticClass(), found).GetObject();

	if (!found)
		provider = const_cast<UMounteaInventoryPickupComponent*>(this);

	return IMounteaInventoryPickup::Execute_CanInitializePickup(provider, Item);
}

bool UMounteaInventoryPickupComponent::UpdatePickupQuantity_Implementation(int32 Quantity)
{
	const auto stack = this->GetStack();

	if (!this->IsAuthority() || !stack.IsItemValid() || Quantity < 0)
		return false;

	if (Quantity == 0)
		return Execute_RemoveItem(this, stack.GetGuid());

	if (Quantity > stack.GetQuantity())
		return Execute_IncreaseItemQuantity(this, stack.GetGuid(), Quantity - stack.GetQuantity());

	if (Quantity < stack.GetQuantity())
		return Execute_DecreaseItemQuantity(this, stack.GetGuid(), stack.GetQuantity() - Quantity);

	return true;
}

bool UMounteaInventoryPickupComponent::RemoveItem_Implementation(const FGuid& ItemGuid)
{
	const auto stack = this->GetStack();

	if (!Super::RemoveItem_Implementation(ItemGuid))
		return false;

	if (this->IsAuthority() && this->InventoryItems.Items.IsEmpty())
	{
		this->OnPickupDepleted.Broadcast(this, stack);
		this->GetOwner()->Destroy();
	}

	return true;
}

void UMounteaInventoryPickupComponent::ClearInventory_Implementation()
{
	Execute_RemoveItem(this, this->GetStack().GetGuid());
}
