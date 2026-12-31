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

#include "Definitions/MounteaInventoryJsonKeys.h"

#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryUIManagerInterface.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Statics/MounteaInventoryModalStatics.h"
#include "UObject/StrongObjectPtr.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalContentWidgetInterface.h"

UUserWidget* UMounteaAdvancedInventoryModalBaseWidget::OpenChildModalWindow_Implementation(const FString& ModalType, UMounteaJsonObject* Payload)
{
	if (this->Lifecycle != EMounteaModalLifecycle::Active || IsValid(this->CurrentChildModalWindow))
		return nullptr;

	auto* child = UMounteaInventoryModalStatics::CreateModalWindowWidget(this, Payload);

	if (!IsValid(child))
		return nullptr;

	auto* content = UMounteaInventoryModalStatics::CreateModalContentWidget(this, ModalType, Payload);

	if (!IsValid(content))
	{
		Execute_CancelModalWindow(child);
		return nullptr;
	}

	UMounteaInventoryModalStatics::AddModalContentToModalWindow(child, content, Payload);

	if (!Execute_AddChildModalWindow(this, child))
	{
		Execute_CancelModalWindow(child);
		return nullptr;
	}

	return child;
}

UUserWidget* UMounteaAdvancedInventoryModalBaseWidget::GetChildModalWindow_Implementation() const
{
	return this->CurrentChildModalWindow;
}

UUserWidget* UMounteaAdvancedInventoryModalBaseWidget::GetParentModalWindow_Implementation() const
{
	return this->OwningParentModalWindow.Get();
}

bool UMounteaAdvancedInventoryModalBaseWidget::HasChildModalWindow_Implementation() const
{
	return IsValid(this->CurrentChildModalWindow);
}

bool UMounteaAdvancedInventoryModalBaseWidget::AddChildModalWindow_Implementation(UUserWidget* ChildModalWindow)
{
	if (this->Lifecycle != EMounteaModalLifecycle::Active || IsValid(this->CurrentChildModalWindow) || !IsValid(ChildModalWindow) ||
		!ChildModalWindow->Implements<UMounteaAdvancedInventoryModalWidgetInterface>() ||
		!Execute_IsModalActive(ChildModalWindow) || Execute_GetParentModalWindow(ChildModalWindow) ||
		Execute_GetModalOwner(ChildModalWindow))
		return false;

	TSet<UObject*> visited;

	for (UUserWidget* parent = this; IsValid(parent); parent = Execute_GetParentModalWindow(parent))
	{
		if (parent == ChildModalWindow || visited.Contains(parent))
			return false;

		visited.Add(parent);
	}

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	const TStrongObjectPtr<UUserWidget> childGuard(ChildModalWindow);

	if (!Execute_SetParentModalWindow(ChildModalWindow, this))
		return false;

	this->CurrentChildModalWindow = ChildModalWindow;
	this->SuspendParentContent();
	this->OnChildModalWindowAdded.Broadcast(ChildModalWindow);
	return this->CurrentChildModalWindow == ChildModalWindow;
}

bool UMounteaAdvancedInventoryModalBaseWidget::RemoveChildModalWindow_Implementation()
{
	if (!IsValid(this->CurrentChildModalWindow))
		return false;

	return Execute_CancelModalWindow(this->CurrentChildModalWindow);
}

bool UMounteaAdvancedInventoryModalBaseWidget::SetParentModalWindow_Implementation(UUserWidget* ParentModalWindow)
{
	if (IsValid(ParentModalWindow) &&
		(this->Lifecycle != EMounteaModalLifecycle::Active || this->OwningParentModalWindow.IsValid() || this->ModalOwner.IsValid() ||
		ParentModalWindow == this || !ParentModalWindow->Implements<UMounteaAdvancedInventoryModalWidgetInterface>()))
		return false;

	this->OwningParentModalWindow = ParentModalWindow;
	return true;
}

