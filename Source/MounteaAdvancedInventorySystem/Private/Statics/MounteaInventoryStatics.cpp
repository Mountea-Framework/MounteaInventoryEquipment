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


#include "Statics/MounteaInventoryStatics.h"

#include "Algo/Copy.h"
#include "Interfaces/ItemActions/MounteaItemActionContextInterface.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "Components/MounteaDroppedItemComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Statics/MounteaItemActionContextStatics.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaAdvancedInventoryNotification.h"
#include "Definitions/MounteaInventoryBaseUIEnums.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaEquipmentBaseDataTypes.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Helpers/MounteaJsonObject.h"
#include "Misc/ScopeExit.h"
#include "Statics/MounteaInventoryDropPlacement.h"
#include "UObject/ObjectKey.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"

#define MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryInterface* nativeInterface = Cast<IMounteaAdvancedInventoryInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().AddUnique(Binding); \
	return true

#define MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryInterface* nativeInterface = Cast<IMounteaAdvancedInventoryInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().Remove(Binding); \
	return true

#pragma region ItemActions

UMounteaInventoryScriptableAction* UMounteaInventoryStatics::CreateInitializedItemAction(UObject* Target,
	UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	if (!IsValid(Target) || !Target->Implements<UMounteaItemActionContextInterface>() ||
		!IsValid(ConfiguredAction) || !ConfiguredAction->IsConfiguredAction() || !IsValid(Subject))
		return nullptr;

	const auto* payload = IMounteaItemActionContextInterface::Execute_BuildItemActionPayload(Target, ConfiguredAction, Subject);

	return UMounteaInventoryScriptableAction::CreateInvocation(Target, ConfiguredAction, payload, Subject);
}

bool UMounteaInventoryStatics::ExecuteInventoryAction(UMounteaInventoryScriptableAction* Target)
{
	return IsValid(Target) && Target->ExecuteInvocation();
}

bool UMounteaInventoryStatics::ExecuteItemActionCallback(UMounteaSelectableInventoryItemAction* QueuedAction, UMounteaJsonObject* Response)
{
	if (!IsValid(QueuedAction) || !QueuedAction->IsPendingInvocation() || !QueuedAction->ClaimCallbackResponse(Response))
		return false;

	auto* callback = UMounteaInventoryScriptableAction::CreateInvocation(QueuedAction, QueuedAction->GetCallbackItemAction(),
		Response, QueuedAction->GetInvocationSubject());

	return ExecuteInventoryAction(callback);
}

bool UMounteaInventoryStatics::ResolveItemActionTarget(UMounteaInventoryScriptableAction* Action,
	TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory, FMounteaInventoryItem& Item)
{
	const auto* subject = IsValid(Action) ? Action->GetInvocationSubject() : nullptr;
	return UMounteaItemActionContextStatics::ResolveItemFromPayload(subject, Inventory, Item);
}

bool UMounteaInventoryStatics::IsItemActionExecuting(UMounteaInventoryScriptableAction* Action)
{
	return IsValid(Action) && Action->IsExecutingInvocation();
}

UMounteaJsonObject* UMounteaInventoryStatics::CreateItemActionPayload(UObject* Owner, const FGuid& ItemGuid)
{
	if (!IsValid(Owner))
	{
		return nullptr;
	}

	UMounteaJsonObject* payload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(Owner, TEXT("InventoryActionSubject"));
	if (!IsValid(payload))
	{
		return nullptr;
	}

	UMounteaJsonObject* result = nullptr;
	if (!UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(payload, TEXT("owningInventory"), Owner, result))
	{
		return nullptr;
	}

	if (!payload->SetGuidField(TEXT("itemGuid"), ItemGuid, result))
	{
		return nullptr;
	}

	return payload;
}

FGameplayTagContainer UMounteaInventoryStatics::GetInventoryActionTags(UMounteaInventoryScriptableAction* Target)
{
	return IsValid(Target) ? Target->GetInventoryActionTags() : FGameplayTagContainer();
}

#pragma endregion 

#pragma region Bindings

bool UMounteaInventoryStatics::BindToOnItemAdded(UObject* Target, const FMounteaInventoryItemAddedBinding& Binding)
{
	MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemAddedEventHandle);
}

bool UMounteaInventoryStatics::UnbindFromOnItemAdded(UObject* Target, const FMounteaInventoryItemAddedBinding& Binding)
{
	MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemAddedEventHandle);
}

