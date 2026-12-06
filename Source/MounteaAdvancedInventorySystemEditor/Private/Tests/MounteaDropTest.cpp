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

#include "Components/BoxComponent.h"
#include "Components/MounteaDroppedItemComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Helpers/MounteaJsonObject.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaDropTest, "Mountea.InventorySystem.Drop.PlacementAndConfirmation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaDropTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create drop world"), testWorld.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->AdvancedInventorySettingsConfig;
	ON_SCOPE_EXIT
	{
		settings->AdvancedInventorySettingsConfig = previousConfig;
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* inventoryConfig = NewObject<UMounteaAdvancedInventorySettingsConfig>();
	auto* dropConfig = NewObject<UMounteaInventoryDropConfig>();
	dropConfig->SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	dropConfig->GridSpacing = 100.f;
	inventoryConfig->TemplatesConfig.Add(TEXT("ItemDropConfig"), dropConfig);
	settings->AdvancedInventorySettingsConfig = inventoryConfig;

	UWorld* world = testWorld.GetTestWorld();
	auto* owner = world->SpawnActor<AActor>();
	auto* root = NewObject<USceneComponent>(owner);
	owner->SetRootComponent(root);
	root->RegisterComponent();
	owner->SetActorLocationAndRotation(FVector(1000, 1000, 100), FRotator(0, 90, 0));
	const FVector preferred = owner->GetActorLocation() + owner->GetActorQuat().RotateVector(dropConfig->SpawnOffset);
	auto* inventory = NewObject<UMounteaInventoryComponent>(owner);
	owner->AddInstanceComponent(inventory);
	inventory->RegisterComponent();

	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->SpawnActor = AStaticMeshActor::StaticClass();
	UMounteaInventoryStatics::AddItemFromTemplate(inventory, itemTemplate, 5);
	const auto items = UMounteaInventoryStatics::GetAllItems(inventory);
	if (!TestEqual(TEXT("One source stack"), items.Num(), 1))
		return false;
	const FGuid guid = items[0].GetGuid();
	auto quantity = [&]() { return UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).GetQuantity(); };

	auto* obstacle = world->SpawnActor<AActor>();
	auto* box = NewObject<UBoxComponent>(obstacle);
	obstacle->SetRootComponent(box);
	box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	box->SetCollisionResponseToAllChannels(ECR_Ignore);
	box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	box->SetBoxExtent(FVector(1000));
	box->RegisterComponent();
	obstacle->SetActorLocation(preferred);
	TArray<AActor*> spawns;
	const FDelegateHandle listener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* actor)
	{
		if (actor->IsA<AStaticMeshActor>())
			spawns.Add(actor);
	}));
	ON_SCOPE_EXIT { world->RemoveOnActorSpawnedHandler(listener); };

	TestFalse(TEXT("Blocked grid rejects drop even with AlwaysSpawn"), UMounteaInventoryStatics::DropItem(inventory, guid, 1));
	TestFalse(TEXT("Oversized quantity rejected"), UMounteaInventoryStatics::DropItem(inventory, guid, 6));
	TestFalse(TEXT("Zero quantity rejected"), UMounteaInventoryStatics::DropItem(inventory, guid, 0));
	TestEqual(TEXT("Rejected drops never spawn"), spawns.Num(), 0);
	TestEqual(TEXT("Rejected drops preserve the source stack"), quantity(), 5);

	box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	bool attemptedNestedDrop = false;
	bool nestedDropSucceeded = true;
	const FDelegateHandle interrupted = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* actor)
	{
		if (!attemptedNestedDrop && actor->IsA<AStaticMeshActor>())
		{
			attemptedNestedDrop = true;
			nestedDropSucceeded = UMounteaInventoryStatics::DropItem(inventory, guid, 1);
			inventory->Deactivate();
		}
	}));
	TestFalse(TEXT("Refused inventory reduction rolls back the placed actor"), UMounteaInventoryStatics::DropItem(inventory, guid, 2));
	world->RemoveOnActorSpawnedHandler(interrupted);
	TestFalse(TEXT("A construction callback cannot drop the same stack twice"), nestedDropSucceeded);
	TestEqual(TEXT("Refused reduction keeps all five units"), quantity(), 5);
	if (!TestEqual(TEXT("Only one placement attempted during rollback"), spawns.Num(), 1))
		return false;
	TestFalse(TEXT("Rolled-back actor removed from world"), IsValid(spawns.Last()));
	spawns.Reset();
	inventory->Activate();
	box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	box->SetBoxExtent(FVector(15));
	if (!TestTrue(TEXT("Blocked offset falls back to grid"), UMounteaInventoryStatics::DropItem(inventory, guid, 1)) ||
		!TestEqual(TEXT("One fallback actor"), spawns.Num(), 1))
		return false;
	const FVector offset = spawns[0]->GetActorLocation() - preferred;
	auto* splitStack = spawns[0]->FindComponentByClass<UMounteaDroppedItemComponent>();
	if (!TestNotNull(TEXT("Dropped actor carries the split stack"), splitStack))
		return false;
	TestEqual(TEXT("Split actor quantity"), splitStack->DroppedItem.GetQuantity(), 1);
	TestTrue(TEXT("Split stack has a separate identity"), splitStack->DroppedItem.GetGuid() != guid);
	TestTrue(TEXT("Split stack retains its template"), splitStack->DroppedItem.GetTemplate() == itemTemplate);
	TestNull(TEXT("World stack is no longer owned by inventory"), splitStack->DroppedItem.GetOwningInventory().GetObject());
	TestTrue(TEXT("Closest clear grid cell at original height"),
		FMath::IsNearlyEqual(FMath::Abs(offset.X), 50.0) && FMath::IsNearlyEqual(FMath::Abs(offset.Y), 50.0) && FMath::IsNearlyZero(offset.Z));
	spawns[0]->Destroy();
	TestEqual(TEXT("Fallback removes exactly one unit"), quantity(), 4);

	box->SetBoxExtent(FVector(1000));
	dropConfig->PlacementCollisionChannel = ECC_Camera;
	if (!TestTrue(TEXT("Visibility-only blocker allows a Camera channel drop"), UMounteaInventoryStatics::DropItem(inventory, guid, 1)) ||
		!TestEqual(TEXT("One additional preferred actor"), spawns.Num(), 2))
		return false;
	TestTrue(TEXT("Uses the rotated owner-relative preferred point"), spawns.Last()->GetActorLocation().Equals(preferred));
	spawns.Last()->Destroy();

	const auto processorClass = LoadClass<UMounteaCallbackInventoryItemAction>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Drop/BP_ItemAction_ProcessDrop.BP_ItemAction_ProcessDrop_C"));
	if (!TestNotNull(TEXT("Load Drop processor Blueprint"), processorClass))
		return false;
	auto* processor = NewObject<UMounteaCallbackInventoryItemAction>(GetTransientPackage(), processorClass);
	auto* subject = UMounteaInventoryStatics::CreateItemActionPayload(inventory, guid);
	auto response = [&](bool confirmed, int32 amount, const FGuid& responseGuid, const FString& modalType)
	{
		auto* payload = NewObject<UMounteaJsonObject>();
		UMounteaJsonObject* result = nullptr;
		payload->SetBoolField(TEXT("confirmed"), confirmed, result);
		payload->SetIntField(TEXT("quantity"), amount, result);
		payload->SetGuidField(TEXT("itemGuid"), responseGuid, result);
		payload->SetStringField(TEXT("modalType"), modalType, result);
		UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(payload, TEXT("responseInitiator"), inventory, result);
		return UMounteaInventoryScriptableAction::CreateInvocation(inventory, processor, payload, subject);
	};
	const FString dropModal = TEXT("Inventory.DropItem");
	TestNull(TEXT("Cancelled Drop has no executor"), response(false, 1, guid, dropModal));
	TestNull(TEXT("Excess confirmed quantity rejected"), response(true, 4, guid, dropModal));
	TestNull(TEXT("Response for a different stack rejected"), response(true, 1, FGuid::NewGuid(), dropModal));
	TestNull(TEXT("Consume response rejected by Drop"), response(true, 1, guid, TEXT("Inventory.UseItem")));
	auto* action = response(true, 3, guid, dropModal);
	if (!TestNotNull(TEXT("Confirmed Drop creates executor"), action))
		return false;
	TestTrue(TEXT("Confirmed executor drops the remaining stack"), action->ExecuteInvocation());
	TestFalse(TEXT("Source stack removed"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).IsItemValid());
	if (!TestEqual(TEXT("One actor represents the whole confirmed stack"), spawns.Num(), 3))
		return false;
	const auto* fullStack = spawns.Last()->FindComponentByClass<UMounteaDroppedItemComponent>();
	if (!TestNotNull(TEXT("Remaining stack attached to dropped actor"), fullStack))
		return false;
	TestEqual(TEXT("Whole stack retains original identity"), fullStack->DroppedItem.GetGuid(), guid);
	TestEqual(TEXT("Whole stack carries confirmed quantity"), fullStack->DroppedItem.GetQuantity(), 3);
	const int32 spawnCount = spawns.Num();
	TestFalse(TEXT("Drop response cannot be replayed"), action->ExecuteInvocation());
	TestEqual(TEXT("Replay creates no additional actors"), spawns.Num(), spawnCount);
	return true;
}

#endif
