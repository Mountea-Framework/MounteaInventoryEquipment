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

#pragma once

#include "CoreMinimal.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Helpers/MounteaJsonObject.h"
#include "UObject/GarbageCollection.h"
#include "MounteaActionQueueTestProbe.generated.h"

/** Registers normal component play state without inventory/subsystem setup for lifecycle tests. */
UCLASS(Transient, NotBlueprintable)
class UMounteaActionQueueManagerTestProbe : public UMounteaInventoryUIComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override
	{
		UActorComponent::BeginPlay();
	}
};

/** Editable nested callback used to verify invocation subobject identity. */
UCLASS(Transient, NotBlueprintable)
class UMounteaActionQueueCallbackTestProbe : public UMounteaCallbackInventoryItemAction
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 ConfiguredValue = 0;
};

/** Native selectable invocation probe for queue ownership and lifecycle regression tests. */
UCLASS(Transient, NotBlueprintable)
class UMounteaActionQueueTestProbe : public UMounteaSelectableInventoryItemAction
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 ConfiguredValue = 0;

	int32 CompletionCalls = 0;
	int32 CancellationCalls = 0;
	int32 CleanupCalls = 0;
	bool bDuplicateEnqueueRejected = false;
	bool bReenterCallbacks = false;
	bool bQueuePayloadSurvivedDispatch = false;
	TWeakObjectPtr<UObject> QueuedPayload;
	TWeakObjectPtr<UObject> CompletionPayload;
	TWeakObjectPtr<UMounteaActionQueueTestProbe> CompletionAction;

	UMounteaJsonObject* GetContext() const
	{
		return ContextPayload;
	}

	void SetCallback(UMounteaCallbackInventoryItemAction* Action)
	{
		CallbackAction = Action;
	}

	virtual bool InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		return IsValid(Payload);
	}

	virtual bool ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		auto* manager = GetTypedOuter<UMounteaInventoryUIComponent>();
		auto* queuePayload = NewObject<UMounteaJsonObject>();
		QueuedPayload = queuePayload;
		const bool enqueued = manager->EnqueueItemAction_Implementation(this, queuePayload);
		bDuplicateEnqueueRejected = !manager->EnqueueItemAction_Implementation(this, queuePayload);
		return enqueued;
	}

	virtual void ExecuteQueuedAction_Implementation(UObject* OptionalPayload) override
	{
		++CompletionCalls;
		CompletionPayload = OptionalPayload;
		CompletionAction = this;

		if (bReenterCallbacks)
		{
			auto* manager = GetTypedOuter<UMounteaInventoryUIComponent>();
			manager->CompleteQueuedAction_Implementation(this, OptionalPayload);
			manager->CancelQueuedAction_Implementation(this);
			CollectGarbage(RF_NoFlags);
			bQueuePayloadSurvivedDispatch = QueuedPayload.IsValid();
		}
	}

	virtual void CancelInventoryAction_Implementation() override
	{
		++CancellationCalls;

		if (bReenterCallbacks)
		{
			auto* manager = GetTypedOuter<UMounteaInventoryUIComponent>();
			manager->CancelQueuedAction_Implementation(this);
			manager->EmptyItemActionsQueue_Implementation();
			CollectGarbage(RF_NoFlags);
			bQueuePayloadSurvivedDispatch = QueuedPayload.IsValid();
		}
	}

	virtual void CleanupInventoryAction_Implementation() override
	{
		++CleanupCalls;
	}
};