bool UMounteaInventoryStatics::BindToOnItemRemoved(UObject* Target, const FMounteaInventoryItemRemovedBinding& Binding)
{
	MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemRemovedEventHandle);
}

bool UMounteaInventoryStatics::UnbindFromOnItemRemoved(UObject* Target, const FMounteaInventoryItemRemovedBinding& Binding)
{
	MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemRemovedEventHandle);
}

bool UMounteaInventoryStatics::BindToOnItemQuantityChanged(UObject* Target, const FMounteaInventoryItemQuantityChangedBinding& Binding)
{
	MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemQuantityChangedEventHandle);
}

bool UMounteaInventoryStatics::UnbindFromOnItemQuantityChanged(UObject* Target, const FMounteaInventoryItemQuantityChangedBinding& Binding)
{
	MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemQuantityChangedEventHandle);
}

bool UMounteaInventoryStatics::BindToOnItemDurabilityChanged(UObject* Target, const FMounteaInventoryItemDurabilityChangedBinding& Binding)
{
	MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemDurabilityChangedEventHandle);
}

bool UMounteaInventoryStatics::UnbindFromOnItemDurabilityChanged(UObject* Target, const FMounteaInventoryItemDurabilityChangedBinding& Binding)
{
	MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, GetOnItemDurabilityChangedEventHandle);
}

bool UMounteaInventoryStatics::BindToOnNotificationProcessed(UObject* Target, const FMounteaInventoryNotificationProcessedBinding& Binding)
{
	MOUNTEA_BIND_INVENTORY_DELEGATE(Target, Binding, GetOnNotificationProcessedEventHandle);
}

bool UMounteaInventoryStatics::UnbindFromOnNotificationProcessed(UObject* Target, const FMounteaInventoryNotificationProcessedBinding& Binding)
{
	MOUNTEA_UNBIND_INVENTORY_DELEGATE(Target, Binding, GetOnNotificationProcessedEventHandle);
}

#pragma endregion

FInventoryCategoryData UMounteaInventoryStatics::GetInventoryCategoryData(const FString& CategoryName, const FString ParentCategory, bool& bResult)
{
	bResult = false;
	if (CategoryName.IsEmpty()) return FInventoryCategoryData();
	
	const auto inventoryConfig = GetInventorySettingsConfig();
	if (!inventoryConfig) return FInventoryCategoryData();
	
	if (ParentCategory.IsEmpty())
	{
		bResult = inventoryConfig->AllowedCategories.Contains(CategoryName);
		if (bResult)
		{
			auto inventoryCategory = *inventoryConfig->AllowedCategories.Find(CategoryName);
			return inventoryCategory.CategoryData;
		}
		return FInventoryCategoryData();
	}
	
	if (!inventoryConfig->AllowedCategories.Contains(ParentCategory)) return FInventoryCategoryData();

	const FInventoryCategory parentCategory = *inventoryConfig->AllowedCategories.Find(ParentCategory);
		
	bResult = parentCategory.SubCategories.Contains(CategoryName);
	if (bResult)
	{
		auto inventoryCategory = *parentCategory.SubCategories.Find(CategoryName);
		return inventoryCategory;
	}
	return FInventoryCategoryData();
}

UMounteaAdvancedInventorySettings* UMounteaInventoryStatics::GetInventorySettings()
{
	return GetMutableDefault<UMounteaAdvancedInventorySettings>();
}

UMounteaAdvancedInventorySettingsConfig* UMounteaInventoryStatics::GetInventorySettingsConfig()
{
	const auto settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!settings) 
		return nullptr;
	return settings->AdvancedInventorySettingsConfig.LoadSynchronous();
}

UPrimaryDataAsset* UMounteaInventoryStatics::GetTemplateConfig(const FString& Key)
{
	const auto config = GetInventorySettingsConfig();
	if (!config) 
		return nullptr;
	const auto templateConfig = config->TemplatesConfig.Find(Key);
	return templateConfig ? templateConfig->LoadSynchronous() : nullptr;
}

UMounteaInventoryDropConfig* UMounteaInventoryStatics::GetDropConfig()
{
	return Cast<UMounteaInventoryDropConfig>(GetTemplateConfig(TEXT("ItemDropConfig")));
}

