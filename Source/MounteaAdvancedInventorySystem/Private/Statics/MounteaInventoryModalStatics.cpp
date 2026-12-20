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

#include "Statics/MounteaInventoryModalStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"

#include "Blueprint/UserWidget.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalContentWidgetInterface.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalWidgetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"

#define MOUNTEA_BIND_MODAL_CONTENT_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryModalContentWidgetInterface* nativeInterface = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().AddUnique(Binding); \
	return true

#define MOUNTEA_UNBIND_MODAL_CONTENT_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryModalContentWidgetInterface* nativeInterface = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().Remove(Binding); \
	return true

#define MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryModalWidgetInterface* nativeInterface = Cast<IMounteaAdvancedInventoryModalWidgetInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().AddUnique(Binding); \
	return true

#define MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedInventoryModalWidgetInterface* nativeInterface = Cast<IMounteaAdvancedInventoryModalWidgetInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().Remove(Binding); \
	return true


UUserWidget* UMounteaInventoryModalStatics::GetModalHost(UObject* Target)
{
	if (!IsValid(Target))
		return nullptr;

	if (Target->Implements<UMounteaAdvancedInventoryModalContentWidgetInterface>())
		return IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_GetModalHost(Target);

	return Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ? Cast<UUserWidget>(Target) : nullptr;
}

UUserWidget* UMounteaInventoryModalStatics::OpenChildModalWindow(UObject* Target, const FString& ModalType, UMounteaJsonObject* Payload)
{
	auto* host = GetModalHost(Target);
	return IsValid(host) && host->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ?
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_OpenChildModalWindow(host, ModalType, Payload) : nullptr;
}

UUserWidget* UMounteaInventoryModalStatics::GetChildModalWindow(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ?
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetChildModalWindow(Target) : nullptr;
}

UUserWidget* UMounteaInventoryModalStatics::GetParentModalWindow(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ?
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetParentModalWindow(Target) : nullptr;
}

bool UMounteaInventoryModalStatics::HasChildModalWindow(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() &&
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_HasChildModalWindow(Target);
}

bool UMounteaInventoryModalStatics::AddChildModalWindow(UObject* Target, UUserWidget* ChildModalWindow)
{
	return IsValid(Target) && IsValid(ChildModalWindow) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() &&
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_AddChildModalWindow(Target, ChildModalWindow);
}

bool UMounteaInventoryModalStatics::RemoveChildModalWindow(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() &&
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_RemoveChildModalWindow(Target);
}

bool UMounteaInventoryModalStatics::BindToOnChildModalWindowAdded(UObject* Target, const FMounteaChildModalWindowBinding& Binding)
{
	MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnChildModalWindowAddedHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnChildModalWindowAdded(UObject* Target, const FMounteaChildModalWindowBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnChildModalWindowAddedHandle);
}

bool UMounteaInventoryModalStatics::BindToOnChildModalWindowRemoved(UObject* Target, const FMounteaChildModalWindowBinding& Binding)
{
	MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnChildModalWindowRemovedHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnChildModalWindowRemoved(UObject* Target, const FMounteaChildModalWindowBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnChildModalWindowRemovedHandle);
}