void UMounteaAdvancedInventoryModalBaseWidget::ReleaseChildModalWindow_Implementation(UUserWidget* ChildModalWindow)
{
	if (!IsValid(ChildModalWindow) || this->CurrentChildModalWindow != ChildModalWindow || Execute_IsModalActive(ChildModalWindow))
		return;

	const TStrongObjectPtr<UUserWidget> childGuard(ChildModalWindow);
	this->CurrentChildModalWindow = nullptr;
	Execute_SetParentModalWindow(ChildModalWindow, nullptr);
	this->RestoreParentContent();
	this->OnChildModalWindowRemoved.Broadcast(ChildModalWindow);
	this->CompleteResolution();
}

void UMounteaAdvancedInventoryModalBaseWidget::SuspendParentContent()
{
	if (IsValid(this->CurrentModalContentWidget) && !this->SuspendedContentEnabled.IsSet())
	{
		this->SuspendedContentEnabled = this->CurrentModalContentWidget->GetIsEnabled();
		this->CurrentModalContentWidget->SetIsEnabled(false);
	}
}

void UMounteaAdvancedInventoryModalBaseWidget::RestoreParentContent()
{
	if (IsValid(this->CurrentModalContentWidget) && this->SuspendedContentEnabled.IsSet())
		this->CurrentModalContentWidget->SetIsEnabled(this->SuspendedContentEnabled.GetValue());

	this->SuspendedContentEnabled.Reset();
}

void UMounteaAdvancedInventoryModalBaseWidget::AddModalContentToModalWindow_Implementation(UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload)
{
	if (!IsValid(ModalContentWidget) || this->Lifecycle == EMounteaModalLifecycle::Resolving ||
		this->Lifecycle == EMounteaModalLifecycle::Closed || IsValid(this->CurrentChildModalWindow))
		return;

	if (this->Lifecycle == EMounteaModalLifecycle::Uninitialized)
		Execute_InitializeModalRequest(this, Payload, nullptr);
	else if (!this->ModalMessage && !this->CurrentModalContentWidget && IsValid(Payload))
		this->CaptureModalMessage(Payload);

	if (this->CurrentModalContentWidget != ModalContentWidget)
		this->ReleaseModalContent();

	if (this->Lifecycle != EMounteaModalLifecycle::Active ||
		(IsValid(this->CurrentModalContentWidget) && this->CurrentModalContentWidget != ModalContentWidget))
		return;

	if (auto* theme = UMounteaInventoryBaseUIStatics::GetWidgetTheme(this))
		UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(ModalContentWidget, theme);

	this->CurrentModalContentWidget = ModalContentWidget;

	if (ModalContentWidget->Implements<UMounteaAdvancedInventoryModalContentWidgetInterface>())
		IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_SetModalHost(ModalContentWidget, this);

	if (auto* newContent = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(ModalContentWidget))
	{
		newContent->GetOnModalContentConfirmedHandle().AddUniqueDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed);
		newContent->GetOnModalContentCancelledHandle().AddUniqueDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled);
	}

	this->OnModalContentAddedToModalWindow.Broadcast(ModalContentWidget, Payload);
}

void UMounteaAdvancedInventoryModalBaseWidget::ReleaseModalContent()
{
	auto* content = this->CurrentModalContentWidget.Get();

	if (!IsValid(content))
		return;

	const TStrongObjectPtr<UUserWidget> contentGuard(content);
	this->CurrentModalContentWidget = nullptr;

	if (auto* contentInterface = Cast<IMounteaAdvancedInventoryModalContentWidgetInterface>(content))
	{
		contentInterface->GetOnModalContentConfirmedHandle().RemoveDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed);
		contentInterface->GetOnModalContentCancelledHandle().RemoveDynamic(this, &UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled);
	}

	if (content->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(content, InventoryUICommands::General::Remove, nullptr);

	if (content->Implements<UMounteaAdvancedInventoryModalContentWidgetInterface>())
		IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_SetModalHost(content, nullptr);
}

void UMounteaAdvancedInventoryModalBaseWidget::InitializeModalRequest_Implementation(UObject* Message, UObject* InitiatorFallback)
{
	if (this->Lifecycle != EMounteaModalLifecycle::Uninitialized)
		return;

	this->ModalInitiator = IsValid(InitiatorFallback) ? InitiatorFallback : nullptr;
	this->Lifecycle = EMounteaModalLifecycle::Active;
	this->CaptureModalMessage(Message);
}