static TArray<UObject*, TInlineAllocator<3>> GetRelatedInventoryTargets(UObject* Target)
{
	if (const UUserWidget* widget = Cast<UUserWidget>(Target))
		return {widget->GetOwningPlayerPawn(), widget->GetOwningPlayer(), widget->GetOwningPlayerState()};

	if (const UActorComponent* component = Cast<UActorComponent>(Target))
		return {component->GetOwner()};

	if (const APlayerController* controller = Cast<APlayerController>(Target))
		return {controller->GetPawn(), controller->GetPlayerState<APlayerState>(), controller->GetOwner()};

	if (const APawn* pawn = Cast<APawn>(Target))
		return {pawn->GetController(), pawn->GetPlayerState(), pawn->GetOwner()};

	if (const APlayerState* playerState = Cast<APlayerState>(Target))
		return {playerState->GetPlayerController(), playerState->GetPawn(), playerState->GetOwner()};

	if (const AActor* actor = Cast<AActor>(Target))
		return {actor->GetOwner()};

	return {};
}

TScriptInterface<IMounteaAdvancedInventoryInterface> UMounteaInventoryStatics::GetInventoryInterface(UObject* Target)
{
	if (!IsValid(Target))
		return nullptr;

	constexpr int32 maxSearchLevels = 8;
	TArray<UObject*, TInlineAllocator<8>> currentLevel = {Target};
	TArray<UObject*, TInlineAllocator<8>> visited;

	for (int32 depth = 0; depth < maxSearchLevels && !currentLevel.IsEmpty(); ++depth)
	{
		visited.Append(currentLevel);
		TArray<UObject*, TInlineAllocator<8>> nextLevel;
		const auto isNewTarget = [&visited, &nextLevel](UObject* Object)
		{
			return IsValid(Object) && !visited.Contains(Object) && !nextLevel.Contains(Object);
		};

		for (UObject* candidate : currentLevel)
		{
			bool found = false;
			const auto inventory = UMounteaInventorySystemStatics::GetSingleInterfaceByClass(
				candidate, UMounteaAdvancedInventoryInterface::StaticClass(), found);

			if (found && IsValid(inventory.GetObject()))
				return inventory.GetObject();

			Algo::CopyIf(GetRelatedInventoryTargets(candidate), nextLevel, isNewTarget);
		}

		currentLevel = MoveTemp(nextLevel);
	}

	return nullptr;
}

FMounteaInventoryItem UMounteaInventoryStatics::NewInventoryItem(const FGuid& ItemGuid)
{
	return FMounteaInventoryItem(ItemGuid);
}

AActor* UMounteaInventoryStatics::GetOwningActor(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target)
{
	return Target.GetObject() ? Target->Execute_GetOwningActor(Target.GetObject()) : nullptr;
}

bool UMounteaInventoryStatics::AddItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FMounteaInventoryItem& Item)
{
	return Target.GetObject() ? Target->Execute_AddItem(Target.GetObject(), Item) : false;
}

bool UMounteaInventoryStatics::RemoveItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid)
{
	return Target.GetObject() ? Target->Execute_RemoveItem(Target.GetObject(), ItemGuid) : false;
}

