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


#include "Components/MounteaCraftingParticipantUIComponent.h"

#include "Definitions/MounteaInventoryJsonKeys.h"
#include "Blueprint/WidgetTree.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Helpers/MounteaJsonObject.h"

#include "Blueprint/UserWidget.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Engine/LocalPlayer.h"
#include "Helpers/MounteaCategoryWidgetEventHelpers.h"
#include "Helpers/MounteaCustomItemsMapHelpers.h"
#include "Helpers/MounteaItemWidgetEventHelpers.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"
#include "Interfaces/UserInterface/MounteaAdvancedInventorySharedHUDInterface.h"
#include "Interfaces/Widgets/Crafting/MounteaAdvancedInventoryCraftingWidgetInterface.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Settings/MounteaAdvancedCraftingUIConfig.h"
#include "Statics/MounteaInventorySystemStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"
#include "Subsystems/MounteaAdvancedCraftingUISubsystem.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Statics/MounteaCraftingUIStatics.h"


UMounteaCraftingParticipantUIComponent::UMounteaCraftingParticipantUIComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	UMounteaCraftingParticipantUIComponent::SetComponentTickEnabled(false);
	
	bAutoActivate = true;
	
	SetIsReplicatedByDefault(false);
	SetActiveFlag(true);

	ComponentTags.Append( { TEXT("Mountea"), TEXT("Crafting"), TEXT("UI") } );
}

void UMounteaCraftingParticipantUIComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner() &&
		(GetOwnerRole() == ROLE_Authority || GetOwnerRole() == ROLE_AutonomousProxy) &&
		UMounteaInventorySystemStatics::CanExecuteCosmeticEvents(GetWorld()))
	{
		const auto craftingParticipant = GetOwner()->FindComponentByInterface(UMounteaAdvancedCraftingParticipantInterface::StaticClass());
		if (!IsValid(craftingParticipant))
		{
			LOG_ERROR(TEXT("[MAI-CRF-002] [Crafting UI] Unable to find Crafting Participant for Actor %s, component disabled"), *(GetOwner() ? GetOwner()->GetName() : TEXT("'no owner'")))
			return;
		}
		Execute_SetCraftingParticipant(this, craftingParticipant);
		
		APlayerController* playerController = UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), 3);
		if (!IsValid(playerController))
		{
			LOG_ERROR(TEXT("[MAI-CRF-003] [MounteaCraftingParticipantUIComponent] Cannot find valid Player Controller. Crafting UI Subsystem registration failed!"))
			return;
		}

		const ULocalPlayer* localPlayer = playerController->GetLocalPlayer();
		UMounteaAdvancedCraftingUISubsystem* craftingUISubsystem = IsValid(localPlayer)
			? localPlayer->GetSubsystem<UMounteaAdvancedCraftingUISubsystem>()
			: nullptr;
		if (!IsValid(craftingUISubsystem))
		{
			LOG_ERROR(TEXT("[MAI-CRF-004] [MounteaCraftingParticipantUIComponent] Cannot find 'Crafting UI Subsystem'. UI might not work properly!"))
			return;
		}	

		craftingUISubsystem->RegisterCraftingUIManager(this);
	}
}

void UMounteaCraftingParticipantUIComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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
				APlayerController* playerController = UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), 3);
				if (!IsValid(playerController))
				{
					LOG_ERROR(TEXT("[MAI-CRF-005] [MounteaCraftingParticipantUIComponent] Cannot find valid Player Controller. Crafting UI Subsystem unregistration failed!"))
					break;
				}

				const ULocalPlayer* localPlayer = playerController->GetLocalPlayer();
				UMounteaAdvancedCraftingUISubsystem* craftingUISubsystem = IsValid(localPlayer)
					? localPlayer->GetSubsystem<UMounteaAdvancedCraftingUISubsystem>()
					: nullptr;
				if (!IsValid(craftingUISubsystem))
				{
					LOG_ERROR(TEXT("[MAI-CRF-006] [MounteaCraftingParticipantUIComponent] Cannot find 'Crafting UI Subsystem'. UI will UNREGISTER improperly!"))
					break;
				}

				craftingUISubsystem->UnregisterCraftingUIManager(this);
			}
			break;
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool UMounteaCraftingParticipantUIComponent::CreateCraftingWidget_Implementation()
{
	if (IsValid(CraftingWidget))
	{
		LOG_INFO(TEXT("[MAI-CRF-007] [CreateCraftingWidget] Crafting Widget already exists. Early return."))
		return true;
	}
	
	UMounteaAdvancedCraftingUIConfig* craftingUIConfig = UMounteaCraftingUIStatics::GetCraftingUISettingsConfig();
	if (!craftingUIConfig)
	{
		LOG_ERROR(TEXT("[MAI-CRF-008] [CreateCraftingWidget] Unable to load Crafting Config!"))
		return false;
	}

	auto widgetClass = craftingUIConfig->CraftingUserInterfaceClass.LoadSynchronous();
	if (!IsValid(widgetClass))
	{
		LOG_ERROR(TEXT("[MAI-CRF-009] [CreateCraftingWidget] Unable to load Crafting UI Class from Config!"))
		return false;
	}
	if (!widgetClass->ImplementsInterface(UMounteaAdvancedInventoryCraftingWidgetInterface::StaticClass()))
	{
		LOG_ERROR(TEXT("[MAI-CRF-010] [CreateCraftingWidget] Crafting UI Class must implement `MounteaAdvancedInventoryCraftingWidgetInterface`!"))
		return false;
	}

	FString message = TEXT("");
	bool bSuccess = true;

	int seachDepth = 0;
	APlayerController* playerController = UMounteaInventoryUIStatics::FindPlayerController(GetOwner(), seachDepth);
	if (!playerController || !playerController->IsLocalController())
	{
		message = !playerController ? TEXT("Invalid Player Controller!") : TEXT("UI can be shown only to Local Players!");
		bSuccess = false;
	}
	if (!bSuccess)
	{
		LOG_ERROR(TEXT("[MAI-CRF-011] [CreateCraftingWidget] Failed to find Player Controller. Message:\n%s"), *message)
		return false;
	}

	if (!playerController->IsLocalController())
	{
		LOG_WARNING(TEXT("[MAI-CRF-012] [CreateCraftingWidget] UI can be created for Local Players only!"))
		return false;
	}

	auto newWidget = CreateWidget<UUserWidget>(playerController, widgetClass);
	if (!newWidget)
	{
		LOG_ERROR(TEXT("[MAI-CRF-013] [CreateCraftingWidget] Failed to create Crafting Widget!"))
		return false;
	}
	if (!newWidget->Implements<UMounteaAdvancedInventoryCraftingWidgetInterface>())
	{
		LOG_ERROR(TEXT("[MAI-CRF-014] [CreateCraftingWidget] Crafting UI must implement `MounteaAdvancedInventoryCraftingWidgetInterface`!"))
		return false;
	}

	UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(newWidget, UMounteaInventoryUIStatics::GetThemeConfig(craftingUIConfig));

	this->AssignCraftingWidget(newWidget);

	TScriptInterface<IMounteaAdvancedInventoryCraftingWidgetInterface> craftingWidget = CraftingWidget;
	ensure(craftingWidget.GetObject() != nullptr);

	const auto sharedHUDSubsystem = GetSharedHUDSubsystem();
	if (!IsValid(sharedHUDSubsystem) || !IsValid(IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperWidget(sharedHUDSubsystem)))
	{
		LOG_WARNING(TEXT("[MAI-CRF-015] [MounteaCraftingParticipantUIComponent] Cannot find 'Shared HUD Subsystem'. UI might not work properly"))
		if (CraftingWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
			IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(CraftingWidget, InventoryUICommands::General::Create, nullptr);
	}
	else
		IMounteaAdvancedInventorySharedHUDInterface::Execute_ExecuteWidgetCommand(sharedHUDSubsystem, InventoryUICommands::General::Create, CraftingWidget);

	OnUIScreenOpened.Broadcast();

	return true;
}

void UMounteaCraftingParticipantUIComponent::AssignCraftingWidget(UUserWidget* NewWidget)
{
	auto* previous = IsValid(this->CraftingWidget) ? this->CraftingWidget.Get() : this->PendingBindingOwner.Get();
	this->PendingBindingOwner.Reset();

	// Preserve the mounted screen's listeners if creation fails and the caller restores it.
	if (!NewWidget && previous && previous->GetParent())
		this->PendingBindingOwner = previous;
	else if (previous != NewWidget)
		this->ReleaseCraftingWidgetBindings(previous);

	this->CraftingWidget = NewWidget;
}

void UMounteaCraftingParticipantUIComponent::ReleaseCraftingWidgetBindings(UUserWidget* Screen)
{
	if (!IsValid(Screen) || !Screen->WidgetTree)
		return;

	if (this->CategoryWidgetSelectedRegistry.IsEmpty() && this->ItemWidgetSelectedRegistry.IsEmpty())
		return;

	Screen->WidgetTree->ForEachWidgetAndDescendants([this](UWidget* Widget)
	{
		this->CategoryWidgetSelectedRegistry.Remove(Widget);
		this->ItemWidgetSelectedRegistry.Remove(Widget);
	});
}

void UMounteaCraftingParticipantUIComponent::RemoveCraftingWidget_Implementation()
{
	if (!IsValid(this->CraftingWidget))
		return;

	this->ReleaseCraftingWidgetBindings(this->CraftingWidget);

	const auto sharedHUDSubsystem = GetSharedHUDSubsystem();
	if (!IsValid(sharedHUDSubsystem) || !IsValid(IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperWidget(sharedHUDSubsystem)))
	{
		LOG_WARNING(TEXT("[MAI-CRF-016] [MounteaCraftingParticipantUIComponent] Cannot find 'Shared HUD Subsystem'. UI might not work properly"))
		CraftingWidget->RemoveFromParent();
		CraftingWidget = nullptr;
	}
	else
	{
		IMounteaAdvancedInventorySharedHUDInterface::Execute_ExecuteWidgetCommand(sharedHUDSubsystem, InventoryUICommands::Crafting::Close, CraftingWidget);
		CraftingWidget = nullptr;
	}

	OnUIScreenClosed.Broadcast();
}

bool UMounteaCraftingParticipantUIComponent::SetCraftingWidget_Implementation(UUserWidget* NewCraftingWidget)
{
	if (this->CraftingWidget == NewCraftingWidget)
		return false;

	this->AssignCraftingWidget(NewCraftingWidget);
	return true;
}

bool UMounteaCraftingParticipantUIComponent::SetCraftingParticipant_Implementation(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant)
{
	if (Participant == CraftingParticipant)
		return false;
	CraftingParticipant = Participant;
	return true;
}

bool UMounteaCraftingParticipantUIComponent::CraftingCategorySelected_Implementation(const FString& SelectedCategoryId)
{
	if (this->SelectedCategory.Equals(SelectedCategoryId, ESearchCase::IgnoreCase))
		return false;

	this->SelectedCategory = SelectedCategoryId;
	this->SelectedItem = FGuid();

	FMounteaCategoryWidgetEventHelpers::SendCategorySelectedCommand(this->CraftingWidget, SelectedCategoryId);
	this->OnCraftingCategorySelected.Broadcast(SelectedCategoryId);
	return true;
}

bool UMounteaCraftingParticipantUIComponent::BindCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FMounteaCategoryWidgetSelectedBinding& Binding)
{
	return FMounteaCategoryWidgetEventHelpers::BindCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, Binding);
}

