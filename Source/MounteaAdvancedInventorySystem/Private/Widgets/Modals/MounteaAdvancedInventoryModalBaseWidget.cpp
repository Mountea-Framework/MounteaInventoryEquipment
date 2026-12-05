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

#include "Widgets/Modals/MounteaAdvancedInventoryModalBaseWidget.h"

#include "Components/PanelWidget.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryUIManagerInterface.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "UObject/StrongObjectPtr.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalContentWidgetInterface.h"

void UMounteaAdvancedInventoryModalBaseWidget::AddModalContentToModalWindow_Implementation(UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload)
{
	if (!IsValid(ModalContentWidget))
		return;

	if (!this->bOriginCaptured || (!this->ModalMessage && IsValid(Payload)))
		this->InitializeModalRequest(Payload, this->ModalInitiator.Get());

	if (IMounteaAdvancedInventoryModalContentWidgetInterface* previousContent = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(this->CurrentModalContentWidget))
	{
		previousContent->GetOnModalContentConfirmedHandle().RemoveDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed);
		previousContent->GetOnModalContentCancelledHandle().RemoveDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled);
	}

	if (auto* theme = UMounteaInventoryBaseUIStatics::GetWidgetTheme(this))
		UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(ModalContentWidget, theme);

	this->CurrentModalContentWidget = ModalContentWidget;

	if (IMounteaAdvancedInventoryModalContentWidgetInterface* newContent = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(this->CurrentModalContentWidget))
	{
		newContent->GetOnModalContentConfirmedHandle().AddUniqueDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed);
		newContent->GetOnModalContentCancelledHandle().AddUniqueDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled);
	}
	
	this->OnModalContentAddedToModalWindow.Broadcast(ModalContentWidget, Payload);
}

void UMounteaAdvancedInventoryModalBaseWidget::InitializeModalRequest(UObject* Message, UObject* InitiatorFallback)
{
	this->ModalMessage = Message;
	this->ModalInitiator = IsValid(InitiatorFallback) ? InitiatorFallback : nullptr;
	this->CapturedAction = nullptr;
	this->bOriginCaptured = true;
	this->bResponseHandled = false;

	if (!this->WidgetTag.IsValid())
		this->WidgetTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Modal"), false);

	auto* jsonMessage = Cast<UMounteaJsonObject>(Message);

	if (IsValid(jsonMessage) && jsonMessage->IsJsonObjectValid())
	{
		UObject* initiator = nullptr;

		if (UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(jsonMessage, TEXT("modalInitiator"), initiator) && IsValid(initiator))
			this->ModalInitiator = initiator;

		TSoftObjectPtr<UObject> action;
		UMounteaAdvancedInventoryJsonStatics::GetSoftObjectJsonField(jsonMessage, TEXT("action"), action);
		this->CapturedAction = Cast<UMounteaSelectableInventoryItemAction>(action.Get());
	}

	this->InitiatorInterface = nullptr;
	this->InitiatorInterface.SetObject(this->ModalInitiator.Get());
}

UObject* UMounteaAdvancedInventoryModalBaseWidget::GetModalMessage() const
{
	return this->ModalMessage;
}

UObject* UMounteaAdvancedInventoryModalBaseWidget::GetModalInitiator() const
{
	return this->ModalInitiator;
}

void UMounteaAdvancedInventoryModalBaseWidget::RequestModalCancellation()
{
	this->HandleModalContentCancelled();
}

void UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed(UObject* Payload)
{
	if (this->bResponseHandled || this->bDispatchingResponse)
		return;

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	const TStrongObjectPtr<UObject> payloadGuard(Payload);
	TGuardValue<bool> dispatchGuard(this->bDispatchingResponse, true);
	Execute_ModalContentConfirmed(this, Payload);
	this->bResponseHandled = true;
	this->OnModalConfirmed.Broadcast(Payload);
}

void UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled()
{
	if (this->bResponseHandled || this->bDispatchingResponse)
		return;

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	TGuardValue<bool> dispatchGuard(this->bDispatchingResponse, true);
	Execute_ModalContentCancelled(this);
	this->bResponseHandled = true;
	this->OnModalCancelled.Broadcast();
}

void UMounteaAdvancedInventoryModalBaseWidget::ModalContentConfirmed_Implementation(UObject* Payload)
{
	this->FinishResponse(true, Payload, !this->bSuppressClose);
}

void UMounteaAdvancedInventoryModalBaseWidget::ModalContentCancelled_Implementation()
{
	this->FinishResponse(false, nullptr, !this->bSuppressClose);
}

void UMounteaAdvancedInventoryModalBaseWidget::FinishResponse(bool Confirmed, UObject* Payload, bool Close)
{
	if (this->bResponseHandled)
		return;

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	const TStrongObjectPtr<UObject> payloadGuard(Payload);
	this->bResponseHandled = true;
	auto* action = this->CapturedAction.Get();
	auto* manager = IsValid(action) ? action->GetOuter() : nullptr;

	if (IsValid(action) && action->IsPendingInvocation() && IsValid(manager) &&
		manager->Implements<UMounteaAdvancedInventoryUIManagerInterface>())
	{
		if (Confirmed)
			IMounteaAdvancedInventoryUIManagerInterface::Execute_CompleteQueuedAction(manager, action, Payload);
		else
			IMounteaAdvancedInventoryUIManagerInterface::Execute_CancelQueuedAction(manager, action);
	}

	this->CapturedAction = nullptr;

	if (Close)
		this->CloseWindow();
}

void UMounteaAdvancedInventoryModalBaseWidget::CloseWindow()
{
	auto* mountedParent = this->GetParent();
	auto* wrapper = IsValid(mountedParent) ? mountedParent->GetTypedOuter<UUserWidget>() : nullptr;

	if (IsValid(wrapper))
		UMounteaInventoryBaseUIStatics::CleanupModalWindow(wrapper);

	if (this->GetParent() == mountedParent)
		this->RemoveFromParent();
}

void UMounteaAdvancedInventoryModalBaseWidget::ProcessInventoryWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload)
{
	if (Command == InventoryUICommands::General::Create)
	{
		if (!this->bOriginCaptured)
			this->InitializeModalRequest(OptionalPayload, nullptr);

		IMounteaInventoryGenericWidgetInterface::Execute_ApplyTheme(this);
	}
	else if (Command == InventoryUICommands::General::Remove)
	{
		TGuardValue<bool> closeGuard(this->bSuppressClose, true);
		this->HandleModalContentCancelled();
	}
}

void UMounteaAdvancedInventoryModalBaseWidget::ConsumeUIInput_Implementation(const FGameplayTag& InputTag, const FMounteaWidgetInputPayload& Payload, float DeltaTime)
{
	if (!this->bResponseHandled && IsValid(this->CurrentModalContentWidget) &&
		this->CurrentModalContentWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(this->CurrentModalContentWidget, InputTag, Payload, DeltaTime);
}