bool UMounteaInventoryStatics::DropItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
	const FGuid& ItemGuid, int32 Quantity)
{
	UObject* inventory = Target.GetObject();

	if (!IsValid(inventory) || !inventory->Implements<UMounteaAdvancedInventoryInterface>() || !ItemGuid.IsValid() || Quantity <= 0)
		return false;

	AActor* owner = IMounteaAdvancedInventoryInterface::Execute_GetOwningActor(inventory);
	const FInventoryItemSearchParams search(ItemGuid);
	const auto item = IMounteaAdvancedInventoryInterface::Execute_FindItem(inventory, search);

	if (!IsValid(owner) || !owner->GetWorld() || !item.IsItemValid() || item.GetQuantity() < Quantity || item.GetTemplate()->SpawnActor.IsNull())
		return false;

	if (owner->GetNetMode() == NM_Client)
	{
		auto* component = Cast<UMounteaInventoryComponent>(inventory);

		if (!IsValid(component) || !component->GetIsReplicated() || !owner->GetIsReplicated() || !owner->HasLocalNetOwner())
			return false;

		component->DropItem_Server(ItemGuid, Quantity);
		return true;
	}

	// Actor construction and inventory delegates can synchronously request another drop of this stack.
	static TSet<TPair<FObjectKey, FGuid>> activeDrops;
	const TPair<FObjectKey, FGuid> key(FObjectKey(inventory), ItemGuid);

	if (activeDrops.Contains(key))
		return false;

	activeDrops.Add(key);
	ON_SCOPE_EXIT
	{
		activeDrops.Remove(key);
	};

	const auto* config = GetDropConfig();
	UClass* actorClass = item.GetTemplate()->SpawnActor.LoadSynchronous();
	AActor* droppedActor = FMounteaInventoryDropPlacement::SpawnActor(owner, actorClass, config);

	if (!IsValid(droppedActor))
		return false;

	const auto current = IsValid(inventory)
		? IMounteaAdvancedInventoryInterface::Execute_FindItem(inventory, search)
		: FMounteaInventoryItem();

	if (current.GetTemplate() != item.GetTemplate() || current.GetQuantity() < Quantity)
	{
		droppedActor->Destroy();
		return false;
	}

	auto* droppedStack = droppedActor->FindComponentByClass<UMounteaDroppedItemComponent>();

	if (!droppedStack)
	{
		droppedStack = NewObject<UMounteaDroppedItemComponent>(droppedActor);
		droppedActor->AddInstanceComponent(droppedStack);
	}

	droppedStack->DroppedItem = current;
	droppedStack->DroppedItem.SetOwningInventory(nullptr);

	if (Quantity < current.GetQuantity())
	{
		droppedStack->DroppedItem.SetGuid(FGuid::NewGuid());
		droppedStack->DroppedItem.Quantity = Quantity;
	}

	droppedActor->SetReplicates(true);

	if (!droppedStack->IsRegistered())
		droppedStack->RegisterComponent();

	if (!IMounteaAdvancedInventoryInterface::Execute_DecreaseItemQuantity(inventory, ItemGuid, Quantity))
	{
		droppedActor->Destroy();
		return false;
	}

	return true;
}

bool UMounteaInventoryStatics::CanAddItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FMounteaInventoryItem& Item)
{
	return Target.GetObject() ? Target->Execute_CanAddItem(Target.GetObject(), Item) : false;
}

bool UMounteaInventoryStatics::AddItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, const int32 Quantity, const float Durability)
{
	return Target.GetObject() ? Target->Execute_AddItemFromTemplate(Target.GetObject(), Template, Quantity, Durability) : false;
}

bool UMounteaInventoryStatics::RemoveItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, const int32 Quantity)
{
	return Target.GetObject() ? Target->Execute_RemoveItemFromTemplate(Target.GetObject(), Template, Quantity) : false;
}

bool UMounteaInventoryStatics::CanAddItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, const int32 Quantity)
{
	return Target.GetObject() ? Target->Execute_CanAddItemFromTemplate(Target.GetObject(), Template, Quantity) : false;
}

FMounteaInventoryItem UMounteaInventoryStatics::FindItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams)
{
	return Target.GetObject() ? Target->Execute_FindItem(Target.GetObject(), SearchParams) : FMounteaInventoryItem();
}

int32 UMounteaInventoryStatics::FindItemIndex(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams)
{
	return Target.GetObject() ? Target->Execute_FindItemIndex(Target.GetObject(), SearchParams) : INDEX_NONE;
}

TArray<FMounteaInventoryItem> UMounteaInventoryStatics::FindItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams)
{
	return Target.GetObject() ? Target->Execute_FindItems(Target.GetObject(), SearchParams) : TArray<FMounteaInventoryItem>();
}

TArray<FMounteaInventoryItem> UMounteaInventoryStatics::GetAllItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target)
{
	return Target.GetObject() ? Target->Execute_GetAllItems(Target.GetObject()) : TArray<FMounteaInventoryItem>();
}

void UMounteaInventoryStatics::ClearInventory(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target)
{
	if (Target.GetObject())
		Target->Execute_ClearInventory(Target.GetObject());
}

bool UMounteaInventoryStatics::HasItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target,
	const FInventoryItemSearchParams& SearchParams)
{
	return IsValid(Target.GetObject()) ? Target->Execute_HasItem(Target.GetObject(), SearchParams) : false;
}

bool UMounteaInventoryStatics::IncreaseItemQuantity(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, const int32 Amount)
{
	return Target.GetObject() ? Target->Execute_IncreaseItemQuantity(Target.GetObject(), ItemGuid, Amount) : false;
}

bool UMounteaInventoryStatics::DecreaseItemQuantity(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, const int32 Amount)
{
	return Target.GetObject() ? Target->Execute_DecreaseItemQuantity(Target.GetObject(), ItemGuid, Amount) : false;
}