bool UMounteaCraftingParticipantUIComponent::UnbindCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FMounteaCategoryWidgetSelectedBinding& Binding)
{
	return FMounteaCategoryWidgetEventHelpers::UnbindCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, Binding);
}

bool UMounteaCraftingParticipantUIComponent::TriggerCategoryWidgetSelected_Implementation(UObject* CategoryWidget, const FString& CategoryId)
{
	const bool bDelivered = FMounteaCategoryWidgetEventHelpers::TriggerCategoryWidgetSelected(CategoryWidgetSelectedRegistry, CategoryWidget, CategoryId);
	Execute_CraftingCategorySelected(this, CategoryId);
	return bDelivered;
}

bool UMounteaCraftingParticipantUIComponent::BindItemWidgetSelected_Implementation(UObject* ItemWidget, const FMounteaItemWidgetSelectedBinding& Binding)
{
	return FMounteaItemWidgetEventHelpers::BindItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, Binding);
}

bool UMounteaCraftingParticipantUIComponent::UnbindItemWidgetSelected_Implementation(UObject* ItemWidget, const FMounteaItemWidgetSelectedBinding& Binding)
{
	return FMounteaItemWidgetEventHelpers::UnbindItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, Binding);
}

bool UMounteaCraftingParticipantUIComponent::TriggerItemWidgetSelected_Implementation(UObject* ItemWidget, const FGuid& ItemId)
{
	const bool bDelivered = FMounteaItemWidgetEventHelpers::TriggerItemWidgetSelected(ItemWidgetSelectedRegistry, ItemWidget, ItemId);
	Execute_CraftableItemSelected(this, ItemId);
	return bDelivered;
}

bool UMounteaCraftingParticipantUIComponent::CraftableItemSelected_Implementation(const FGuid& NewSelectedItem)
{
	if (SelectedItem == NewSelectedItem)
		return false;

	SelectedItem = NewSelectedItem;

	if (IsValid(CraftingWidget) && CraftingWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(CraftingWidget, InventoryUICommands::Items::Selected, nullptr);

	OnCraftableItemSelected.Broadcast(NewSelectedItem);
	return true;
}

void UMounteaCraftingParticipantUIComponent::AddCustomItemToMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	FMounteaCustomItemsMapHelpers::AddCustomItem(CustomItemsMap, ItemTag, ItemId);
}

