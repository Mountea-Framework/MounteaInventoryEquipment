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


#include "Components/MounteaInventoryUIComponent.h"

#include "Definitions/MounteaInventoryJsonKeys.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaItemActionContextStatics.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Engine/LocalPlayer.h"
#include "UObject/StrongObjectPtr.h"

#include "Definitions/MounteaInventoryBaseCommands.h"

#include "Helpers/MounteaCategoryWidgetEventHelpers.h"
#include "Helpers/MounteaCustomItemsMapHelpers.h"
#include "Helpers/MounteaItemWidgetEventHelpers.h"
#include "Helpers/MounteaJsonObject.h"

#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Interfaces/UserInterface/MounteaAdvancedInventorySharedHUDInterface.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Interfaces/Widgets/Inventory/MounteaAdvancedInventoryWidgetInterface.h"
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationContainerWidgetInterface.h"
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationWidgetInterface.h"

#include "Logs/MounteaAdvancedInventoryLog.h"

#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventoryUIConfig.h"

#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"
#include "Subsystems/MounteaAdvancedInventoryUISubsystem.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"

class UMounteaAdvancedInventorySettings;

UMounteaInventoryUIComponent::UMounteaInventoryUIComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	UMounteaInventoryUIComponent::SetComponentTickEnabled(false);
	
	bAutoActivate = true;
	
	SetIsReplicatedByDefault(false);
	SetActiveFlag(true);

	ComponentTags.Append( { TEXT("Mountea"), TEXT("Inventory"), TEXT("UI") } );
}

void UMounteaInventoryUIComponent::BeginPlay()
{
	Super::BeginPlay();

	this->bEndingPlay = false;

	if (GetOwner() && 
		(GetOwnerRole() == ROLE_Authority || GetOwnerRole() == ROLE_AutonomousProxy) && 
		UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
	{
		UIConfig = GetDefault<UMounteaAdvancedInventorySettings>()->AdvancedInventoryUISettingsConfig.LoadSynchronous();
		Execute_EmptyItemActionsQueue(this); // Do NOT receive any queue items
		{
			auto inventoryComponent = GetOwner()->FindComponentByInterface(UMounteaAdvancedInventoryInterface::StaticClass());
			if (!IsValid(inventoryComponent))
				LOG_ERROR(TEXT("[MAI-UIM-001] [MounteaInventoryUIComponent] Cannot find 'Inventory' component in Parent! UI will NOT work!"))
			else
			{
				Execute_SetParentInventory(this, inventoryComponent);
				ensureMsgf(ParentInventory.GetObject() != nullptr, TEXT("[MounteaInventoryUIComponent] Failed to update 'ParentInventory'"));

				ParentInventory->GetOnNotificationProcessedEventHandle().AddUniqueDynamic(this, &UMounteaInventoryUIComponent::ForwardInventoryNotificationToSubsystem);
			
				ParentInventory->GetOnItemAddedEventHandle().AddUniqueDynamic(this, &UMounteaInventoryUIComponent::ProcessItemAdded);
				ParentInventory->GetOnItemRemovedEventHandle().AddUniqueDynamic(this, &UMounteaInventoryUIComponent::ProcessItemRemoved);

				ParentInventory->GetOnItemDurabilityChangedEventHandle().AddUniqueDynamic(this, &UMounteaInventoryUIComponent::ProcessItemDurabilityChanged);
				ParentInventory->GetOnItemQuantityChangedEventHandle().AddUniqueDynamic(this, &UMounteaInventoryUIComponent::ProcessItemQuantityChanged);
			}
		
			const auto inventoryUISubsystem = UMounteaInventoryUIStatics::GetInventoryUISubsystem(
				UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), 3));
			if (!inventoryUISubsystem)
				LOG_ERROR(TEXT("[MAI-UIM-002] [MounteaInventoryUIComponent] Cannot find 'Inventory UI Subsystem'. UI will NOT work!"))
			else
				inventoryUISubsystem->RegisterInventoryUIManager(this);
		}
	}
}

void UMounteaInventoryUIComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	this->bEndingPlay = true;
	this->EmptyItemActionsQueue_Implementation();
	
	switch (EndPlayReason)
	{		
		case EEndPlayReason::EndPlayInEditor:
			break;
		case EEndPlayReason::RemovedFromWorld:
		case EEndPlayReason::Destroyed:
		case EEndPlayReason::LevelTransition:
		case EEndPlayReason::Quit:
			{
				if (GetOwner() && 
					(GetOwnerRole() == ROLE_Authority || GetOwnerRole() == ROLE_AutonomousProxy) && 
					UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
				{
					const auto inventoryUISubsystem = UMounteaInventoryUIStatics::GetInventoryUISubsystem(
						UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), 3));
					if (!inventoryUISubsystem)
						LOG_ERROR(TEXT("[MAI-UIM-003] [MounteaInventoryUIComponent] Cannot find 'Inventory UI Subsystem'. UI will UNREGISTER properly!"))
					else
						inventoryUISubsystem->UnregisterInventoryUIManager(this);
				}
			}
			break;
	}
	
	Super::EndPlay(EndPlayReason);
}

TScriptInterface<IMounteaAdvancedInventoryInterface> UMounteaInventoryUIComponent::GetParentInventory_Implementation() const
{
	return ParentInventory;
}

void UMounteaInventoryUIComponent::SetParentInventory_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory)
{
	if (ParentInventory != NewParentInventory) 
		ParentInventory = NewParentInventory;
}

UMounteaAdvancedInventorySharedHUDSubsystem* UMounteaInventoryUIComponent::GetSharedHUDSubsystem() const
{
	AActor* ownerActor = GetOwner();
	if (!IsValid(ownerActor))
		return nullptr;

	const APlayerController* playerController = UMounteaInventoryUIStatics::FindPlayerController(ownerActor, 3);
	if (!IsValid(playerController))
		return nullptr;

	const ULocalPlayer* localPlayer = playerController->GetLocalPlayer();
	return IsValid(localPlayer) ? localPlayer->GetSubsystem<UMounteaAdvancedInventorySharedHUDSubsystem>() : nullptr;
}

bool UMounteaInventoryUIComponent::CreateInventoryWidget_Implementation()
{
	UMounteaAdvancedInventoryUIConfig* inventoryUIConfig = UMounteaInventoryUIStatics::GetInventoryUISettingsConfig();
	if (!inventoryUIConfig)
	{
		LOG_ERROR(TEXT("[MAI-UIM-004] [CreateInventoryWidget] Unable to load Inventory Config!"))
		return false;
	}

	auto widgetClass = inventoryUIConfig->InventoryWidgetClass.LoadSynchronous();
	if (!IsValid(widgetClass))
	{
		LOG_ERROR(TEXT("[MAI-UIM-005] [CreateInventoryWidget] Unable to load Inventory UI Class from Config!"))
		return false;
	}
	if (!widgetClass->ImplementsInterface(UMounteaAdvancedInventoryWidgetInterface::StaticClass()))
	{
		LOG_ERROR(TEXT("[MAI-UIM-006] [CreateInventoryWidget] Inventory UI Class must implement `MounteaAdvancedInventoryWidgetInterface`!"))
		return false;
	}

	FString Message = TEXT("");
	bool bSuccess = true;
	
	int seachDepth = 0;
	APlayerController* playerController = UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), seachDepth);
	if (!playerController || !playerController->IsLocalController())
	{
		Message = !playerController ? TEXT("Invalid Player Controller!") : TEXT("UI can be shown only to Local Players!");
		bSuccess = false;
	}
	if (!bSuccess)
	{
		LOG_ERROR(TEXT("[MAI-UIM-007] [CreateInventoryWidget] Failed to find Player Controller. Message:\n%s"), *Message)
		return false;
	}

	if (!playerController->IsLocalController())
	{
		LOG_WARNING(TEXT("[MAI-UIM-008] [CreateInventoryWidget] UI Can be created for Local Players only!"))
		return false;
	}

	auto newWidget = CreateWidget<UUserWidget>(playerController, widgetClass);
	if (!newWidget)
	{
		LOG_ERROR(TEXT("[MAI-UIM-009] [CreateInventoryWidget] Failed to create Inventory Widget!"))
		return false;
	}
	if (!newWidget->Implements<UMounteaAdvancedInventoryWidgetInterface>())
	{
		LOG_ERROR(TEXT("[MAI-UIM-010] [CreateInventoryWidget] Inventory UI must implement `MounteaAdvancedInventoryWidgetInterface`!"))
		return false;
	}

	UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(newWidget, UMounteaInventoryUIStatics::GetThemeConfig(inventoryUIConfig));

	InventoryWidget = newWidget;
	
	TScriptInterface<IMounteaAdvancedInventoryWidgetInterface> inventoryWidget = InventoryWidget;
	ensure(inventoryWidget.GetObject() != nullptr);

	const auto sharedHUDSubsystem = GetSharedHUDSubsystem();
	if (!IsValid(sharedHUDSubsystem) || !IsValid(IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperWidget(sharedHUDSubsystem)))
	{
		LOG_WARNING(TEXT("[MAI-UIM-011] [MounteaInventoryUIComponent] Cannot find 'Shared HUD Subsystem'. UI might not work properly"))
		if (InventoryWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
			IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(InventoryWidget, InventoryUICommands::General::Create, nullptr);
	}
	else
		IMounteaAdvancedInventorySharedHUDInterface::Execute_ExecuteWidgetCommand(sharedHUDSubsystem, InventoryUICommands::General::Create, InventoryWidget);

	OnUIScreenOpened.Broadcast();

	return true;
}

