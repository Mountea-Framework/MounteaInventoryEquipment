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

#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Dom/JsonObject.h"
#include "Helpers/MounteaJsonObject.h"
#include "UObject/StrongObjectPtr.h"

bool UMounteaInventoryScriptableAction::InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload)
{
	return IsValid(Payload) && Payload->IsJsonObjectValid();
}

bool UMounteaInventoryScriptableAction::IsAllowed_Implementation(const UMounteaJsonObject* Payload) const
{
	return IsValid(Payload) && Payload->IsJsonObjectValid();
}

FText UMounteaInventoryScriptableAction::GetDisallowedReason_Implementation(const UMounteaJsonObject* Payload) const
{
	if (!IsValid(Payload) || !Payload->IsJsonObjectValid())
		return NSLOCTEXT("MounteaInventoryScriptableAction", "InvalidPayload", "Invalid action payload");

	return FText::FromString(TEXT("Reason not implemented"));
}

bool UMounteaInventoryScriptableAction::ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload)
{
	return false;
}

void UMounteaInventoryScriptableAction::CancelInventoryAction_Implementation()
{
}

UMounteaInventoryScriptableAction* UMounteaInventoryScriptableAction::CreateInvocation(UObject* Owner,
	UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Payload, const UMounteaJsonObject* Subject)
{
	if (!IsValid(Owner) || !IsValid(ConfiguredAction) || !ConfiguredAction->IsConfiguredAction() ||
		ConfiguredAction->GetClass()->HasAnyClassFlags(CLASS_Abstract) || !IsValid(Payload) || !Payload->IsJsonObjectValid())
		return nullptr;

	auto* instance = NewObject<UMounteaInventoryScriptableAction>(Owner, ConfiguredAction->GetClass(),
		NAME_None, RF_Transient, ConfiguredAction, true);
	const TStrongObjectPtr<UMounteaInventoryScriptableAction> instanceGuard(instance);
	instance->InvocationState = EInvocationState::Initializing;

	auto copyPayload = [instance](const UMounteaJsonObject* Source)
	{
		auto* copy = NewObject<UMounteaJsonObject>(instance, NAME_None, RF_Transient);
		const auto destination = copy->GetSharedJsonObject();
		FJsonObject::Duplicate(Source->GetSharedJsonObject(), destination);
		return copy;
	};

	instance->ContextPayload = copyPayload(Payload);

	if (IsValid(Subject) && Subject->IsJsonObjectValid())
		instance->InvocationSubject = copyPayload(Subject);

	if (!instance->InitializeInventoryAction(instance->ContextPayload))
	{
		instance->FinishInvocation(false);
		return nullptr;
	}

	instance->InvocationState = EInvocationState::Ready;
	return instance;
}

const UMounteaJsonObject* UMounteaInventoryScriptableAction::GetInvocationSubject() const
{
	return this->InvocationSubject;
}

const UMounteaJsonObject* UMounteaInventoryScriptableAction::GetContextPayload() const
{
	return this->ContextPayload;
}

bool UMounteaInventoryScriptableAction::ExecuteInvocation()
{
	if (this->InvocationState != EInvocationState::Ready)
		return false;

	const TStrongObjectPtr<UMounteaInventoryScriptableAction> instanceGuard(this);
	this->InvocationState = EInvocationState::Executing;
	const bool executed = this->ExecuteInventoryAction(this->ContextPayload);

	if (this->IsExecutingInvocation())
		this->FinishInvocation(false);

	return executed;
}

bool UMounteaInventoryScriptableAction::IsConfiguredAction() const
{
	return this->InvocationState == EInvocationState::Configured;
}

bool UMounteaInventoryScriptableAction::IsExecutingInvocation() const
{
	return this->InvocationState == EInvocationState::Executing;
}

bool UMounteaInventoryScriptableAction::IsPendingInvocation() const
{
	return this->InvocationState == EInvocationState::Pending;
}

void UMounteaInventoryScriptableAction::MarkInvocationPending()
{
	if (this->IsExecutingInvocation())
		this->InvocationState = EInvocationState::Pending;
}

void UMounteaInventoryScriptableAction::FinishInvocation(bool Cancelled)
{
	if (this->IsConfiguredAction() || this->InvocationState == EInvocationState::Finished)
		return;

	this->InvocationState = EInvocationState::Finished;

	if (Cancelled)
		this->CancelInventoryAction();

	this->CleanupInventoryAction();
	this->ContextPayload = nullptr;
	this->InvocationSubject = nullptr;
}