bool UMounteaInventoryStatics::ModifyItemDurability(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, const float DeltaDurability)
{
	return Target.GetObject() ? Target->Execute_ModifyItemDurability(Target.GetObject(), ItemGuid, DeltaDurability) : false;
}

void UMounteaInventoryStatics::ProcessInventoryNotification(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryNotificationData& Notification)
{
	if (Target.GetObject())
		Target->Execute_ProcessInventoryNotification(Target.GetObject(), Notification);
}

FString UMounteaInventoryStatics::InventoryToString(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target)
{
	if (!Target.GetObject() || !Target.GetObject()->Implements<UMounteaAdvancedInventoryInterface>())
		return FString();
	
	TArray<FMounteaInventoryItem> allItems = GetAllItems(Target);
	AActor* inventoryOwner = GetOwningActor(Target);
	
	FString returnValue = FString::Printf(TEXT("Inventory [Owner: %s, Items: %d]\n"),
		inventoryOwner ? *inventoryOwner->GetName() : TEXT("None"),
		allItems.Num()
	);
	
	for (int32 i = 0; i < allItems.Num(); ++i)
	{
		returnValue += FString::Printf(TEXT("[%d] %s\n"), i, *InventoryItemToString(allItems[i]));
	}
	
	return returnValue;
}

FString UMounteaInventoryStatics::InventoryItemToString(const FMounteaInventoryItem& Item)
{
	return Item.ToString();
}

FInventoryCategory UMounteaInventoryStatics::GetInventoryCategory(const FMounteaInventoryItem& Item)
{
	if (!Item.Template) return FInventoryCategory();
	const auto settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!settings) return FInventoryCategory();
	const auto advancedInventorySettingsConfig = settings->AdvancedInventorySettingsConfig.LoadSynchronous();
	if (!advancedInventorySettingsConfig) return FInventoryCategory();
	const auto categoryKey = Item.Template->ItemCategory;
	return advancedInventorySettingsConfig->AllowedCategories.Contains(categoryKey) ? advancedInventorySettingsConfig->AllowedCategories.FindChecked(categoryKey) : FInventoryCategory();
}

FString UMounteaInventoryStatics::GetInventoryCategoryKey(const FMounteaInventoryItem& Item)
{
	if (!Item.Template) return TEXT("");
	return Item.Template->ItemCategory;
}

FInventoryRarity UMounteaInventoryStatics::GetInventoryRarity(const FMounteaInventoryItem& Item)
{
	if (!Item.Template) 
		return FInventoryRarity();
	const auto settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!settings) 
		return FInventoryRarity();
	const auto advancedInventorySettingsConfig = settings->AdvancedInventorySettingsConfig.LoadSynchronous();
	if (!advancedInventorySettingsConfig) 
		return FInventoryRarity();
	const auto rarityKey = Item.Template->ItemRarity;
	return advancedInventorySettingsConfig->AllowedRarities.Contains(rarityKey) ? advancedInventorySettingsConfig->AllowedRarities.FindChecked(rarityKey) : FInventoryRarity();
}

FString UMounteaInventoryStatics::GetInventoryRarityKey(const FMounteaInventoryItem& Item)
{
	if (!Item.Template) return TEXT("");
	return Item.Template->ItemCategory;
}

FText UMounteaInventoryStatics::GetInventoryItemName(const FMounteaInventoryItem& Item)
{
	return Item.GetItemName();
}

FText UMounteaInventoryStatics::GetInventoryItemShortInfo(const FMounteaInventoryItem& Item)
{
	return Item.GetItemShortInfo();
}

FText UMounteaInventoryStatics::GetInventoryItemLongInfo(const FMounteaInventoryItem& Item)
{
	return Item.GetItemLongInfo();
}

UTexture2D* UMounteaInventoryStatics::GetInventoryItemCover(const FMounteaInventoryItem& Item)
{
	return Item.GetCover();
}

bool UMounteaInventoryStatics::IsInventoryItemValid(const FMounteaInventoryItem& Item)
{
	return Item.IsItemValid();
}

TArray<UMounteaCallbackInventoryItemAction*> UMounteaInventoryStatics::GetItemActions(const FMounteaInventoryItem& Item)
{	
	const auto itemTemplate = Item.GetTemplate();
	if (!itemTemplate) return {};
    
	TArray<UMounteaCallbackInventoryItemAction*> validActions;
	const TArray<UMounteaSelectableInventoryItemAction*> uniqueActions = GetDisplayableItemActions(Item);

	Algo::TransformIf(
		uniqueActions,
		validActions,
		[](const UMounteaSelectableInventoryItemAction* A)
		{
			return A && A->GetCallbackItemAction() != nullptr;
		},
		[](const UMounteaSelectableInventoryItemAction* A)
		{
			return A->GetCallbackItemAction();
		}
	);

	return validActions;
}