void UMounteaCraftingParticipantUIComponent::AppendCustomItemsMap_Implementation(const TMap<FGameplayTag, FInventoryUICustomData>& OtherItems)
{
	FMounteaCustomItemsMapHelpers::AppendCustomItems(CustomItemsMap, OtherItems);
}

void UMounteaCraftingParticipantUIComponent::ClearCustomItemsMap_Implementation()
{
	FMounteaCustomItemsMapHelpers::ClearCustomItems(CustomItemsMap);
}

bool UMounteaCraftingParticipantUIComponent::RemoveCustomItemFromMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	return FMounteaCustomItemsMapHelpers::RemoveCustomItem(CustomItemsMap, ItemTag, ItemId);
}

bool UMounteaCraftingParticipantUIComponent::IsItemStoredInCustomMap_Implementation(const FGameplayTag& ItemTag, const FGuid& ItemId)
{
	return FMounteaCustomItemsMapHelpers::IsItemStored(CustomItemsMap, ItemTag, ItemId);
}

UMounteaAdvancedInventorySharedHUDSubsystem* UMounteaCraftingParticipantUIComponent::GetSharedHUDSubsystem() const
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

bool UMounteaCraftingParticipantUIComponent::ResolveItemActionSubject(const UMounteaJsonObject* Subject, UObject*& Participant, UMounteaRecipeTemplate*& Recipe) const
{
	FGuid recipeGuid;
	Participant = IMounteaAdvancedCraftingParticipantUIInterface::Execute_GetParentCraftingParticipant(this).GetObject();
	Recipe = nullptr;

	if (!IsValid(Participant) || !Participant->Implements<UMounteaAdvancedCraftingParticipantInterface>() ||
		!IsValid(Subject) || !Subject->GetGuidField(FMounteaCraftingActionSubjectJson::RecipeGuid, recipeGuid) || !recipeGuid.IsValid())
		return false;

	Recipe = IMounteaAdvancedCraftingParticipantInterface::Execute_GetRecipe(Participant, recipeGuid);
	return IsValid(Recipe);
}

UMounteaJsonObject* UMounteaCraftingParticipantUIComponent::CreateResolvedItemActionPayload(UObject* Participant, UMounteaRecipeTemplate* Recipe) const
{
	auto* payload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(const_cast<UMounteaCraftingParticipantUIComponent*>(this), FMounteaCraftingActionPayloadJson::Definition);
	UMounteaJsonObject* result = nullptr;

	if (!IsValid(payload) || !payload->SetGuidField(FMounteaCraftingActionPayloadJson::RecipeGuid, Recipe->RecipeGuid, result) ||
		!UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(payload, FMounteaCraftingActionPayloadJson::CraftingParticipant, Participant, result) ||
		!UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(payload, FMounteaCraftingActionPayloadJson::RecipeTemplate, Recipe, result))
		return nullptr;

	return payload;
}

UMounteaJsonObject* UMounteaCraftingParticipantUIComponent::BuildItemActionPayload_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	UObject* participant = nullptr;
	UMounteaRecipeTemplate* recipe = nullptr;

	if (!this->ResolveItemActionSubject(Subject, participant, recipe))
		return nullptr;

	return this->CreateResolvedItemActionPayload(participant, recipe);
}

bool UMounteaCraftingParticipantUIComponent::IsItemActionValid_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const
{
	UObject* participant = nullptr;
	UMounteaRecipeTemplate* recipe = nullptr;
	return IsValid(ConfiguredAction) && ConfiguredAction->IsConfiguredAction() && this->ResolveItemActionSubject(Subject, participant, recipe);
}

bool UMounteaCraftingParticipantUIComponent::IsItemActionEnabled_Implementation(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const
{
	UObject* participant = nullptr;
	UMounteaRecipeTemplate* recipe = nullptr;

	if (!IsValid(ConfiguredAction) || !ConfiguredAction->IsConfiguredAction() || !this->ResolveItemActionSubject(Subject, participant, recipe))
		return false;

	const auto* payload = this->CreateResolvedItemActionPayload(participant, recipe);
	return IsValid(payload) && ConfiguredAction->IsAllowed(payload);
}

UUserWidget* UMounteaCraftingParticipantUIComponent::GetItemActionScreen_Implementation() const
{
	return IMounteaAdvancedCraftingParticipantUIInterface::Execute_GetCraftingWidget(this);
}