void UMounteaInventoryUIComponent::RemoveInventoryWidget_Implementation()
{
	if (!IsValid(this->InventoryWidget))
		return;

	this->ActiveItemWidget = nullptr;

	if (this->InventoryWidget->WidgetTree && (!this->CategoryWidgetSelectedRegistry.IsEmpty() || !this->ItemWidgetSelectedRegistry.IsEmpty()))
	{
		this->InventoryWidget->WidgetTree->ForEachWidgetAndDescendants([this](UWidget* Widget)
		{
			this->CategoryWidgetSelectedRegistry.Remove(Widget);
			this->ItemWidgetSelectedRegistry.Remove(Widget);
		});
	}
	
	const auto sharedHUDSubsystem = GetSharedHUDSubsystem();
	if (!IsValid(sharedHUDSubsystem) || !IsValid(IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperWidget(sharedHUDSubsystem)))
	{
		LOG_WARNING(TEXT("[MAI-UIM-012] [MounteaInventoryUIComponent] Cannot find 'Shared HUD Subsystem'. UI might not work properly"))
		InventoryWidget->RemoveFromParent();
		InventoryWidget = nullptr;
	}	
	else
	{
		IMounteaAdvancedInventorySharedHUDInterface::Execute_ExecuteWidgetCommand(sharedHUDSubsystem, InventoryUICommands::Inventory::Close, InventoryWidget);
		InventoryWidget = nullptr;
	}

	OnUIScreenClosed.Broadcast();
}

bool UMounteaInventoryUIComponent::SetInventoryWidget_Implementation(UUserWidget* NewInventoryWidget)
{
	if (InventoryWidget == NewInventoryWidget)
		return false;
	
	InventoryWidget = NewInventoryWidget;
	return true;
}

void UMounteaInventoryUIComponent::SetActiveItemWidget_Implementation(UWidget* NewActiveItemWidget)
{
	if (ActiveItemWidget != NewActiveItemWidget)
		ActiveItemWidget = NewActiveItemWidget;
	
	if (UIConfig && UIConfig->bAllowAutoFocus && ActiveItemWidget)
		ActiveItemWidget->SetFocus();
}

