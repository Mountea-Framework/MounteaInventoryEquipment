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

#include "Components/MounteaInventoryComponent.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Engine/DataTable.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Helpers/MounteaJsonObject.h"
#include "Dom/JsonObject.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Tests/AutomationCommon.h"
#include "Misc/ScopeExit.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaConsumptionConfirmationTest, "Mountea.InventorySystem.Consumption.Confirmation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaConsumptionConfirmationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper world;
	if (!TestTrue(TEXT("Create consumption test world"), world.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	ON_SCOPE_EXIT
	{
		world.ForwardErrorMessages(this);
		world.DestroyTestWorld(true);
	};

	auto* actor = world.GetTestWorld()->SpawnActor<AActor>();
	auto* inventory = NewObject<UMounteaInventoryComponent>(actor);
	actor->AddInstanceComponent(inventory);
	inventory->RegisterComponent();
	auto* otherInventory = NewObject<UMounteaInventoryComponent>(actor);
	actor->AddInstanceComponent(otherInventory);
	otherInventory->RegisterComponent();
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 20;
	IMounteaAdvancedInventoryInterface::Execute_AddItemFromTemplate(inventory, itemTemplate, 10, 1.f);
	const auto items = IMounteaAdvancedInventoryInterface::Execute_GetAllItems(inventory);
	if (!TestEqual(TEXT("One consumable stack exists"), items.Num(), 1))
		return false;

	const FGuid itemGuid = items[0].GetGuid();
	auto* subject = UMounteaInventoryStatics::CreateItemActionPayload(inventory, itemGuid);
	const auto callbackClass = LoadClass<UMounteaCallbackInventoryItemAction>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Use/BP_ItemAction_ProcessConsumption.BP_ItemAction_ProcessConsumption_C"));
	if (!TestNotNull(TEXT("Load authored ProcessConsumption Blueprint"), callbackClass))
		return false;

	auto* configured = NewObject<UMounteaCallbackInventoryItemAction>(GetTransientPackage(), callbackClass);
	auto makeResponse = [&](bool Confirmed, int32 Quantity, UObject* ResponseInventory, FGuid ResponseGuid)
	{
		auto* response = NewObject<UMounteaJsonObject>();
		UMounteaJsonObject* result = nullptr;
		response->SetBoolField(TEXT("confirmed"), Confirmed, result);
		response->SetIntField(TEXT("quantity"), Quantity, result);
		response->SetGuidField(TEXT("itemGuid"), ResponseGuid, result);
		response->SetStringField(TEXT("modalType"), TEXT("Inventory.UseItem"), result);
		UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(response, TEXT("responseInitiator"), ResponseInventory, result);
		return response;
	};
	auto create = [&](UMounteaJsonObject* Response)
	{
		return UMounteaInventoryScriptableAction::CreateInvocation(inventory, configured, Response, subject);
	};
	auto quantity = [&]()
	{
		return IMounteaAdvancedInventoryInterface::Execute_FindItem(inventory, FInventoryItemSearchParams(itemGuid)).GetQuantity();
	};

	TestNull(TEXT("Cancellation cannot create a consumption executor"), create(makeResponse(false, 2, inventory, itemGuid)));
	TestNull(TEXT("Zero quantity rejected"), create(makeResponse(true, 0, inventory, itemGuid)));
	TestNull(TEXT("Negative quantity rejected"), create(makeResponse(true, -1, inventory, itemGuid)));
	TestNull(TEXT("Excess quantity rejected instead of clamped"), create(makeResponse(true, 11, inventory, itemGuid)));
	TestNull(TEXT("Different inventory rejected"), create(makeResponse(true, 2, otherInventory, itemGuid)));
	TestNull(TEXT("Different item rejected"), create(makeResponse(true, 2, inventory, FGuid::NewGuid())));
	auto* fractional = makeResponse(true, 2, inventory, itemGuid);
	UMounteaJsonObject* result = nullptr;
	fractional->SetFloatField(TEXT("quantity"), 2.5f, result);
	TestNull(TEXT("Fractional quantity rejected"), create(fractional));
	auto* nearInteger = makeResponse(true, 2, inventory, itemGuid);
	nearInteger->GetSharedJsonObject()->SetNumberField(TEXT("quantity"), 2. + 1.e-10);
	TestNull(TEXT("Fraction smaller than float precision rejected"), create(nearInteger));
	TestEqual(TEXT("Rejected responses preserve stack"), quantity(), 10);

	auto* valid = makeResponse(true, 3, inventory, itemGuid);
	auto* invocation = create(valid);
	if (!TestNotNull(TEXT("Confirmed response creates an initialized executor"), invocation))
		return false;

	// Changing the caller's response after initialization cannot retarget or resize the invocation.
	valid->SetIntField(TEXT("quantity"), 8, result);
	TestTrue(TEXT("Confirmed quantity consumed"), invocation->ExecuteInvocation());
	TestEqual(TEXT("Frozen quantity applied once"), quantity(), 7);
	TestFalse(TEXT("Duplicate invocation rejected"), invocation->ExecuteInvocation());
	TestFalse(TEXT("Direct event replay rejected"), invocation->ExecuteInventoryAction(valid));
	TestEqual(TEXT("Replay preserves quantity"), quantity(), 7);

	auto* stale = create(makeResponse(true, 6, inventory, itemGuid));
	if (!TestNotNull(TEXT("Delayed executor initially valid"), stale))
		return false;

	IMounteaAdvancedInventoryInterface::Execute_DecreaseItemQuantity(inventory, itemGuid, 3);
	TestFalse(TEXT("Quantity is revalidated at execution"), stale->ExecuteInvocation());
	TestEqual(TEXT("Stale quantity does not consume remainder"), quantity(), 4);
	// Provide isolated modal configuration so the queue tests do not depend on project assets.
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto originalGlobalUI = settings->GlobalUIConfig;
	const auto originalGlobal = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalUIConfig = originalGlobalUI;
		settings->GlobalConfig = originalGlobal;
	};
	auto* globalUI = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	auto* global = NewObject<UMounteaAdvancedInventoryGlobalConfig>();
	global->SetupDefaults();
	settings->GlobalUIConfig = globalUI;
	settings->GlobalConfig = global;
	auto* modalTable = NewObject<UDataTable>();
	modalTable->RowStruct = FMounteaModalsConfig::StaticStruct();
	modalTable->AddRow(TEXT("InventoryUseItem"), FMounteaModalsConfig());
	globalUI->ModalsData.Add(modalTable);

	const auto consumeClass = LoadClass<UMounteaSelectableInventoryItemAction>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Use/BP_ItemAction_Consume.BP_ItemAction_Consume_C"));
	if (!TestNotNull(TEXT("Load authored Consume Blueprint"), consumeClass))
		return false;

	auto* manager = NewObject<UMounteaInventoryUIComponent>();
	auto* consume = NewObject<UMounteaSelectableInventoryItemAction>(itemTemplate, consumeClass);
	itemTemplate->ItemActions.Add(consume);
	auto* failedOpen = UMounteaInventoryScriptableAction::CreateInvocation(manager, consume, subject, subject);
	if (!TestNotNull(TEXT("Authored Consume initializes"), failedOpen))
		return false;

	// This manager has no local player/HUD, so the real Blueprint must roll back failed presentation.
	TestFalse(TEXT("Modal opening failure reported"), failedOpen->ExecuteInvocation());
	TestTrue(TEXT("Opening failure rolls back queue"), manager->GetItemActionsQueue_Implementation().IsEmpty());
	TestFalse(TEXT("Opening failure finishes invocation"), failedOpen->IsPendingInvocation());
	TestEqual(TEXT("Opening failure preserves quantity"), quantity(), 4);

	auto* removed = create(makeResponse(true, 1, inventory, itemGuid));
	if (!TestNotNull(TEXT("Existing item initializes executor"), removed))
		return false;

	IMounteaAdvancedInventoryInterface::Execute_ClearInventory(inventory);
	TestFalse(TEXT("Removed target cannot be consumed"), removed->ExecuteInvocation());
	TestTrue(TEXT("Configured executor remains reusable"), configured->IsConfiguredAction());
	return true;
}

#endif