void UMounteaAdvancedInventoryModalBaseWidget::CaptureModalMessage(UObject* Message)
{
	this->ModalMessage = Message;
	auto* jsonMessage = Cast<UMounteaJsonObject>(Message);

	if (IsValid(jsonMessage) && jsonMessage->IsJsonObjectValid())
	{
		UObject* initiator = nullptr;

		if (UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(jsonMessage, FMounteaModalBaseDefinitionJson::ModalInitiator, initiator) && IsValid(initiator))
			this->ModalInitiator = initiator;

		TSoftObjectPtr<UObject> action;
		UMounteaAdvancedInventoryJsonStatics::GetSoftObjectJsonField(jsonMessage, FMounteaModalItemQuantityDefinitionJson::Action, action);
		this->CapturedAction = Cast<UMounteaSelectableInventoryItemAction>(action.Get());
	}

	this->InitiatorInterface = nullptr;
	this->InitiatorInterface.SetObject(this->ModalInitiator.Get());
}

UObject* UMounteaAdvancedInventoryModalBaseWidget::GetModalMessage_Implementation() const
{
	return this->ModalMessage;
}

UObject* UMounteaAdvancedInventoryModalBaseWidget::GetModalInitiator_Implementation() const
{
	return this->ModalInitiator;
}

void UMounteaAdvancedInventoryModalBaseWidget::SetModalOwner_Implementation(UObject* Owner)
{
	if (!this->OwningParentModalWindow.IsValid())
		this->ModalOwner = Owner;
}

UObject* UMounteaAdvancedInventoryModalBaseWidget::GetModalOwner_Implementation() const
{
	return this->ModalOwner.Get();
}

bool UMounteaAdvancedInventoryModalBaseWidget::IsModalActive_Implementation() const
{
	return this->Lifecycle == EMounteaModalLifecycle::Active;
}

bool UMounteaAdvancedInventoryModalBaseWidget::CancelModalWindow_Implementation()
{
	if (this->Lifecycle != EMounteaModalLifecycle::Active)
		return false;

	this->ResolveResponse(EResolution::CancelAndClose);
	return true;
}

void UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentConfirmed(UObject* Payload)
{
	this->ResolveResponse(EResolution::ConfirmAndClose, Payload);
}

void UMounteaAdvancedInventoryModalBaseWidget::HandleModalContentCancelled()
{
	this->ResolveResponse(EResolution::CancelAndClose);
}

void UMounteaAdvancedInventoryModalBaseWidget::ModalContentConfirmed_Implementation(UObject* Payload)
{
	this->ResolveResponse(EResolution::ConfirmAndClose, Payload, EResponseSource::WindowEvent);
}

void UMounteaAdvancedInventoryModalBaseWidget::ModalContentCancelled_Implementation()
{
	this->ResolveResponse(EResolution::CancelAndClose, nullptr, EResponseSource::WindowEvent);
}

void UMounteaAdvancedInventoryModalBaseWidget::ResolveResponse(EResolution Outcome, UObject* Payload, EResponseSource Source)
{
	if (this->Lifecycle != EMounteaModalLifecycle::Active)
		return;

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	this->Lifecycle = EMounteaModalLifecycle::Resolving;
	this->Resolution = Outcome;
	this->PendingResponsePayload = Payload;
	this->ResponseSource = Source;

	if (IsValid(this->CurrentChildModalWindow))
		Execute_CancelModalWindow(this->CurrentChildModalWindow);

	this->CompleteResolution();
}

