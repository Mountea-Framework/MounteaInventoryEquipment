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

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "MounteaActionQueueTestProbe.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "Tests/AutomationCommon.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaActionQueueInvocationTest,
	"Mountea.Inventory.Actions.QueueInvocationLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaActionQueueInvocationTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UMounteaInventoryUIComponent> manager(NewObject<UMounteaInventoryUIComponent>());
	const TStrongObjectPtr<UMounteaActionQueueTestProbe> configured(NewObject<UMounteaActionQueueTestProbe>(manager.Get()));
	const TStrongObjectPtr<UMounteaJsonObject> input(NewObject<UMounteaJsonObject>());
	configured->ConfiguredValue = 42;
	auto* configuredCallback = NewObject<UMounteaActionQueueCallbackTestProbe>(configured.Get());
	configuredCallback->ConfiguredValue = 13;
	configured->SetCallback(configuredCallback);
	input->GetSharedJsonObject()->SetStringField(TEXT("Subject"), TEXT("First"));

	auto create = [&]()
	{
		return Cast<UMounteaActionQueueTestProbe>(UMounteaInventoryScriptableAction::CreateInvocation(manager.Get(), configured.Get(), input.Get(), input.Get()));
	};

	auto nested = MakeShared<FJsonObject>();
	nested->SetNumberField(TEXT("quantity"), 1);
	input->GetSharedJsonObject()->SetObjectField(TEXT("details"), nested);
	auto* first = create();
	nested->SetNumberField(TEXT("quantity"), 2);
	input->GetSharedJsonObject()->SetStringField(TEXT("Subject"), TEXT("Second"));
	auto* second = create();
	if (!TestNotNull(TEXT("First invocation initializes"), first) || !TestNotNull(TEXT("Second invocation initializes"), second))
		return false;

	TestTrue(TEXT("Activations have independent identity"), first != second && first != configured.Get());
	TestEqual(TEXT("Configured editable value is copied"), first->ConfiguredValue, 42);
	TestTrue(TEXT("Callback subobjects have independent runtime identity"),
		first->GetCallbackItemAction() != configuredCallback && second->GetCallbackItemAction() != configuredCallback &&
		first->GetCallbackItemAction() != second->GetCallbackItemAction());
	const auto* firstCallback = Cast<UMounteaActionQueueCallbackTestProbe>(first->GetCallbackItemAction());
	if (!TestNotNull(TEXT("Invocation copies the configured callback subclass"), firstCallback))
		return false;
	TestEqual(TEXT("Nested callback editable value is copied"), firstCallback->ConfiguredValue, 13);
	TestEqual(TEXT("First context is an independent snapshot"), first->GetContext()->GetSharedJsonObject()->GetStringField(TEXT("Subject")), FString(TEXT("First")));
	TestEqual(TEXT("Second context reflects its own activation"), second->GetContext()->GetSharedJsonObject()->GetStringField(TEXT("Subject")), FString(TEXT("Second")));
	TestEqual(TEXT("Nested JSON is copied independently"), first->GetContext()->GetSharedJsonObject()->GetObjectField(TEXT("details"))->GetIntegerField(TEXT("quantity")), 1);
	if (!TestNotNull(TEXT("Captured subject exists"), first->GetInvocationSubject()))
		return false;
	TestTrue(TEXT("Captured subject is independent of the mutable execution payload"), first->GetInvocationSubject() != first->GetContext());
	TestEqual(TEXT("Captured subject keeps its original nested data"), first->GetInvocationSubject()->GetSharedJsonObject()->GetObjectField(TEXT("details"))->GetIntegerField(TEXT("quantity")), 1);
	TestTrue(TEXT("First activation queues"), first->ExecuteInvocation());
	TestTrue(TEXT("Second activation queues independently"), second->ExecuteInvocation());
	TestTrue(TEXT("A duplicate enqueue is rejected"), first->bDuplicateEnqueueRejected && second->bDuplicateEnqueueRejected);
	TestFalse(TEXT("Configured actions cannot enter the runtime queue"), manager->EnqueueItemAction_Implementation(configured.Get(), nullptr));
	TestEqual(TEXT("Both pending actions are retained"), manager->GetItemActionsQueue_Implementation().Num(), 2);

	const TWeakObjectPtr<UMounteaActionQueueTestProbe> firstWeak(first);
	const TWeakObjectPtr<UMounteaActionQueueTestProbe> secondWeak(second);
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	if (!TestTrue(TEXT("Reflected queue retains both actions through GC"), firstWeak.IsValid() && secondWeak.IsValid()))
		return false;
	TestTrue(TEXT("Queue retains optional payload objects through GC"), first->QueuedPayload.IsValid() && second->QueuedPayload.IsValid());

	const TStrongObjectPtr<UMounteaActionQueueTestProbe> firstGuard(first);
	const TStrongObjectPtr<UMounteaActionQueueTestProbe> secondGuard(second);
	first->bReenterCallbacks = true;
	manager->CompleteQueuedAction_Implementation(first, first->GetContext());
	TestEqual(TEXT("Completion uses runtime invocation identity"), first->CompletionAction.Get(), first);
	TestEqual(TEXT("Completion callback executes once despite reentry"), first->CompletionCalls, 1);
	TestEqual(TEXT("Completion cleans up once"), first->CleanupCalls, 1);
	TestEqual(TEXT("Completion does not cancel"), first->CancellationCalls, 0);
	TestTrue(TEXT("Removed queue payload survives completion dispatch GC"), first->bQueuePayloadSurvivedDispatch);
	TestNull(TEXT("Completed invocation releases context"), first->GetContext());
	TestNull(TEXT("Completion releases the captured subject"), first->GetInvocationSubject());
	TestEqual(TEXT("Completing one invocation preserves the other"), manager->GetItemActionsQueue_Implementation().Num(), 1);
	TestTrue(TEXT("Other invocation remains pending"), second->IsPendingInvocation());
	manager->CompleteQueuedAction_Implementation(first, nullptr);
	manager->CancelQueuedAction_Implementation(first);
	TestEqual(TEXT("Stale completion is ignored"), first->CompletionCalls, 1);
	TestFalse(TEXT("Finished invocation cannot be reactivated"), first->ExecuteInvocation());

	second->bReenterCallbacks = true;
	manager->CancelQueuedAction_Implementation(second);
	TestEqual(TEXT("Cancel callback executes once despite reentry"), second->CancellationCalls, 1);
	TestEqual(TEXT("Cancelled invocation cleans up once"), second->CleanupCalls, 1);
	TestEqual(TEXT("Cancel never executes completion"), second->CompletionCalls, 0);
	TestTrue(TEXT("Removed queue payload survives cancellation dispatch GC"), second->bQueuePayloadSurvivedDispatch);
	TestNull(TEXT("Cancelled invocation releases context"), second->GetContext());
	TestNull(TEXT("Cancellation releases the captured subject"), second->GetInvocationSubject());

	const TStrongObjectPtr<UMounteaActionQueueTestProbe> third(create());
	const TStrongObjectPtr<UMounteaActionQueueTestProbe> fourth(create());
	if (!TestTrue(TEXT("Configured action supports later activation"), third.IsValid() && fourth.IsValid()))
		return false;
	third->ExecuteInvocation();
	fourth->ExecuteInvocation();
	third->bReenterCallbacks = true;
	fourth->bReenterCallbacks = true;
	manager->EmptyItemActionsQueue_Implementation();
	manager->EmptyItemActionsQueue_Implementation();
	TestEqual(TEXT("Reset cancels each pending action once"), third->CancellationCalls + fourth->CancellationCalls, 2);
	TestEqual(TEXT("Reset cleans up each pending action once"), third->CleanupCalls + fourth->CleanupCalls, 2);
	TestTrue(TEXT("Reset retains every payload throughout callback GC"), third->bQueuePayloadSurvivedDispatch && fourth->bQueuePayloadSurvivedDispatch);
	TestTrue(TEXT("Reset empties the queue"), manager->GetItemActionsQueue_Implementation().IsEmpty());
	TestTrue(TEXT("Configured action remains reusable and unmodified"), configured->IsConfiguredAction() && configured->GetContext() == nullptr && configured->CleanupCalls == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaActionQueueTeardownTest,
	"Mountea.Inventory.Actions.QueueTeardown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaActionQueueTeardownTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper world;
	if (!world.CreateTestWorld(EWorldType::GamePreview))
	{
		world.ForwardErrorMessages(this);
		return false;
	}

	auto* actor = world.GetTestWorld()->SpawnActor<AActor>();
	const TStrongObjectPtr<UMounteaActionQueueManagerTestProbe> manager(NewObject<UMounteaActionQueueManagerTestProbe>(actor));
	actor->AddInstanceComponent(manager.Get());
	manager->RegisterComponent();
	manager->BeginPlay();
	if (!TestTrue(TEXT("Queue manager is registered and playing"), manager->HasBegunPlay()))
		return false;

	const TStrongObjectPtr<UMounteaActionQueueTestProbe> configured(NewObject<UMounteaActionQueueTestProbe>(manager.Get()));
	const TStrongObjectPtr<UMounteaJsonObject> input(NewObject<UMounteaJsonObject>());
	const TStrongObjectPtr<UMounteaActionQueueTestProbe> pending(Cast<UMounteaActionQueueTestProbe>(
		UMounteaInventoryScriptableAction::CreateInvocation(manager.Get(), configured.Get(), input.Get())));
	if (!TestTrue(TEXT("Teardown invocation initializes and queues"), pending.IsValid() && pending->ExecuteInvocation()))
		return false;

	pending->bReenterCallbacks = true;
	manager->EndPlay(EEndPlayReason::EndPlayInEditor);
	TestEqual(TEXT("Teardown cancels once"), pending->CancellationCalls, 1);
	TestEqual(TEXT("Teardown cleans up once"), pending->CleanupCalls, 1);
	TestTrue(TEXT("Teardown keeps payload alive during cancellation GC"), pending->bQueuePayloadSurvivedDispatch);
	TestTrue(TEXT("Teardown drains queue"), manager->GetItemActionsQueue_Implementation().IsEmpty());
	manager->CancelQueuedAction_Implementation(pending.Get());
	manager->EmptyItemActionsQueue_Implementation();
	TestEqual(TEXT("Later stale teardown requests do not cancel again"), pending->CancellationCalls, 1);

	const TStrongObjectPtr<UMounteaActionQueueTestProbe> later(Cast<UMounteaActionQueueTestProbe>(
		UMounteaInventoryScriptableAction::CreateInvocation(manager.Get(), configured.Get(), input.Get())));
	TestFalse(TEXT("Ended manager rejects new pending actions"), later->ExecuteInvocation());
	TestEqual(TEXT("Rejected activation cleans up synchronously"), later->CleanupCalls, 1);
	world.DestroyTestWorld(false);
	world.ForwardErrorMessages(this);
	return true;
}

#endif
