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

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Helpers/MounteaJsonObject.h"
#include "Misc/ScopeExit.h"
#include "MounteaModalLifecycleTestProbe.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaModalLifecycleTest, "Mountea.InventorySystem.Modal.ChildLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaModalLifecycleTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create isolated modal world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start isolated modal world"), testWorld.BeginPlayInTestWorld()))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* world = testWorld.GetTestWorld();
	auto createHost = [world]()
	{
		auto* host = CreateWidget<UMounteaModalLifecycleTestHost>(world, UMounteaModalLifecycleTestHost::StaticClass());
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_InitializeModalRequest(host, nullptr, nullptr);
		FMounteaChildModalWindowBinding added;
		added.BindDynamic(host, &UMounteaModalLifecycleTestHost::RecordAdded);
		UMounteaInventoryModalStatics::BindToOnChildModalWindowAdded(host, added);
		FMounteaChildModalWindowBinding removed;
		removed.BindDynamic(host, &UMounteaModalLifecycleTestHost::RecordRemoved);
		UMounteaInventoryModalStatics::BindToOnChildModalWindowRemoved(host, removed);
		FMounteaModalConfirmedBinding confirmed;
		confirmed.BindDynamic(host, &UMounteaModalLifecycleTestHost::RecordConfirmed);
		UMounteaInventoryModalStatics::BindToOnModalConfirmed(host, confirmed);
		FMounteaModalCancelledBinding cancelled;
		cancelled.BindDynamic(host, &UMounteaModalLifecycleTestHost::RecordCancelled);
		UMounteaInventoryModalStatics::BindToOnModalCancelled(host, cancelled);
		return host;
	};
	auto addContent = [world](UObject* Host)
	{
		auto* content = CreateWidget<UMounteaModalLifecycleTestContent>(world, UMounteaModalLifecycleTestContent::StaticClass());
		UMounteaInventoryModalStatics::AddModalContentToModalWindow(Host, content, nullptr);
		return content;
	};
	auto* root = createHost();
	auto* child = createHost();
	auto* grandchild = createHost();
	auto* rootContent = addContent(root);
	auto* childContent = addContent(child);
	auto* grandchildContent = addContent(grandchild);
	TestTrue(TEXT("Content resolves host without presentation"), UMounteaInventoryModalStatics::GetModalHost(rootContent) == root);
	TestTrue(TEXT("Root accepts one child"), UMounteaInventoryModalStatics::AddChildModalWindow(root, child));
	TestFalse(TEXT("Child suspends parent content"), rootContent->GetIsEnabled());
	TestTrue(TEXT("Host remains enabled"), root->GetIsEnabled());
	TestTrue(TEXT("Child accepts nested child"), UMounteaInventoryModalStatics::AddChildModalWindow(child, grandchild));
	TestFalse(TEXT("Ownership cycles are rejected"), UMounteaInventoryModalStatics::AddChildModalWindow(grandchild, root));
	TestFalse(TEXT("A second direct child is rejected"), UMounteaInventoryModalStatics::AddChildModalWindow(root, createHost()));
	TestTrue(TEXT("Parent lookup returns explicit owner"), UMounteaInventoryModalStatics::GetParentModalWindow(child) == root);

	FMounteaWidgetInputPayload input;
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(root, FGameplayTag(), input, 0.f);
	TestEqual(TEXT("Root content receives no input under a child"), rootContent->InputCount, 0);
	TestEqual(TEXT("Intermediate content receives no input"), childContent->InputCount, 0);
	TestEqual(TEXT("Deepest child receives input exclusively"), grandchildContent->InputCount, 1);
	TestTrue(TEXT("Child cancellation is accepted"), UMounteaInventoryModalStatics::CancelModalWindow(child));
	TestEqual(TEXT("Descendant cancelled once"), grandchild->CancelledCount, 1);
	TestEqual(TEXT("Child cancelled once"), child->CancelledCount, 1);
	TestEqual(TEXT("Child cleanup reaches content without a rendered tree"), childContent->RemoveCount, 1);
	TestTrue(TEXT("Content retains host during explicit cleanup"), childContent->HadHostDuringRemoval);
	TestNull(TEXT("Released content no longer owns host"), UMounteaInventoryModalStatics::GetModalHost(childContent));
	TestTrue(TEXT("Root remains active after child close"), IMounteaAdvancedInventoryModalWidgetInterface::Execute_IsModalActive(root));
	TestTrue(TEXT("Root enabled state is restored"), rootContent->GetIsEnabled());
	TestEqual(TEXT("Root records one attachment"), root->AddedCount, 1);
	TestEqual(TEXT("Root records one removal"), root->RemovedCount, 1);
	TestFalse(TEXT("Repeated cancellation is ignored"), UMounteaInventoryModalStatics::CancelModalWindow(child));
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(root, FGameplayTag(), input, 0.f);
	TestEqual(TEXT("Root input resumes after child closes"), rootContent->InputCount, 1);

	auto* confirmedChild = createHost();
	auto* confirmedContent = addContent(confirmedChild);
	rootContent->SetIsEnabled(false);
	TestTrue(TEXT("Parent accepts replacement after removal"), UMounteaInventoryModalStatics::AddChildModalWindow(root, confirmedChild));
	confirmedContent->OnModalContentConfirmed.Broadcast(nullptr);
	TestEqual(TEXT("Confirmation event executes once"), confirmedChild->ConfirmationEventCount, 1);
	TestEqual(TEXT("Confirmation delegate executes once despite reentrancy"), confirmedChild->ConfirmedCount, 1);
	TestFalse(TEXT("Previously disabled parent content remains disabled"), rootContent->GetIsEnabled());
	TestEqual(TEXT("Confirmation never cancels child"), confirmedChild->CancelledCount, 0);

	auto* reentrantChild = createHost();
	auto* reentrantContent = addContent(reentrantChild);
	reentrantChild->CancelParentDuringConfirmation = true;
	TestTrue(TEXT("Attach reentrant child"), UMounteaInventoryModalStatics::AddChildModalWindow(root, reentrantChild));
	reentrantContent->OnModalContentConfirmed.Broadcast(nullptr);
	TestEqual(TEXT("Reentrant child confirms once"), reentrantChild->ConfirmedCount, 1);
	TestEqual(TEXT("Reentrant parent cancellation completes once child finishes"), root->CancelledCount, 1);
	TestEqual(TEXT("Root content receives one explicit removal"), rootContent->RemoveCount, 1);
	TestFalse(TEXT("Root no longer active"), IMounteaAdvancedInventoryModalWidgetInterface::Execute_IsModalActive(root));
	TestNull(TEXT("Root retains no child after reentrant close"), UMounteaInventoryModalStatics::GetChildModalWindow(root));

	UObject* message = rootContent;
	UObject* initiator = world;
	auto* generic = CreateWidget<UMounteaModalLifecycleTestHost>(world, UMounteaModalLifecycleTestHost::StaticClass());
	IMounteaAdvancedInventoryModalWidgetInterface::Execute_InitializeModalRequest(generic, message, initiator);
	IMounteaAdvancedInventoryModalWidgetInterface::Execute_InitializeModalRequest(generic, nullptr, nullptr);
	TestTrue(TEXT("Non-JSON request identity survives duplicate initialization"), UMounteaInventoryModalStatics::GetModalMessage(generic) == message);
	TestTrue(TEXT("Original initiator survives duplicate initialization"), UMounteaInventoryModalStatics::GetModalInitiator(generic) == initiator);
	UMounteaInventoryModalStatics::CancelModalWindow(generic);

	auto* deferred = CreateWidget<UMounteaModalLifecycleTestHost>(world, UMounteaModalLifecycleTestHost::StaticClass());
	IMounteaAdvancedInventoryModalWidgetInterface::Execute_InitializeModalRequest(deferred, nullptr, initiator);
	auto* firstPayload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObject(deferred);
	auto* firstContent = CreateWidget<UMounteaModalLifecycleTestContent>(world, UMounteaModalLifecycleTestContent::StaticClass());
	UMounteaInventoryModalStatics::AddModalContentToModalWindow(deferred, firstContent, firstPayload);
	TestTrue(TEXT("Content supplies the first request to an empty host"), UMounteaInventoryModalStatics::GetModalMessage(deferred) == firstPayload);
	TestTrue(TEXT("An empty host preserves the initiator fallback"), UMounteaInventoryModalStatics::GetModalInitiator(deferred) == initiator);
	UMounteaInventoryModalStatics::CancelModalWindow(deferred);
	return true;
}

#endif