void UMounteaInventoryUIComponent::ProcessItemAdded_Implementation(const FMounteaInventoryItem& AddedItem)
{
	if (!IsValid(InventoryWidget))
	{
		LOG_WARNING(TEXT("[MAI-UIM-013] [ProcessItemAdded] Invalid Inventory UI!")) return;
	}

	if (InventoryWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
	{
		UMounteaJsonObject* newPayload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(this, FMounteaInventoryItemChangePayloadJson::Definition);
		if (IsValid(newPayload))
		{
			UMounteaJsonObject* chainedObject = nullptr;
			newPayload->SetGuidField(FMounteaInventoryItemChangePayloadJson::ItemGuid, AddedItem.Guid, chainedObject);
		}
		else
		{
			LOG_WARNING(TEXT("[MAI-UIM-014] [ProcessItemAdded] Failed to create InventoryItemChangePayload — check Global Config JSON definitions."))
			return;
		}

		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(InventoryWidget, InventoryUICommands::Items::Added, newPayload);
	}
}

void UMounteaInventoryUIComponent::ProcessItemModified_Implementation(const FMounteaInventoryItem& ModifiedItem)
{
	if (!IsValid(InventoryWidget))
	{
		LOG_WARNING(TEXT("[MAI-UIM-015] [ProcessItemModified] Invalid Inventory UI!"))
		return;
	}

	if (InventoryWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
	{
		UMounteaJsonObject* newPayload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(this, FMounteaInventoryItemQuantityChangePayloadJson::Definition);
		if (IsValid(newPayload))
		{
			UMounteaJsonObject* chainedObject = nullptr;
			newPayload->SetGuidField(FMounteaInventoryItemQuantityChangePayloadJson::ItemGuid, ModifiedItem.Guid, chainedObject);
			newPayload->SetIntField(FMounteaInventoryItemQuantityChangePayloadJson::Quantity, ModifiedItem.Quantity, chainedObject);
		}
		else
		{
			LOG_WARNING(TEXT("[MAI-UIM-016] [ProcessItemModified] Failed to create InventoryItemQuantityChangePayload — check Global Config JSON definitions."))
			return;
		}
		
			IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(InventoryWidget, InventoryUICommands::Items::Modified, newPayload);
	}
}

void UMounteaInventoryUIComponent::ProcessItemRemoved_Implementation(const FMounteaInventoryItem& RemovedItem)
{
	if (!IsValid(InventoryWidget))
	{
		LOG_WARNING(TEXT("[MAI-UIM-017] [ProcessItemRemoved] Invalid Inventory UI!")) 
		return;
	}

	if (InventoryWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
	{
		UMounteaJsonObject* newPayload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(this, FMounteaInventoryItemChangePayloadJson::Definition);
		if (IsValid(newPayload))
		{
			UMounteaJsonObject* chainedObject = nullptr;
			newPayload->SetGuidField(FMounteaInventoryItemChangePayloadJson::ItemGuid, RemovedItem.Guid, chainedObject);
		}
		else
		{
			LOG_WARNING(TEXT("[MAI-UIM-018] [ProcessItemRemoved] Failed to create InventoryItemChangePayload — check Global Config JSON definitions."))
			return;
		}

		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(InventoryWidget, InventoryUICommands::Items::Removed, newPayload);
	}
}

void UMounteaInventoryUIComponent::CategorySelected_Implementation(const FString& SelectedCategoryId)
{
	if (this->ActiveCategoryId.Equals(SelectedCategoryId, ESearchCase::IgnoreCase))
		return;

	this->ActiveCategoryId = SelectedCategoryId;
	this->ActiveItemGuid = FGuid();
	this->ActiveItemWidget = nullptr;

	FMounteaCategoryWidgetEventHelpers::SendCategorySelectedCommand(this->InventoryWidget, SelectedCategoryId);
	this->OnCategorySelected.Broadcast(SelectedCategoryId);
}

bool UMounteaInventoryUIComponent::BindCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FMounteaCategoryWidgetSelectedBinding& Binding)
{
	return FMounteaCategoryWidgetEventHelpers::BindCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, Binding);
}

bool UMounteaInventoryUIComponent::UnbindCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FMounteaCategoryWidgetSelectedBinding& Binding)
{
	return FMounteaCategoryWidgetEventHelpers::UnbindCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, Binding);
}

bool UMounteaInventoryUIComponent::TriggerCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FString& CategoryId)
{
	const bool bDelivered = FMounteaCategoryWidgetEventHelpers::TriggerCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, CategoryId);
	Execute_CategorySelected(this, CategoryId);
	return bDelivered;
}

bool UMounteaInventoryUIComponent::BindItemWidgetSelected_Implementation(UObject* ItemWidget, const FMounteaItemWidgetSelectedBinding& Binding)
{
	return FMounteaItemWidgetEventHelpers::BindItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, Binding);
}

bool UMounteaInventoryUIComponent::UnbindItemWidgetSelected_Implementation(UObject* ItemWidget, const FMounteaItemWidgetSelectedBinding& Binding)
{
	return FMounteaItemWidgetEventHelpers::UnbindItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, Binding);
}

bool UMounteaInventoryUIComponent::TriggerItemWidgetSelected_Implementation(UObject* ItemWidget, const FGuid& ItemId)
{
	const bool bDelivered = FMounteaItemWidgetEventHelpers::TriggerItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, ItemId);
	Execute_SetActiveItemWidget(this, Cast<UWidget>(ItemWidget));
	Execute_ItemSelected(this, ItemId);
	return bDelivered;
}

