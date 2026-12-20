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

#include "Blueprint/UserWidget.h"
#include "Components/MounteaInventoryPickupComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "MounteaPickupTestProbe.h"
#include "GameFramework/PlayerController.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventoryPickupStatics.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"
#include "Subsystems/MounteaAdvancedInventoryUISubsystem.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"
#include "Widgets/Modals/MounteaAdvancedInventoryModalBaseWidget.h"
#include "Widgets/Modals/MounteaAdvancedInventoryModalContentBaseWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaDropModalTest, "Mountea.InventorySystem.Drop.V3ModalDispatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaDropModalTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create isolated modal world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start isolated modal world"), testWorld.BeginPlayInTestWorld()))
		return false;

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousGlobal = settings->GlobalConfig;
	const auto previousUI = settings->GlobalUIConfig;
	const auto previousInventory = settings->AdvancedInventorySettingsConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalConfig = previousGlobal;
		settings->GlobalUIConfig = previousUI;
		settings->AdvancedInventorySettingsConfig = previousInventory;
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	const auto wrapperClass = LoadClass<UUserWidget>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/WBP/V3/Wrapper/WBP_V3_Wrapper.WBP_V3_Wrapper_C"));
	const auto modalClass = LoadClass<UUserWidget>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/WBP/V3/Overlays/WBP_V3_ModalHost.WBP_V3_ModalHost_C"));
	const auto quantityClass = LoadClass<UUserWidget>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/WBP/V3/Overlays/WBP_V3_ModalContent_QuantitySlider.WBP_V3_ModalContent_QuantitySlider_C"));
	const auto dropClass = LoadClass<UMounteaSelectableInventoryItemAction>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Drop/BP_ItemAction_Drop.BP_ItemAction_Drop_C"));
	if (!TestNotNull(TEXT("Load authored V3 wrapper"), wrapperClass) ||
		!TestNotNull(TEXT("Load authored V3 modal host"), modalClass) ||
		!TestNotNull(TEXT("Load authored V3 quantity content"), quantityClass) ||
		!TestNotNull(TEXT("Load authored Drop action"), dropClass))
		return false;

	// Retain the project's theme and input mappings, but isolate every modified setting.
	auto* originalUI = previousUI.LoadSynchronous();
	if (!TestNotNull(TEXT("Global UI configuration exists"), originalUI))
		return false;
	auto* ui = DuplicateObject<UMounteaAdvancedInventoryGlobalUIConfig>(originalUI, GetTransientPackage());
	ui->ModalWindowWidgetClass = modalClass;
	FMounteaModalDefinition definition;
	definition.WidgetClass = quantityClass;
	ui->Modals.Add(TEXT("Inventory.DropItem"), definition);
	auto* table = NewObject<UDataTable>();
	table->RowStruct = FMounteaModalsConfig::StaticStruct();
	table->AddRow(TEXT("InventoryDropItem"), FMounteaModalsConfig());
	ui->ModalsData.Empty();
	ui->ModalsData.Add(table);
	settings->GlobalUIConfig = ui;
	auto* global = NewObject<UMounteaAdvancedInventoryGlobalConfig>();
	global->SetupDefaults();
	settings->GlobalConfig = global;
	auto* inventoryConfig = NewObject<UMounteaAdvancedInventorySettingsConfig>();
	auto* dropConfig = NewObject<UMounteaInventoryDropConfig>();
	dropConfig->SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	inventoryConfig->TemplatesConfig.Add(TEXT("ItemDropConfig"), dropConfig);
	settings->AdvancedInventorySettingsConfig = inventoryConfig;

	auto* world = testWorld.GetTestWorld();
	auto* player = NewObject<ULocalPlayer>(GEngine);
	// Initialize real local-player subsystems without adding a viewport or touching the editor's players.
	player->PlayerAdded(nullptr, player->GetControllerId());
	ON_SCOPE_EXIT
	{
		player->PlayerRemoved();
	};
	auto* controller = world->SpawnActor<APlayerController>();
	controller->SetPlayer(player);
	// The started preview world registers this controller during initialization.
	auto* hud = player->GetSubsystem<UMounteaAdvancedInventorySharedHUDSubsystem>();
	if (!TestNotNull(TEXT("Create isolated shared HUD subsystem"), hud))
		return false;
	auto* wrapper = CreateWidget<UUserWidget>(world, wrapperClass);
	if (!TestNotNull(TEXT("Create authored wrapper"), wrapper))
		return false;
	wrapper->SetOwningPlayer(controller);
	if (!TestTrue(TEXT("Wrapper resolves its isolated local player for focus"), wrapper->GetOwningPlayer() == controller))
		return false;
	auto* wrapperProperty = FindFProperty<FObjectPropertyBase>(hud->GetClass(), TEXT("SharedUserInterface"));
	auto* modalProperty = FindFProperty<FObjectPropertyBase>(wrapperClass, TEXT("ModalWidget"));
	if (!TestNotNull(TEXT("HUD wrapper fixture property"), wrapperProperty) ||
		!TestNotNull(TEXT("Authored wrapper active modal property"), modalProperty))
		return false;
	wrapperProperty->SetObjectPropertyValue_InContainer(hud, wrapper);
	IMounteaInventorySystemWrapperWidgetInterface::Execute_InitializeWrapperWidget(wrapper, hud);
	auto activeModal = [&]()
	{
		return Cast<UMounteaAdvancedInventoryModalBaseWidget>(modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	};

	auto* inventory = NewObject<UMounteaInventoryComponent>(controller);
	controller->AddInstanceComponent(inventory);
	inventory->RegisterComponent();
	auto* manager = NewObject<UMounteaInventoryUIComponent>(controller);
	controller->AddInstanceComponent(manager);
	manager->RegisterComponent();
	manager->SetParentInventory_Implementation(inventory);
	auto* uiSubsystem = player->GetSubsystem<UMounteaAdvancedInventoryUISubsystem>();
	if (!TestNotNull(TEXT("Create isolated inventory UI subsystem"), uiSubsystem))
		return false;
	uiSubsystem->RegisterInventoryUIManager(manager);
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 20;
	itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
	auto* drop = NewObject<UMounteaSelectableInventoryItemAction>(itemTemplate, dropClass);
	itemTemplate->ItemActions.Add(drop);
	UMounteaInventoryStatics::AddItemFromTemplate(inventory, itemTemplate, 10);
	const auto items = UMounteaInventoryStatics::GetAllItems(inventory);
	if (!TestEqual(TEXT("One source stack exists"), items.Num(), 1))
		return false;
	const FGuid guid = items[0].GetGuid();
	auto* subject = UMounteaInventoryStatics::CreateItemActionPayload(inventory, guid);
	TestTrue(TEXT("Authored Drop action permits an actor implementing the pickup contract"), drop->IsAllowed(subject));
	itemTemplate->SpawnActor = AActor::StaticClass();
	TestFalse(TEXT("Authored Drop action disables a plain actor class"), drop->IsAllowed(subject));
	itemTemplate->SpawnActor.Reset();
	TestFalse(TEXT("Authored Drop action disables an unset actor class"), drop->IsAllowed(subject));
	itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
	auto create = [&]()
	{
		return UMounteaInventoryScriptableAction::CreateInvocation(manager, drop, subject, subject);
	};
	auto quantity = [&]()
	{
		return UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).GetQuantity();
	};
	auto pendingCount = [&]()
	{
		return manager->GetItemActionsQueue_Implementation().Num();
	};
	TArray<AActor*> spawns;
	const auto listener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* Actor)
	{
		if (Actor->IsA<AMounteaPickupTestProbe>())
			spawns.Add(Actor);
	}));
	ON_SCOPE_EXIT
	{
		manager->EmptyItemActionsQueue_Implementation();
		world->RemoveOnActorSpawnedHandler(listener);
	};

	auto* invocation = create();
	if (!TestNotNull(TEXT("Drop initializes"), invocation) ||
		!TestTrue(TEXT("Drop dispatches through shared HUD and V3 wrapper"), invocation->ExecuteInvocation()))
		return false;
	auto* modal = activeModal();
	if (!TestNotNull(TEXT("Wrapper mounts a native modal host"), modal))
		return false;
	auto* content = Cast<UMounteaAdvancedInventoryModalContentBaseWidget>(modal->CurrentModalContentWidget);
	if (!TestNotNull(TEXT("Authored quantity content is created"), content))
		return false;
	TestTrue(TEXT("Host and content receive the identical JSON object"), IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalMessage(modal) == content->IncomingPayload);
	TestTrue(TEXT("Modal retains the initiating inventory"), IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalInitiator(modal) == inventory);
	auto* request = Cast<UMounteaJsonObject>(IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalMessage(modal));
	if (!TestNotNull(TEXT("Drop request remains JSON through wrapper dispatch"), request))
		return false;
	TSoftObjectPtr<UObject> capturedAction;
	FGuid capturedGuid;
	FString capturedType;
	TestTrue(TEXT("Request retains the queued action field"), UMounteaAdvancedInventoryJsonStatics::GetSoftObjectJsonField(request, TEXT("action"), capturedAction));
	TestTrue(TEXT("Request retains exactly the Drop invocation"), capturedAction.Get() == invocation);
	TestTrue(TEXT("Request retains item identity field"), request->GetGuidField(TEXT("itemGuid"), capturedGuid));
	TestEqual(TEXT("Request targets the source stack"), capturedGuid, guid);
	TestTrue(TEXT("Request retains modal type field"), request->GetStringField(TEXT("modalType"), capturedType));
	TestEqual(TEXT("Request uses Drop modal type"), capturedType, FString(TEXT("Inventory.DropItem")));
	TestEqual(TEXT("Mounted Drop owns one pending queue entry"), pendingCount(), 1);
	TestEqual(TEXT("Presentation does not drop units"), quantity(), 10);

	auto* busy = create();
	if (!TestNotNull(TEXT("Second Drop initializes while first is pending"), busy))
		return false;
	TestTrue(TEXT("Second Drop dispatches its modal request"), busy->ExecuteInvocation());
	TestFalse(TEXT("Wrapper cancels the second request while busy"), busy->IsPendingInvocation());
	TestEqual(TEXT("Busy rejection preserves original queue entry"), pendingCount(), 1);
	TestTrue(TEXT("Busy rejection preserves original modal"), activeModal() == modal);

	const auto confirmTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.Input.Global.Confirm"));
	const auto backTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.Input.Global.Back"));
	FMounteaWidgetInputPayload input;
	input.bBoolValue = true;
	input.InputKey = EMounteaWidgetInputKey::Key;
	auto* selectedQuantity = FindFProperty<FIntProperty>(quantityClass, TEXT("SelectedQuantity"));
	if (!TestNotNull(TEXT("Quantity slider exposes SelectedQuantity"), selectedQuantity))
		return false;
	selectedQuantity->SetPropertyValue_InContainer(content, 3);
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(modal, confirmTag, input, 0.f);
	TestEqual(TEXT("Confirm removes exactly the selected quantity"), quantity(), 7);
	TestEqual(TEXT("Confirm clears pending queue"), pendingCount(), 0);
	TestFalse(TEXT("Confirmed invocation is no longer pending"), invocation->IsPendingInvocation());
	TestNull(TEXT("Confirm clears wrapper modal reference"), activeModal());
	if (!TestEqual(TEXT("Confirm spawns exactly one dropped actor"), spawns.Num(), 1))
		return false;
	auto* stack = spawns[0]->FindComponentByClass<UMounteaInventoryPickupComponent>();
	if (!TestNotNull(TEXT("Confirmed actor carries dropped stack"), stack))
		return false;
	TestEqual(TEXT("Actor carries selected three units"), UMounteaInventoryPickupStatics::GetPickupItem(stack).GetQuantity(), 3);
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(modal, confirmTag, input, 0.f);
	TestEqual(TEXT("Repeated confirm cannot spawn another actor"), spawns.Num(), 1);
	TestEqual(TEXT("Repeated confirm preserves remaining units"), quantity(), 7);

	auto* cancelled = create();
	if (!TestNotNull(TEXT("Subsequent Drop initializes"), cancelled) ||
		!TestTrue(TEXT("Wrapper accepts a new Drop after confirmation"), cancelled->ExecuteInvocation()) ||
		!TestNotNull(TEXT("Cancellation modal mounted"), activeModal()))
		return false;
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(activeModal(), backTag, input, 0.f);
	TestEqual(TEXT("Cancel preserves inventory quantity"), quantity(), 7);
	TestEqual(TEXT("Cancel spawns no actor"), spawns.Num(), 1);
	TestEqual(TEXT("Cancel clears pending queue"), pendingCount(), 0);
	TestFalse(TEXT("Cancelled invocation is no longer pending"), cancelled->IsPendingInvocation());
	TestNull(TEXT("Cancel clears wrapper modal reference"), activeModal());

	ui->ModalWindowWidgetClass.Reset();
	auto* failed = create();
	if (!TestNotNull(TEXT("Drop initializes before presentation failure"), failed))
		return false;
	TestTrue(TEXT("Drop dispatches even when the host class is missing"), failed->ExecuteInvocation());
	TestEqual(TEXT("Presentation failure rolls back pending queue"), pendingCount(), 0);
	TestFalse(TEXT("Failed invocation is no longer pending"), failed->IsPendingInvocation());
	TestNull(TEXT("Presentation failure mounts no modal"), activeModal());
	TestEqual(TEXT("Presentation failure preserves inventory"), quantity(), 7);
	TestEqual(TEXT("Presentation failure spawns no actor"), spawns.Num(), 1);

	ui->ModalWindowWidgetClass = modalClass;
	ui->Modals.FindChecked(TEXT("Inventory.DropItem")).WidgetClass.Reset();
	auto* missingContent = create();
	if (!TestNotNull(TEXT("Drop initializes before content creation failure"), missingContent))
		return false;
	TestTrue(TEXT("Drop dispatches even when the content class is missing"), missingContent->ExecuteInvocation());
	TestEqual(TEXT("Content creation failure rolls back pending queue"), pendingCount(), 0);
	TestFalse(TEXT("Content creation failure finishes invocation"), missingContent->IsPendingInvocation());
	TestNull(TEXT("Content creation failure mounts no empty modal"), activeModal());
	TestEqual(TEXT("Content creation failure preserves inventory"), quantity(), 7);
	TestEqual(TEXT("Content creation failure spawns no actor"), spawns.Num(), 1);

	// Consume shares the wrapper dispatch path while retaining its own modal configuration and callback.
	const auto consumeClass = LoadClass<UMounteaSelectableInventoryItemAction>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Use/BP_ItemAction_Consume.BP_ItemAction_Consume_C"));
	if (!TestNotNull(TEXT("Load authored Consume action"), consumeClass))
		return false;
	ui->Modals.Add(TEXT("Inventory.UseItem"), definition);
	table->AddRow(TEXT("InventoryUseItem"), FMounteaModalsConfig());
	auto* consume = NewObject<UMounteaSelectableInventoryItemAction>(itemTemplate, consumeClass);
	itemTemplate->ItemActions.Add(consume);
	auto createConsume = [&]()
	{
		return UMounteaInventoryScriptableAction::CreateInvocation(manager, consume, subject, subject);
	};

	auto* cancelledConsume = createConsume();
	if (!TestNotNull(TEXT("Consume initializes"), cancelledConsume) ||
		!TestTrue(TEXT("Consume dispatches through shared HUD and V3 wrapper"), cancelledConsume->ExecuteInvocation()) ||
		!TestNotNull(TEXT("Consume quantity modal mounted"), activeModal()))
		return false;
	TestEqual(TEXT("Consume presentation queues one invocation"), pendingCount(), 1);
	TestTrue(TEXT("Presented Consume invocation remains pending"), cancelledConsume->IsPendingInvocation());
	TestEqual(TEXT("Consume presentation preserves quantity"), quantity(), 7);
	auto* consumeRequest = Cast<UMounteaJsonObject>(IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalMessage(activeModal()));
	if (!TestNotNull(TEXT("Consume request remains JSON through dispatch"), consumeRequest))
		return false;
	TestTrue(TEXT("Consume request retains modal type field"), consumeRequest->GetStringField(TEXT("modalType"), capturedType));
	TestEqual(TEXT("Consume retains its original modal type"), capturedType, FString(TEXT("Inventory.UseItem")));
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(activeModal(), backTag, input, 0.f);
	TestEqual(TEXT("Consume cancellation preserves quantity"), quantity(), 7);
	TestEqual(TEXT("Consume cancellation clears queue"), pendingCount(), 0);
	TestFalse(TEXT("Cancelled Consume is no longer pending"), cancelledConsume->IsPendingInvocation());
	TestNull(TEXT("Consume cancellation clears modal"), activeModal());
	TestEqual(TEXT("Consume cancellation spawns no actor"), spawns.Num(), 1);

	auto* confirmedConsume = createConsume();
	if (!TestNotNull(TEXT("Consume initializes again after cancellation"), confirmedConsume) ||
		!TestTrue(TEXT("Consume reopens quantity modal"), confirmedConsume->ExecuteInvocation()) ||
		!TestNotNull(TEXT("Consume confirmation modal mounted"), activeModal()))
		return false;
	auto* consumeContent = Cast<UMounteaAdvancedInventoryModalContentBaseWidget>(activeModal()->CurrentModalContentWidget);
	if (!TestNotNull(TEXT("Consume uses authored quantity content"), consumeContent))
		return false;
	TestTrue(TEXT("Consume host and content share the exact request"), IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetModalMessage(activeModal()) == consumeContent->IncomingPayload);
	TestEqual(TEXT("Consume confirmation waits in queue"), pendingCount(), 1);
	TestEqual(TEXT("Reopening Consume preserves quantity"), quantity(), 7);
	selectedQuantity->SetPropertyValue_InContainer(consumeContent, 2);
	IMounteaInventoryGenericWidgetInterface::Execute_ConsumeUIInput(activeModal(), confirmTag, input, 0.f);
	TestEqual(TEXT("Consume confirmation consumes exactly two selected units"), quantity(), 5);
	TestEqual(TEXT("Consume confirmation clears queue"), pendingCount(), 0);
	TestFalse(TEXT("Confirmed Consume is no longer pending"), confirmedConsume->IsPendingInvocation());
	TestNull(TEXT("Consume confirmation clears modal"), activeModal());
	TestEqual(TEXT("Consume confirmation spawns no dropped actor"), spawns.Num(), 1);
	return true;
}

#endif