UUserWidget* UMounteaInventoryModalStatics::CreateModalWindowWidget(UObject* Context, UObject* OptionalPayload)
{
	if (!IsValid(Context))
		return nullptr;

	UMounteaAdvancedInventoryGlobalUIConfig* globalUIConfig = GetGlobalUIConfig();
	if (!IsValid(globalUIConfig))
		return nullptr;

	if (globalUIConfig->ModalWindowWidgetClass.IsNull())
		return nullptr;

	TSubclassOf<UUserWidget> widgetClass = globalUIConfig->ModalWindowWidgetClass.LoadSynchronous();
	if (!widgetClass || !widgetClass->ImplementsInterface(UMounteaAdvancedInventoryModalWidgetInterface::StaticClass()))
		return nullptr;

	UUserWidget* newWidget = CreateWidgetFromClass(Context, widgetClass);
	if (!IsValid(newWidget))
		return nullptr;

	IMounteaAdvancedInventoryModalWidgetInterface::Execute_InitializeModalRequest(newWidget, OptionalPayload, Context);

	if (newWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(newWidget, InventoryUICommands::General::Create, OptionalPayload);

	return newWidget;
}

UObject* UMounteaInventoryModalStatics::GetModalMessage(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ?
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalMessage(Target) : nullptr;
}

UObject* UMounteaInventoryModalStatics::GetModalInitiator(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ?
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalInitiator(Target) : nullptr;
}

bool UMounteaInventoryModalStatics::CancelModalWindow(UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() &&
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_CancelModalWindow(Target);
}

UUserWidget* UMounteaInventoryModalStatics::CreateModalContentWidget(UObject* Context, const FString& ModalType, UMounteaJsonObject* InPayload)
{
	if (!IsValid(Context))
		return nullptr;

	if (ModalType.IsEmpty() || ModalType.Equals(TEXT("none"), ESearchCase::IgnoreCase))
		return nullptr;

	UMounteaAdvancedInventoryGlobalUIConfig* globalUIConfig = GetGlobalUIConfig();
	if (!IsValid(globalUIConfig))
		return nullptr;

	const FMounteaModalDefinition* modalDefinition = globalUIConfig->Modals.Find(ModalType);
	if (!modalDefinition || modalDefinition->WidgetClass.IsNull())
		return nullptr;

	TSubclassOf<UUserWidget> widgetClass = modalDefinition->WidgetClass.LoadSynchronous();
	if (!widgetClass || !widgetClass->ImplementsInterface(UMounteaAdvancedInventoryModalContentWidgetInterface::StaticClass()))
		return nullptr;

	UUserWidget* newWidget = CreateWidgetFromClass(Context, widgetClass);
	if (!IsValid(newWidget))
		return nullptr;

	IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_ConstructModalContent(newWidget, InPayload);

	return newWidget;
}

FString UMounteaInventoryModalStatics::GetModalTypeString(const FString& ModalType)
{
	return ModalType;
}

void UMounteaInventoryModalStatics::AddModalContentToModalWindow(UObject* Target, UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload)
{
	if (!IsValid(Target) || !IsValid(ModalContentWidget))
		return;

	if (Target->Implements<UMounteaAdvancedInventoryModalWidgetInterface>())
	{
		auto* theme = UMounteaInventoryBaseUIStatics::GetWidgetTheme(Cast<UUserWidget>(Target));

		if (theme)
			UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(ModalContentWidget, theme);

		IMounteaAdvancedInventoryModalWidgetInterface::Execute_AddModalContentToModalWindow(Target, ModalContentWidget, Payload);
	}
}

bool UMounteaInventoryModalStatics::BindToOnModalContentAddedToModalWindow(UObject* Target, const FMounteaModalContentAddedToModalWindowBinding& Binding)
{
	MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalContentAddedToModalWindowHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnModalContentAddedToModalWindow(UObject* Target, const FMounteaModalContentAddedToModalWindowBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalContentAddedToModalWindowHandle);
}

bool UMounteaInventoryModalStatics::BindToOnModalConfirmed(UObject* Target, const FMounteaModalConfirmedBinding& Binding)
{
	MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalConfirmedHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnModalConfirmed(UObject* Target, const FMounteaModalConfirmedBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalConfirmedHandle);
}

bool UMounteaInventoryModalStatics::BindToOnModalCancelled(UObject* Target, const FMounteaModalCancelledBinding& Binding)
{
	MOUNTEA_BIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalCancelledHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnModalCancelled(UObject* Target, const FMounteaModalCancelledBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_WINDOW_DELEGATE(Target, Binding, GetOnModalCancelledHandle);
}

bool UMounteaInventoryModalStatics::BindToOnModalContentConfirmed(UObject* Target, const FMounteaModalContentConfirmedBinding& Binding)
{
	MOUNTEA_BIND_MODAL_CONTENT_DELEGATE(Target, Binding, GetOnModalContentConfirmedHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnModalContentConfirmed(UObject* Target, const FMounteaModalContentConfirmedBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_CONTENT_DELEGATE(Target, Binding, GetOnModalContentConfirmedHandle);
}

bool UMounteaInventoryModalStatics::BindToOnModalContentCancelled(UObject* Target, const FMounteaModalContentCancelledBinding& Binding)
{
	MOUNTEA_BIND_MODAL_CONTENT_DELEGATE(Target, Binding, GetOnModalContentCancelledHandle);
}

bool UMounteaInventoryModalStatics::UnbindFromOnModalContentCancelled(UObject* Target, const FMounteaModalContentCancelledBinding& Binding)
{
	MOUNTEA_UNBIND_MODAL_CONTENT_DELEGATE(Target, Binding, GetOnModalContentCancelledHandle);
}

bool UMounteaInventoryModalStatics::GetModalConfigFromDataTables(const FString& Key, FMounteaModalsConfig& OutConfig)
{
	if (Key.IsEmpty() || Key.Equals(TEXT("none"), ESearchCase::IgnoreCase))
		return false;

	const UMounteaAdvancedInventoryGlobalUIConfig* globalUIConfig = GetGlobalUIConfig();
	if (!IsValid(globalUIConfig))
		return false;

	const FName rowName(*Key);
	for (const TSoftObjectPtr<UDataTable>& softDataTable : globalUIConfig->ModalsData)
	{
		UDataTable* dataTable = softDataTable.LoadSynchronous();
		if (!IsValid(dataTable))
			continue;

		FString contextString;
		if (const FMounteaModalsConfig* row = dataTable->FindRow<FMounteaModalsConfig>(rowName, contextString))
		{
			OutConfig = *row;
			return true;
		}
	}

	return false;
}

void UMounteaInventoryModalStatics::StartModalExpiration(UObject* Target, const float WidgetLifetime)
{
	if (!IsValid(Target))
		return;
	
	IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_StartExpiration(Target, WidgetLifetime);
}

UUserWidget* UMounteaInventoryModalStatics::CreateWidgetFromClass(UObject* Context, const TSubclassOf<UUserWidget> WidgetClass)
{
	if (!IsValid(Context) || !WidgetClass)
		return nullptr;

	UUserWidget* widget = nullptr;

	if (APlayerController* owningPlayer = ResolveOwningPlayer(Context))
		widget = CreateWidget<UUserWidget>(owningPlayer, WidgetClass);
	else if (UWorld* world = Context->GetWorld())
		widget = CreateWidget<UUserWidget>(world, WidgetClass);

	UUserWidget* ownerWidget = Cast<UUserWidget>(Context);

	if (!ownerWidget)
		ownerWidget = Context->GetTypedOuter<UUserWidget>();

	auto* theme = UMounteaInventoryBaseUIStatics::GetWidgetTheme(ownerWidget);

	if (!theme)
		theme = UMounteaInventoryUIStatics::GetThemeConfig();

	UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(widget, theme);
	return widget;
}

APlayerController* UMounteaInventoryModalStatics::ResolveOwningPlayer(UObject* Context)
{
	if (!IsValid(Context))
		return nullptr;

	if (APlayerController* playerController = Cast<APlayerController>(Context))
		return playerController;

	if (const UUserWidget* userWidget = Cast<UUserWidget>(Context))
	{
		if (APlayerController* owningPlayer = userWidget->GetOwningPlayer())
			return owningPlayer;
	}

	return UGameplayStatics::GetPlayerController(Context, 0);
}

UMounteaAdvancedInventoryGlobalUIConfig* UMounteaInventoryModalStatics::GetGlobalUIConfig()
{
	return UMounteaInventoryBaseUIStatics::GetGlobalUIConfig();
}