void UMounteaInventoryUIComponent::ItemSelected_Implementation(const FGuid& SelectedItem)
{
	if (ActiveItemGuid == SelectedItem) return;
	ActiveItemGuid = SelectedItem;
	
	if (IsValid(InventoryWidget) && InventoryWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
	{
		TScriptInterface<IMounteaInventoryGenericWidgetInterface> genericWidget = InventoryWidget;
		genericWidget->Execute_ProcessInventoryWidgetCommand(InventoryWidget, InventoryUICommands::Items::Selected, nullptr);
	}

	OnItemSelected.Broadcast(SelectedItem);
}

void UMounteaInventoryUIComponent::AddCustomItemToMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	FMounteaCustomItemsMapHelpers::AddCustomItem(CustomItemsMap, ItemTag, ItemId);
}

void UMounteaInventoryUIComponent::AppendCustomItemsMap_Implementation(const TMap<FGameplayTag, FInventoryUICustomData>& OtherItems)
{
	FMounteaCustomItemsMapHelpers::AppendCustomItems(CustomItemsMap, OtherItems);
}

void UMounteaInventoryUIComponent::ClearCustomItemsMap_Implementation()
{
	FMounteaCustomItemsMapHelpers::ClearCustomItems(CustomItemsMap);
}

void UMounteaInventoryUIComponent::ProcessItemDurabilityChanged(const FMounteaInventoryItem& Item, const float OldDurability, const float NewDurability)
{
	Execute_ProcessItemModified(this, Item);
}

void UMounteaInventoryUIComponent::ForwardInventoryNotificationToSubsystem(const FInventoryNotificationData& NotificationData)
{
	const auto sharedHUDSubsystem = GetSharedHUDSubsystem();
	if (!IsValid(sharedHUDSubsystem) || !IsValid(IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperWidget(sharedHUDSubsystem)))
	{
		LOG_WARNING(TEXT("[MAI-UIM-019] [MounteaInventoryUIComponent] Cannot find 'Shared HUD Subsystem'. Notification cannot be displayed."))
		return;
	}

	IMounteaAdvancedInventorySharedHUDInterface::Execute_CreateInventoryNotification(sharedHUDSubsystem, NotificationData);
}

void UMounteaInventoryUIComponent::ProcessItemQuantityChanged(const FMounteaInventoryItem& Item, const int32 OldQuantity, const int32 NewQuantity)
{
	Execute_ProcessItemModified(this, Item);
}

bool UMounteaInventoryUIComponent::RemoveCustomItemFromMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	return FMounteaCustomItemsMapHelpers::RemoveCustomItem(CustomItemsMap, ItemTag, ItemId);
}

bool UMounteaInventoryUIComponent::IsItemStoredInCustomMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	return FMounteaCustomItemsMapHelpers::IsItemStored(CustomItemsMap, ItemTag, ItemId);
}

bool UMounteaInventoryUIComponent::EnqueueItemAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload)
{
	if (this->bEndingPlay || this->bClearingActionsQueue || !IsValid(ItemAction) ||
		ItemAction->IsTemplate() || !ItemAction->IsExecutingInvocation())
		return false;

	FActionQueueEntry entry;
	entry.Action = ItemAction;
	entry.Payload = Payload;
	entry.CreationTime = FDateTime::Now();

	this->ActionsQueue.Enqueue(MoveTemp(entry));
	ItemAction->MarkInvocationPending();

	return true;
}

void UMounteaInventoryUIComponent::CompleteQueuedAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction, UObject* Payload)
{
	if (!IsValid(ItemAction) || ItemAction->IsTemplate() || !ItemAction->IsPendingInvocation())
		return;

	const int32 entryIndex = this->ActionsQueue.Pending.IndexOfByPredicate([ItemAction](const FActionQueueEntry& Entry)
	{
		return Entry.Action == ItemAction;
	});

	if (entryIndex == INDEX_NONE)
		return;

	const TStrongObjectPtr<UMounteaInventoryUIComponent> managerGuard(this);
	const TStrongObjectPtr<UMounteaSelectableInventoryItemAction> actionGuard(ItemAction);
	const TStrongObjectPtr<UObject> queuedPayloadGuard(this->ActionsQueue.Pending[entryIndex].Payload.Get());
	const TStrongObjectPtr<UObject> payloadGuard(Payload);
	this->ActionsQueue.Pending.RemoveAt(entryIndex);

	ItemAction->CompleteQueuedInvocation(Payload);
	ItemAction->FinishInvocation(false);
}