TArray<UMounteaSelectableInventoryItemAction*> UMounteaInventoryStatics::GetDisplayableItemActions(const FMounteaInventoryItem& Item)
{	
	const auto itemTemplate = Item.GetTemplate();
	if (!itemTemplate) return {};
	
	const UMounteaJsonObject* payload = CreateItemActionPayload(Item.GetOwningInventory().GetObject(), Item.GetGuid());
	if (!payload)
	{
		return {};
	}

	const TArray<UMounteaSelectableInventoryItemAction*> uniqueActions = itemTemplate->ItemActions;
	TArray<UMounteaSelectableInventoryItemAction*> validActions = uniqueActions;

	validActions.RemoveAll([payload](const UMounteaSelectableInventoryItemAction* actionData)
	{
		return actionData && actionData->IsAllowed(payload) != true && actionData->IsActionVisible(payload) != true;
	});
	
	validActions.Sort([](const UMounteaSelectableInventoryItemAction& A, const UMounteaSelectableInventoryItemAction& B)
	{
		if (!IsValid(&A)) return false;
		if (!IsValid(&B)) return true;
		return A.GetActionPriority() > B.GetActionPriority();
	});

	return validActions;
}

FGameplayTagContainer UMounteaInventoryStatics::GetItemCustomData(const FMounteaInventoryItem& Item)
{
	if (!Item.IsItemValid()) return {};
	return Item.GetCustomData();
}

TArray<FMounteaInventoryItem> UMounteaInventoryStatics::SortInventoryItems(const TArray<FMounteaInventoryItem>& Items, const TArray<FInventorySortCriteria>& SortingCriteria)
{
	if (Items.Num() < 1 || SortingCriteria.Num() == 0)
		return TArray<FMounteaInventoryItem>();
	
	if (Items.Num() == 1)
		return Items;

	TArray<FMounteaInventoryItem> returnValue = Items;
	enum class ESortKey : uint8 { Name, Value, Weight, Rarity, Unknown };
	
	auto getSortKey = [](const FString& Key) -> ESortKey
	{
		if (Key.Equals(TEXT("Name"), ESearchCase::IgnoreCase)) return ESortKey::Name;
		if (Key.Equals(TEXT("Value"), ESearchCase::IgnoreCase)) return ESortKey::Value;
		if (Key.Equals(TEXT("Weight"), ESearchCase::IgnoreCase)) return ESortKey::Weight;
		if (Key.Equals(TEXT("Rarity"), ESearchCase::IgnoreCase)) return ESortKey::Rarity;
		return ESortKey::Unknown;
	};
	
	TArray<FInventorySortCriteria> sortedCriteria = SortingCriteria;
	sortedCriteria.Sort([](const FInventorySortCriteria& A, const FInventorySortCriteria& B)
	{
		return A.SortPriority > B.SortPriority;
	});
	
	for (const FInventorySortCriteria& Criteria : sortedCriteria)
	{
		const ESortKey sortKey = getSortKey(Criteria.SortingKey);
		
		Algo::StableSort(returnValue, [sortKey](const FMounteaInventoryItem& A, const FMounteaInventoryItem& B)
		{
			switch (sortKey)
			{
				case ESortKey::Name:
				return GetInventoryItemName(A).ToString().Compare(GetInventoryItemName(B).ToString()) < 0;
				
				case ESortKey::Value:
					if (!A.Template || !B.Template) return false;
					return A.Template->BasePrice * A.GetQuantity() < B.Template->BasePrice * B.GetQuantity();
					
				case ESortKey::Weight:
					if (!A.Template || !B.Template) return false;
					return A.Template->Weight * A.GetQuantity() < B.Template->Weight * B.GetQuantity();
					
				case ESortKey::Rarity:
					{
						FInventoryRarity RarityA = GetInventoryRarity(A);
						FInventoryRarity RarityB = GetInventoryRarity(B);
						return RarityA.RarityPriority < RarityB.RarityPriority;
					}
				
				default:
					return false;
			}
		});
	}
	
	return returnValue;
}

