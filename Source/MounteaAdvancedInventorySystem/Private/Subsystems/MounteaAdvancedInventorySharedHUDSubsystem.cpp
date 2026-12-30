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


#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationContainerWidgetInterface.h"
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationWidgetInterface.h"
#include "Interfaces/Widgets/Toolbar/MounteaAdvancedInventoryFooterToolbarWidgetInterface.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"

void UMounteaAdvancedInventorySharedHUDSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UMounteaAdvancedInventorySharedHUDSubsystem::Deinitialize()
{
	IMounteaAdvancedInventorySharedHUDInterface::Execute_ClearWidgetStateTags(this);
	this->OnActiveWidgetStateChanged.Clear();

	Super::Deinitialize();
}

bool UMounteaAdvancedInventorySharedHUDSubsystem::CreateWrapperWidget_Implementation()
{
	if (!IsValid(GetWorld()))
	{
		LOG_ERROR(TEXT("[MAI-HUD-002] [CreateWrapperWidget] Invalid World!"))
		return false;
	}	
	if (!IsValid(GetLocalPlayer()))
	{
		LOG_ERROR(TEXT("[MAI-HUD-003] [CreateWrapperWidget] Invalid Local Player!"))
		return false;
	}
	
	const auto localPlayerController = GetLocalPlayer()->GetPlayerController(GetWorld());
	if (!IsValid(localPlayerController))
	{
		LOG_ERROR(TEXT("[MAI-HUD-004] [CreateWrapperWidget] Invalid Player Controller!"))
		return false;
	}
	UMounteaAdvancedInventoryGlobalUIConfig* globalUIConfig = UMounteaInventoryBaseUIStatics::GetGlobalUIConfig();
	if (!globalUIConfig)
	{
		LOG_ERROR(TEXT("[MAI-HUD-005] [CreateWrapperWidget] Unable to load Global UI Config!"))
		return false;
	}
	this->UIConfig = globalUIConfig;

	if (!this->WidgetStatesContainer.IsEmpty())
		this->OnWidgetStateChanged();
	
	auto widgetClass = UIConfig->UserInterfaceWrapperClass.LoadSynchronous();
	if (!IsValid(widgetClass))
	{
		LOG_ERROR(TEXT("[MAI-HUD-006] [CreateWrapperWidget] Unable to load UI Wrapper Class from Config!"))
		return false;
	}
	if (!widgetClass->ImplementsInterface(UMounteaInventorySystemWrapperWidgetInterface::StaticClass()))
	{
		LOG_ERROR(TEXT("[MAI-HUD-007] [CreateWrapperWidget] Base UI Wrapper Class must implement `MounteaInventorySystemBaseWidgetInterface`!"))
		return false;
	}

	FString returnMessage = TEXT("");
	bool bSuccess = true;
	
	int seachDepth = 0;
	const auto playerController = UMounteaInventoryUIStatics::FindPlayerController(localPlayerController, seachDepth);
	if (!playerController || !playerController->IsLocalController())
	{
		returnMessage = !playerController ? TEXT("Invalid Player Controller!") : TEXT("UI can be shown only to Local Players!");
		bSuccess = false;
	}
	if (!bSuccess)
	{
		LOG_ERROR(TEXT("[MAI-HUD-008] [CreateWrapperWidget] Failed to find Player Controller. Message:\n%s"), *returnMessage)
		return false;
	}

	if (!playerController->IsLocalController())
	{
		LOG_WARNING(TEXT("[MAI-HUD-009] [CreateWrapperWidget] UI Wrapper Can be created for Local Players only!"))
		return false;
	}

	auto newWidget = CreateWidget<UUserWidget>(localPlayerController, widgetClass);
	if (!newWidget)
	{
		LOG_ERROR(TEXT("[MAI-HUD-010] [CreateWrapperWidget] Failed to create Wrapper Widget!"))
		return false;
	}
	if (!newWidget->Implements<UMounteaInventorySystemWrapperWidgetInterface>())
	{
		LOG_ERROR(TEXT("[MAI-HUD-011] [CreateWrapperWidget] Base UI wrapper must implement `MounteaInventorySystemBaseWidgetInterface`!"))
		return false;
	}

	UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(newWidget, UMounteaInventoryUIStatics::GetThemeConfig());

	SharedUserInterface = newWidget;
	ensure(SharedUserInterface != nullptr);
	
	IMounteaInventorySystemWrapperWidgetInterface::Execute_InitializeWrapperWidget(SharedUserInterface, this);
	
	if (SharedUserInterface->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(SharedUserInterface, InventoryUICommands::Wrapper::Create, nullptr);

	return true;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::RemoveWrapperWidget_Implementation()
{
	if (IsValid(this->SharedUserInterface))
	{
		IMounteaInventorySystemWrapperWidgetInterface::Execute_RemoveWrapperWidget(this->SharedUserInterface);

		if (this->SharedUserInterface->Implements<UMounteaInventoryGenericWidgetInterface>())
			IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(this->SharedUserInterface, InventoryUICommands::Wrapper::Remove, nullptr);
		else
		{
			this->SharedUserInterface->RemoveFromParent();
			this->SharedUserInterface = nullptr;
		}
	}

	IMounteaAdvancedInventorySharedHUDInterface::Execute_ClearWidgetStateTags(this);
}

UWidget* UMounteaAdvancedInventorySharedHUDSubsystem::GetWrapperHeaderWidget_Implementation() const
{
	return HeaderWidget;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::SetWrapperHeaderWidget_Implementation(UWidget* NewHeaderWidget)
{
	if (HeaderWidget != NewHeaderWidget)
		HeaderWidget = NewHeaderWidget;
}

UWidget* UMounteaAdvancedInventorySharedHUDSubsystem::GetWrapperFooterWidget_Implementation() const
{
	return FooterWidget;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::SetWrapperFooterWidget_Implementation(UWidget* NewFooterWidget)
{
	if (FooterWidget != NewFooterWidget)
		FooterWidget = NewFooterWidget;
}

UWidget* UMounteaAdvancedInventorySharedHUDSubsystem::GetNotificationContainer_Implementation() const
{
	return NotificationContainerWidget;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::SetNotificationContainer_Implementation(UWidget* NewNotificationContainer)
{
	if (NotificationContainerWidget != NewNotificationContainer)
		NotificationContainerWidget = NewNotificationContainer;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::CreateInventoryNotification_Implementation(const FInventoryNotificationData& NotificationData)
{
	if (NotificationData.bIsSuppressed)
		return;

	if (!IsValid(this->NotificationContainerWidget) ||
		!this->NotificationContainerWidget->Implements<UMounteaInventoryNotificationContainerWidgetInterface>())
	{
		LOG_WARNING(TEXT("[MAI-HUD-012] [CreateInventoryNotification] Invalid Notification Container!"))
		return;
	}

	if (!this->UIConfig)
	{
		LOG_ERROR(TEXT("[MAI-HUD-013] [CreateInventoryNotification] Unable to load Global UI Config!"))
		return;
	}

	auto* notificationClass = NotificationData.WidgetClassOverride.LoadSynchronous();

	auto canCreateCard = [](const UClass* WidgetClass)
	{
		return WidgetClass && !WidgetClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists) &&
			WidgetClass->ImplementsInterface(UMounteaInventoryNotificationWidgetInterface::StaticClass());
	};

	if (!canCreateCard(notificationClass))
		notificationClass = this->UIConfig->NotificationWidgetClass.LoadSynchronous();

	if (!canCreateCard(notificationClass))
	{
		LOG_ERROR(TEXT("[MAI-HUD-014] [CreateInventoryNotification] Unable to load `NotificationWidgetClass` from Config!"))
		return;
	}

	auto notificationWidget = CreateWidget(this->NotificationContainerWidget, notificationClass);

	if (!IsValid(notificationWidget))
	{
		LOG_ERROR(TEXT("[MAI-HUD-015] [CreateInventoryNotification] Failed to Create Inventory Notification!"))
		return;
	}

	UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(notificationWidget, UMounteaInventoryUIStatics::GetThemeConfig());

	IMounteaInventoryNotificationWidgetInterface::Execute_CreateNotification(notificationWidget, NotificationData, this->NotificationContainerWidget);

	IMounteaInventoryNotificationContainerWidgetInterface::Execute_AddNotification(this->NotificationContainerWidget, notificationWidget);
}

void UMounteaAdvancedInventorySharedHUDSubsystem::RemoveInventoryNotifications_Implementation()
{
	if (!IsValid(NotificationContainerWidget))
	{
		LOG_WARNING(TEXT("[MAI-HUD-016] [CreateInventoryNotification] Invalid Notification Container!"))
		return;
	}

	TScriptInterface<IMounteaInventoryNotificationContainerWidgetInterface> notificationContainerInterface = NotificationContainerWidget;
	ensure(notificationContainerInterface.GetObject() != nullptr);

	IMounteaInventoryNotificationContainerWidgetInterface::Execute_ClearNotifications(NotificationContainerWidget);
}

void UMounteaAdvancedInventorySharedHUDSubsystem::ExecuteWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload)
{
	if (SharedUserInterface && SharedUserInterface->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(SharedUserInterface, Command, OptionalPayload);
}

void UMounteaAdvancedInventorySharedHUDSubsystem::SetWidgetStates_Implementation(const FGameplayTagContainer& NewStates)
{
	if (this->WidgetStatesContainer == NewStates)
		return;

	this->WidgetStatesContainer = NewStates;
	this->OnWidgetStateChanged();
}

bool UMounteaAdvancedInventorySharedHUDSubsystem::AddWidgetStateTag_Implementation(const FGameplayTag& Tag)
{
	if (!Tag.IsValid() || this->WidgetStatesContainer.HasTagExact(Tag))
		return false;

	this->WidgetStatesContainer.AddTag(Tag);
	this->OnWidgetStateChanged();
	return true;
}

bool UMounteaAdvancedInventorySharedHUDSubsystem::RemoveWidgetStateTag_Implementation(const FGameplayTag& Tag)
{
	if (!this->WidgetStatesContainer.RemoveTag(Tag))
		return false;

	this->OnWidgetStateChanged();
	return true;
}

bool UMounteaAdvancedInventorySharedHUDSubsystem::HasWidgetStateTag_Implementation(const FGameplayTag& Tag, bool bExactMatch) const
{
	return bExactMatch ? WidgetStatesContainer.HasTagExact(Tag) : WidgetStatesContainer.HasTag(Tag);
}

void UMounteaAdvancedInventorySharedHUDSubsystem::ClearWidgetStateTags_Implementation()
{
	if (this->WidgetStatesContainer.IsEmpty())
		return;

	this->WidgetStatesContainer.Reset();
	this->OnWidgetStateChanged();
}

bool UMounteaAdvancedInventorySharedHUDSubsystem::AppendWidgetStateTags_Implementation(const FGameplayTagContainer& TagsToAppend)
{
	if (this->WidgetStatesContainer.HasAllExact(TagsToAppend))
		return false;

	this->WidgetStatesContainer.AppendTags(TagsToAppend);
	this->OnWidgetStateChanged();
	return true;
}

void UMounteaAdvancedInventorySharedHUDSubsystem::OnWidgetStateChanged()
{
	if (!this->WidgetStatesContainer.IsEmpty() && !IsValid(this->UIConfig))
		this->UIConfig = UMounteaInventoryBaseUIStatics::GetGlobalUIConfig();

	const bool isActive = IsValid(this->UIConfig) && this->WidgetStatesContainer.HasAnyExact(this->UIConfig->InteractiveWidgetStates);

	if (this->bHasActiveWidgetState == isActive)
		return;

	this->bHasActiveWidgetState = isActive;
	this->OnActiveWidgetStateChanged.Broadcast(isActive);
}