void UMounteaInventoryUIComponent::CancelQueuedAction_Implementation(UMounteaSelectableInventoryItemAction* ItemAction)
{
	if (!IsValid(ItemAction) || ItemAction->IsTemplate() || !ItemAction->IsPendingInvocation())
		return;

	const int32 entryIndex = this->ActionsQueue.Pending.IndexOfByPredicate([ItemAction](const FActionQueueEntry& Entry)
	{
		return Entry.Action == ItemAction;
	});

	if (entryIndex == INDEX_NONE)
		return;

	const TStrongObjectPtr<UMounteaInventoryUIComponent> managerGuard(this);
	const TStrongObjectPtr<UMounteaSelectableInventoryItemAction> actionGuard(ItemAction);
	const TStrongObjectPtr<UObject> payloadGuard(this->ActionsQueue.Pending[entryIndex].Payload.Get());
	this->ActionsQueue.Pending.RemoveAt(entryIndex);

	ItemAction->FinishInvocation(true);
}

void UMounteaInventoryUIComponent::EmptyItemActionsQueue_Implementation()
{
	if (this->bClearingActionsQueue)
		return;

	const TStrongObjectPtr<UMounteaInventoryUIComponent> managerGuard(this);
	TGuardValue<bool> clearingGuard(this->bClearingActionsQueue, true);
	const TArray<FActionQueueEntry> pendingEntries = MoveTemp(this->ActionsQueue.Pending);
	TArray<TStrongObjectPtr<UObject>> pendingGuards;
	pendingGuards.Reserve(pendingEntries.Num() * 2);

	for (const FActionQueueEntry& entry : pendingEntries)
	{
		pendingGuards.Emplace(entry.Action.Get());
		pendingGuards.Emplace(entry.Payload.Get());
	}

	for (const FActionQueueEntry& entry : pendingEntries)
	{
		if (IsValid(entry.Action) && entry.Action->IsPendingInvocation())
			entry.Action->FinishInvocation(true);
	}
}

TArray<UMounteaSelectableInventoryItemAction*> UMounteaInventoryUIComponent::GetItemActionsQueue_Implementation() const
{
	TArray<UMounteaSelectableInventoryItemAction*> result;
	result.Reserve(this->ActionsQueue.Pending.Num());

	for (const FActionQueueEntry& entry : this->ActionsQueue.Pending)
	{
		if (IsValid(entry.Action) && entry.Action->IsPendingInvocation())
			result.Add(entry.Action.Get());
	}

	return result;
}

UMounteaJsonObject* UMounteaInventoryUIComponent::BuildItemActionPayload_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	TScriptInterface<IMounteaAdvancedInventoryInterface> inventory;
	FMounteaInventoryItem item;

	if (!UMounteaItemActionContextStatics::ResolveItemFromPayload(Subject, inventory, item))
		return nullptr;

	return UMounteaInventoryStatics::CreateItemActionPayload(inventory.GetObject(), item.GetGuid());
}

bool UMounteaInventoryUIComponent::IsItemActionValid_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const
{
	TScriptInterface<IMounteaAdvancedInventoryInterface> inventory;
	FMounteaInventoryItem item;
	return IsValid(ConfiguredAction) && ConfiguredAction->IsConfiguredAction() && UMounteaItemActionContextStatics::ResolveItemFromPayload(Subject, inventory, item);
}

bool UMounteaInventoryUIComponent::IsItemActionEnabled_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const
{
	TScriptInterface<IMounteaAdvancedInventoryInterface> inventory;
	FMounteaInventoryItem item;

	if (!IsValid(ConfiguredAction) || !ConfiguredAction->IsConfiguredAction() || !UMounteaItemActionContextStatics::ResolveItemFromPayload(Subject, inventory, item))
		return false;

	if (item.GetCustomData().HasAny(ConfiguredAction->GetItemActionBlockingTags()))
		return false;

	const auto* payload = UMounteaInventoryStatics::CreateItemActionPayload(inventory.GetObject(), item.GetGuid());
	return IsValid(payload) && ConfiguredAction->IsAllowed(payload);
}

UUserWidget* UMounteaInventoryUIComponent::GetItemActionScreen_Implementation() const
{
	return IMounteaAdvancedInventoryUIManagerInterface::Execute_GetInventoryWidget(this);
}