TArray<FGuid> UMounteaInventoryStatics::GetInventoryItemGuids(const TArray<FMounteaInventoryItem>& Items, TArray<FString>& Errors)
{
	Errors.Reset();

	TArray<FGuid> returnValue;
	returnValue.Reserve(Items.Num());

	Algo::TransformIf(
		Items,
		returnValue,
		[&Errors, itemIndex = -1](const FMounteaInventoryItem& Item) mutable
		{
			++itemIndex;

			const FGuid itemGuid = Item.GetGuid();
			if (!itemGuid.IsValid())
			{
				Errors.Add(FString::Printf(TEXT("Item at index %d has invalid GUID."), itemIndex));
				return false;
			}

			if (!Item.IsItemValid())
			{
				Errors.Add(FString::Printf(TEXT("Item at index %d is invalid. GUID: %s."), itemIndex, *itemGuid.ToString()));
				return false;
			}

			return true;
		},
		[](const FMounteaInventoryItem& Item)
		{
			return Item.GetGuid();
		}
	);

	return returnValue;
}

FString UMounteaInventoryStatics::ItemTemplate_GetItemTemplateJson(UMounteaInventoryItemTemplate* ItemTemplate)
{
	if (!ItemTemplate)
		return TEXT("");
	
	ItemTemplate_CalculateItemTemplateJson(ItemTemplate);
	
	return ItemTemplate->GetJson();
}

bool UMounteaInventoryStatics::ItemTemplate_CalculateItemTemplateJson(UMounteaInventoryItemTemplate* ItemTemplate)
{
	auto CreateAssetLookup = [](const FSoftObjectPath& SoftPath) -> TSharedPtr<FJsonObject>
    {
        TSharedPtr<FJsonObject> lookupObject = MakeShared<FJsonObject>();
        if (SoftPath.IsValid())
        {
            lookupObject->SetStringField(TEXT("name"), SoftPath.GetAssetName());
            lookupObject->SetStringField(TEXT("path"), SoftPath.ToString());
        }
        else
        {
            lookupObject->SetStringField(TEXT("name"), TEXT(""));
            lookupObject->SetStringField(TEXT("path"), TEXT(""));
        }
        return lookupObject;
    };
    
    TSharedPtr<FJsonObject> rootObject = MakeShared<FJsonObject>();
    
    rootObject->SetStringField(TEXT("guid"), ItemTemplate->Guid.ToString());
    rootObject->SetStringField(TEXT("displayName"), ItemTemplate->DisplayName.ToString());
    rootObject->SetStringField(TEXT("category"), ItemTemplate->ItemCategory);
    rootObject->SetStringField(TEXT("subCategory"), ItemTemplate->ItemSubCategory);
    rootObject->SetStringField(TEXT("rarity"), ItemTemplate->ItemRarity);
    rootObject->SetNumberField(TEXT("flags"), ItemTemplate->ItemFlags);
    rootObject->SetNumberField(TEXT("maxQuantity"), ItemTemplate->MaxQuantity);
    rootObject->SetNumberField(TEXT("maxStackSize"),ItemTemplate->MaxStackSize);
    
    TArray<TSharedPtr<FJsonValue>> tagsArray;
    for (const FGameplayTag& Tag : ItemTemplate->Tags)
    {
        tagsArray.Add(MakeShared<FJsonValueString>(Tag.ToString()));
    }
    rootObject->SetArrayField(TEXT("tags"), tagsArray);
    
    rootObject->SetObjectField(TEXT("spawnActor"), CreateAssetLookup(ItemTemplate->SpawnActor.ToSoftObjectPath()));
    
    TSharedPtr<FJsonObject> descriptionObject = MakeShared<FJsonObject>();
    descriptionObject->SetStringField(TEXT("short"), ItemTemplate->ItemShortInfo.ToString());
    descriptionObject->SetStringField(TEXT("long"), ItemTemplate->ItemLongInfo.ToString());
    rootObject->SetObjectField(TEXT("description"), descriptionObject);
    
    TSharedPtr<FJsonObject> visualsObject = MakeShared<FJsonObject>();
    visualsObject->SetObjectField(TEXT("thumbnail"), CreateAssetLookup(ItemTemplate->ItemThumbnail.ToSoftObjectPath()));
    visualsObject->SetObjectField(TEXT("cover"), CreateAssetLookup(ItemTemplate->ItemCover.ToSoftObjectPath()));
    visualsObject->SetObjectField(TEXT("mesh"), CreateAssetLookup(ItemTemplate->ItemMesh ? FSoftObjectPath(ItemTemplate->ItemMesh->GetPathName()) : FSoftObjectPath()));
    rootObject->SetObjectField(TEXT("visuals"), visualsObject);
    
    TSharedPtr<FJsonObject> durabilityObject = MakeShared<FJsonObject>();
    durabilityObject->SetBoolField(TEXT("enabled"), ItemTemplate->bHasDurability);
    durabilityObject->SetNumberField(TEXT("max"), ItemTemplate->MaxDurability);
    durabilityObject->SetNumberField(TEXT("base"), ItemTemplate->BaseDurability);
    durabilityObject->SetNumberField(TEXT("penalization"), ItemTemplate->DurabilityPenalization);
    durabilityObject->SetNumberField(TEXT("priceCoefficient"), ItemTemplate->DurabilityToPriceCoefficient);
    rootObject->SetObjectField(TEXT("durability"), durabilityObject);
    
    TSharedPtr<FJsonObject> economyObject = MakeShared<FJsonObject>();
    economyObject->SetBoolField(TEXT("enabled"), ItemTemplate->bHasPrice);
    economyObject->SetNumberField(TEXT("basePrice"), ItemTemplate->BasePrice);
    economyObject->SetNumberField(TEXT("sellCoefficient"), ItemTemplate->SellPriceCoefficient);
    rootObject->SetObjectField(TEXT("economy"), economyObject);
    
    TSharedPtr<FJsonObject> weightObject = MakeShared<FJsonObject>();
    weightObject->SetBoolField(TEXT("enabled"), ItemTemplate->bHasWeight);
    weightObject->SetNumberField(TEXT("value"), ItemTemplate->Weight);
    rootObject->SetObjectField(TEXT("weight"), weightObject);
    
    TArray<TSharedPtr<FJsonValue>> attachmentSlotsArray;
    for (const FGameplayTag& Slot : ItemTemplate->AttachmentSlots)
    {
        attachmentSlotsArray.Add(MakeShared<FJsonValueString>(Slot.ToString()));
    }
    rootObject->SetArrayField(TEXT("attachmentSlots"), attachmentSlotsArray);
    
    TArray<TSharedPtr<FJsonValue>> specialAffectsArray;
    for (const TSoftClassPtr<UObject>& Affect : ItemTemplate->ItemSpecialAffects)
    {
        specialAffectsArray.Add(MakeShared<FJsonValueObject>(CreateAssetLookup(Affect.ToSoftObjectPath())));
    }
    rootObject->SetArrayField(TEXT("specialAffects"), specialAffectsArray);
    
    FString outputString;
    TSharedRef<TJsonWriter<>> jsonWriter = TJsonWriterFactory<>::Create(&outputString);
    if (FJsonSerializer::Serialize(rootObject.ToSharedRef(), jsonWriter))
    {
    	ItemTemplate->SetJson(outputString);
        return true;
    }
    
    return false;
}

