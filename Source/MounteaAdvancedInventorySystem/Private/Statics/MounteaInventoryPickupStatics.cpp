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

#include "Statics/MounteaInventoryPickupStatics.h"

#include "Components/ActorComponent.h"
#include "Components/MounteaInventoryPickupComponent.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Interfaces/Inventory/MounteaInventoryPickup.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"

bool UMounteaInventoryPickupStatics::DropItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
	const FGuid& ItemGuid, int32 Quantity)
{
	return UMounteaInventoryStatics::DropItem(Target, ItemGuid, Quantity);
}

TMap<FGuid, bool> UMounteaInventoryPickupStatics::DropItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
	const TMap<FGuid, int32>& Quantities)
{
	TMap<FGuid, bool> results;

	for (const auto& request : Quantities)
	{
		results.Add(request.Key, DropItem(Target, request.Key, request.Value));
	}

	return results;
}

bool UMounteaInventoryPickupStatics::IsValidPickupClass(TSoftClassPtr<AActor> PickupClass)
{
	UClass* actorClass = PickupClass.LoadSynchronous();

	if (!IsValid(actorClass) || !actorClass->IsChildOf(AActor::StaticClass())
		|| actorClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
		return false;

	return UMounteaInventorySystemStatics::ClassImplementsInterfaceDeep(actorClass, UMounteaInventoryPickup::StaticClass());
}

UMounteaInventoryPickupComponent* UMounteaInventoryPickupStatics::GetPickupInventory(const UObject* Target)
{
	if (!IsValid(Target))
		return nullptr;

	bool found = false;
	UObject* provider = UMounteaInventorySystemStatics::GetSingleInterfaceByClass(Target, UMounteaInventoryPickup::StaticClass(), found).GetObject();

	if (!found)
		return nullptr;

	const auto* component = Cast<UActorComponent>(provider);
	const auto* owner = component ? component->GetOwner() : Cast<AActor>(provider);
	auto* inventory = IMounteaInventoryPickup::Execute_GetPickupInventory(provider);
	return IsValid(owner) && IsValid(inventory) && IMounteaAdvancedInventoryInterface::Execute_GetOwningActor(inventory) == owner ? inventory : nullptr;
}

bool UMounteaInventoryPickupStatics::InitializePickup(UObject* Target, const FMounteaInventoryItem& Item)
{
	auto* pickup = GetPickupInventory(Target);
	return pickup && IMounteaInventoryPickup::Execute_InitializePickup(pickup, Item);
}

bool UMounteaInventoryPickupStatics::CanInitializePickup(UObject* Target, const FMounteaInventoryItem& Item)
{
	auto* pickup = GetPickupInventory(Target);

	if (!pickup || Item.GetOwningInventory().GetObject())
		return false;

	const auto* owner = IMounteaAdvancedInventoryInterface::Execute_GetOwningActor(pickup);
	return IsValid(owner) && owner->HasAuthority() && IMounteaAdvancedInventoryInterface::Execute_GetAllItems(pickup).IsEmpty()
		&& IMounteaAdvancedInventoryInterface::Execute_CanAddItem(pickup, Item);
}

FMounteaInventoryItem UMounteaInventoryPickupStatics::GetPickupItem(const UObject* Target)
{
	auto* component = GetPickupInventory(Target);

	if (!component)
		return FMounteaInventoryItem();

	const auto items = IMounteaAdvancedInventoryInterface::Execute_GetAllItems(component);
	return items.IsEmpty() ? FMounteaInventoryItem() : items[0];
}

bool UMounteaInventoryPickupStatics::UpdatePickupQuantity(UObject* Target, int32 Quantity)
{
	auto* component = GetPickupInventory(Target);
	return component && IMounteaInventoryPickup::Execute_UpdatePickupQuantity(component, Quantity);
}

int32 UMounteaInventoryPickupStatics::GetPickupCapacity(UObject* Target, UObject* Interactor, int32 Quantity)
{
	auto* pickup = GetPickupInventory(Target);

	if (!pickup)
		return 0;

	const auto destination = UMounteaInventoryStatics::GetInventoryInterface(Interactor);
	return IMounteaInventoryPickup::Execute_GetPickupCapacity(pickup, destination, Quantity);
}

int32 UMounteaInventoryPickupStatics::CollectPickup(UObject* Target, UObject* Interactor, int32 Quantity)
{
	auto* pickup = GetPickupInventory(Target);

	if (!pickup)
		return 0;

	const auto destination = UMounteaInventoryStatics::GetInventoryInterface(Interactor);
	return UMounteaInventoryStatics::TransferItem(pickup, destination, GetPickupItem(pickup).GetGuid(), Quantity);
}

bool UMounteaInventoryPickupStatics::BindToOnPickupDepleted(UObject* Target, const FMounteaPickupDepletedBinding& Binding)
{
	auto* component = GetPickupInventory(Target);

	if (!component || !Binding.IsBound())
		return false;

	static_cast<IMounteaInventoryPickup*>(component)->GetOnPickupDepletedEventHandle().AddUnique(Binding);
	return true;
}

bool UMounteaInventoryPickupStatics::UnbindFromOnPickupDepleted(UObject* Target, const FMounteaPickupDepletedBinding& Binding)
{
	auto* component = GetPickupInventory(Target);

	if (!component || !Binding.IsBound())
		return false;

	static_cast<IMounteaInventoryPickup*>(component)->GetOnPickupDepletedEventHandle().Remove(Binding);
	return true;
}