void UMounteaAdvancedInventoryModalBaseWidget::CompleteResolution()
{
	if (this->Lifecycle != EMounteaModalLifecycle::Resolving || IsValid(this->CurrentChildModalWindow))
		return;

	const TStrongObjectPtr<UMounteaAdvancedInventoryModalBaseWidget> hostGuard(this);
	const TStrongObjectPtr<UObject> payloadGuard(this->PendingResponsePayload);
	const bool confirmed = this->Resolution == EResolution::ConfirmAndClose;
	const bool close = this->Resolution != EResolution::OwnerRemoval || this->OwningParentModalWindow.IsValid();
	this->PendingResponsePayload = nullptr;
	this->Lifecycle = EMounteaModalLifecycle::Closed;

	if (this->ResponseSource == EResponseSource::Content)
	{
		if (confirmed)
			Execute_ModalContentConfirmed(this, payloadGuard.Get());
		else
			Execute_ModalContentCancelled(this);
	}

	auto* action = this->CapturedAction.Get();
	auto* manager = IsValid(action) ? action->GetOuter() : nullptr;

	if (IsValid(action) && action->IsPendingInvocation() && IsValid(manager) &&
		manager->Implements<UMounteaAdvancedInventoryUIManagerInterface>())
	{
		if (confirmed)
			IMounteaAdvancedInventoryUIManagerInterface::Execute_CompleteQueuedAction(manager, action, payloadGuard.Get());
		else
			IMounteaAdvancedInventoryUIManagerInterface::Execute_CancelQueuedAction(manager, action);
	}

	this->CapturedAction = nullptr;
	this->ReleaseModalContent();

	if (close)
		this->CloseWindow();

	if (confirmed)
		this->OnModalConfirmed.Broadcast(payloadGuard.Get());
	else
		this->OnModalCancelled.Broadcast();
}

void UMounteaAdvancedInventoryModalBaseWidget::CloseWindow()
{
	if (auto* parent = this->OwningParentModalWindow.Get())
	{
		Execute_ReleaseChildModalWindow(parent, this);
		return;
	}

	auto* owner = this->ModalOwner.Get();
	this->ModalOwner.Reset();

	if (IsValid(owner))
		UMounteaInventoryBaseUIStatics::CleanupModalWindow(owner);
}

void UMounteaAdvancedInventoryModalBaseWidget::NativeDestruct()
{
	this->ResolveResponse(EResolution::OwnerRemoval);
	Super::NativeDestruct();
}

void UMounteaAdvancedInventoryModalBaseWidget::ProcessInventoryWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload)
{
	if (Command == InventoryUICommands::General::Create)
	{
		if (this->Lifecycle == EMounteaModalLifecycle::Uninitialized)
			Execute_InitializeModalRequest(this, OptionalPayload, nullptr);

		IMounteaInventoryGenericWidgetInterface::Execute_ApplyTheme(this);
	}
	else if (Command == InventoryUICommands::General::Remove)
	{
		this->ResolveResponse(EResolution::OwnerRemoval);
	}
	else if (Command == InventoryUICommands::Modal::AddChild)
	{
		if (auto* request = Cast<UMounteaJsonObject>(OptionalPayload))
		{
			FString modalType;

			if (request->GetStringField(FMounteaModalBaseDefinitionJson::ModalType, modalType) && !modalType.IsEmpty())
				Execute_OpenChildModalWindow(this, modalType, request);
		}
		else if (auto* child = Cast<UUserWidget>(OptionalPayload))
			Execute_AddChildModalWindow(this, child);
	}
	else if (Command == InventoryUICommands::Modal::RemoveChild)
	{
		Execute_RemoveChildModalWindow(this);
	}
}

void UMounteaAdvancedInventoryModalBaseWidget::ConsumeUIInput_Implementation(const FGameplayTag& InputTag, const FMounteaWidgetInputPayload& Payload, float DeltaTime)
{
	if (this->Lifecycle != EMounteaModalLifecycle::Active)
		return;

	if (IsValid(this->CurrentChildModalWindow))
	{
		if (this->CurrentChildModalWindow->Implements<UMounteaInventoryGenericWidgetInterface>())
			IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(this->CurrentChildModalWindow, InputTag, Payload, DeltaTime);

		return;
	}

	if (IsValid(this->CurrentModalContentWidget) && this->CurrentModalContentWidget->Implements<UMounteaInventoryGenericWidgetInterface>())
		IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(this->CurrentModalContentWidget, InputTag, Payload, DeltaTime);
}