FInventoryNotificationData UMounteaInventoryStatics::CreateNotificationData(
	const FString& Type,
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& SourceInventory,
	const FGuid& ItemGuid,
	const int32 QuantityDelta
)
{
	const UMounteaAdvancedInventorySettingsConfig* Config = GetDefault<UMounteaAdvancedInventorySettings>()->AdvancedInventorySettingsConfig.LoadSynchronous();
	if (!Config) return FInventoryNotificationData();

	const FInventoryNotificationConfig* NotifConfig = Config->NotificationConfigs.Find(Type);
	if (!NotifConfig) return FInventoryNotificationData();

	auto inventoryItem = SourceInventory->Execute_FindItem(SourceInventory.GetObject(), FInventoryItemSearchParams(ItemGuid));
	/* if (!inventoryItem.IsItemValid()) return FInventoryNotificationData();*/ // TODO: How to process failed Item?

	FText notificationText = NotifConfig->MessageTemplate;
	notificationText = UMounteaInventorySystemStatics::ReplaceRegexInText(TEXT("${quantity}"), FText::AsNumber(FMath::Abs(QuantityDelta)), notificationText);
	notificationText = UMounteaInventorySystemStatics::ReplaceRegexInText(TEXT("${itemName}"), inventoryItem.GetItemName(), notificationText);

	
	return FInventoryNotificationData(
		Type,
		NotifConfig->NotificationCategory,
		NotifConfig->MessageTitle,
		notificationText,
		ItemGuid,
		SourceInventory,
		FMath::Abs(QuantityDelta),
		NotifConfig->DefaultDuration,
		*NotifConfig,
		nullptr
	);
}
