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

#include "Actors/Attachable/MounteaEquipmentItemBase.h"
#include "Components/BoxComponent.h"
#include "Components/MounteaInventoryPickupComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Engine/World.h"
#include "Helpers/MounteaJsonObject.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventoryPickupStatics.h"
#include "Statics/MounteaInventoryTransferStatics.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"
#include "MounteaPickupTestProbe.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaDropTransferBlueprintExposureTest, "Mountea.InventorySystem.Drop.TransferBlueprintExposure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaDropTransferBlueprintExposureTest::RunTest(const FString& Parameters)
{
	for (const FName functionName : { FName(TEXT("DropItem")), FName(TEXT("TransferItem")) })
	{
		const UFunction* function = UMounteaInventoryStatics::StaticClass()->FindFunctionByName(functionName);

		if (!TestNotNull(FString::Printf(TEXT("Inventory Statics declares %s"), *functionName.ToString()), function))
			continue;

		TestTrue(TEXT("Inventory operation is public"), function->HasAnyFunctionFlags(FUNC_Public));
		TestTrue(TEXT("Inventory operation is Blueprint callable"), function->HasAnyFunctionFlags(FUNC_BlueprintCallable));
		TestTrue(TEXT("Inventory operation is static"), function->HasAnyFunctionFlags(FUNC_Static));
	}

	UClass* componentClass = UMounteaInventoryComponent::StaticClass();

	for (TFieldIterator<UFunction> functionIt(componentClass, EFieldIteratorFlags::ExcludeSuper); functionIt; ++functionIt)
	{
		TestFalse(FString::Printf(TEXT("Component function %s is not Blueprint callable"), *functionIt->GetName()),
			functionIt->HasAnyFunctionFlags(FUNC_BlueprintCallable));
	}

	for (const FName functionName : { FName(TEXT("DropItem_Server")), FName(TEXT("TransferItem_Server")) })
	{
		const UFunction* function = componentClass->FindFunctionByName(functionName);

		if (!TestNotNull(FString::Printf(TEXT("Component retains %s RPC"), *functionName.ToString()), function))
			continue;

		TestTrue(TEXT("Inventory RPC is protected or private"), function->HasAnyFunctionFlags(FUNC_Protected | FUNC_Private));
		TestFalse(TEXT("Inventory RPC is not public"), function->HasAnyFunctionFlags(FUNC_Public));
		TestFalse(TEXT("Inventory RPC is not Blueprint callable"), function->HasAnyFunctionFlags(FUNC_BlueprintCallable));
		TestTrue(TEXT("Inventory RPC has network dispatch"), function->HasAnyFunctionFlags(FUNC_Net));
		TestTrue(TEXT("Inventory RPC runs on the server"), function->HasAnyFunctionFlags(FUNC_NetServer));
		TestTrue(TEXT("Inventory RPC is reliable"), function->HasAnyFunctionFlags(FUNC_NetReliable));

		for (const TCHAR* metadataKey : { TEXT("MounteaBinding"), TEXT("MounteaGetter"), TEXT("MounteaSetter"),
			TEXT("MounteaValidate"), TEXT("MounteaCommand"), TEXT("MounteaPayloadConstructor") })
		{
			TestFalse(FString::Printf(TEXT("%s has no custom menu metadata %s"), *functionName.ToString(), metadataKey),
				function->HasMetaData(metadataKey));
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaDropTest, "Mountea.InventorySystem.Drop.PlacementAndConfirmation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaDropTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create drop world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start drop world"), testWorld.BeginPlayInTestWorld()))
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
	itemTemplate->bHasDurability = true;
	itemTemplate->MaxDurability = 1.f;
	itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
	FMounteaInventoryItem originalItem(itemTemplate, 5, 0.375f);
	const auto metadataTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.Category.QuestItems"), false);
	if (!TestTrue(TEXT("Known item metadata tag is available"), metadataTag.IsValid()))
		return false;
	originalItem.SetCustomData(FGameplayTagContainer(metadataTag));
	UMounteaInventoryStatics::AddItem(inventory, originalItem);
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
		if (actor->IsA<AMounteaPickupTestProbe>())
			spawns.Add(actor);
	}));
	ON_SCOPE_EXIT { world->RemoveOnActorSpawnedHandler(listener); };

	TestFalse(TEXT("Blocked grid rejects drop even with AlwaysSpawn"), UMounteaInventoryStatics::DropItem(inventory, guid, 1));
	TestFalse(TEXT("Oversized quantity rejected"), UMounteaInventoryStatics::DropItem(inventory, guid, 6));
	TestFalse(TEXT("Zero quantity rejected"), UMounteaInventoryStatics::DropItem(inventory, guid, 0));
	TestEqual(TEXT("Rejected drops never spawn"), spawns.Num(), 0);
	TestEqual(TEXT("Rejected drops preserve the source stack"), quantity(), 5);

	box->SetBoxExtent(FVector(15));
	if (!TestTrue(TEXT("Legacy drop wrapper falls back to grid"), UMounteaInventoryPickupStatics::DropItem(inventory, guid, 1)) ||
		!TestEqual(TEXT("One fallback actor"), spawns.Num(), 1))
		return false;
	const FVector offset = spawns[0]->GetActorLocation() - preferred;
	auto* splitStack = spawns[0]->FindComponentByClass<UMounteaInventoryPickupComponent>();
	if (!TestNotNull(TEXT("Dropped actor carries the split stack"), splitStack))
		return false;
	TestEqual(TEXT("Split actor quantity"), UMounteaInventoryPickupStatics::GetPickupItem(splitStack).GetQuantity(), 1);
	TestTrue(TEXT("Split stack has a separate identity"), UMounteaInventoryPickupStatics::GetPickupItem(splitStack).GetGuid() != guid);
	TestTrue(TEXT("Split stack retains its template"), UMounteaInventoryPickupStatics::GetPickupItem(splitStack).GetTemplate() == itemTemplate);
	const auto splitItem = UMounteaInventoryPickupStatics::GetPickupItem(splitStack);
	TestEqual(TEXT("Split stack retains instance durability"), splitItem.GetDurability(), originalItem.GetDurability());
	TestTrue(TEXT("Split stack retains custom metadata"), splitItem.GetCustomData() == originalItem.GetCustomData());
	TestTrue(TEXT("Splittable source has no attached items"), splitItem.GetAffectorSlots().IsEmpty());
	TestTrue(TEXT("World stack is owned by pickup inventory"), UMounteaInventoryPickupStatics::GetPickupItem(splitStack).GetOwningInventory().GetObject() == splitStack);
	TestTrue(TEXT("Closest clear grid cell at original height"),
		FMath::IsNearlyEqual(FMath::Abs(offset.X), 50.0) && FMath::IsNearlyEqual(FMath::Abs(offset.Y), 50.0) && FMath::IsNearlyZero(offset.Z));
	spawns[0]->Destroy();
	TestEqual(TEXT("Fallback removes exactly one unit"), quantity(), 4);

	box->SetBoxExtent(FVector(1000));
	dropConfig->PlacementCollisionChannel = ECC_Camera;
	if (!TestTrue(TEXT("Inventory Statics drops an item on the clear Camera channel"), UMounteaInventoryStatics::DropItem(inventory, guid, 1)) ||
		!TestEqual(TEXT("The drop spawns one additional pickup"), spawns.Num(), 2))
		return false;
	TestEqual(TEXT("The drop removes one unit"), quantity(), 3);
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
	auto* fullStack = spawns.Last()->FindComponentByClass<UMounteaInventoryPickupComponent>();
	if (!TestNotNull(TEXT("Remaining stack attached to dropped actor"), fullStack))
		return false;
	TestEqual(TEXT("Whole stack retains original identity"), UMounteaInventoryPickupStatics::GetPickupItem(fullStack).GetGuid(), guid);
	TestEqual(TEXT("Whole stack carries confirmed quantity"), UMounteaInventoryPickupStatics::GetPickupItem(fullStack).GetQuantity(), 3);
	const auto fullItem = UMounteaInventoryPickupStatics::GetPickupItem(fullStack);
	TestEqual(TEXT("Whole stack retains instance durability"), fullItem.GetDurability(), originalItem.GetDurability());
	TestTrue(TEXT("Whole stack retains custom metadata"), fullItem.GetCustomData() == originalItem.GetCustomData());
	TestTrue(TEXT("Whole splittable stack has no attached items"), fullItem.GetAffectorSlots().IsEmpty());
	const int32 spawnCount = spawns.Num();
	TestFalse(TEXT("Drop response cannot be replayed"), action->ExecuteInvocation());
	TestEqual(TEXT("Replay creates no additional actors"), spawns.Num(), spawnCount);

	AActor* sourceActor = fullStack->GetOwner();
	AActor* outerActor = nullptr;
	AActor* nestedActor = nullptr;
	bool nestedDropSucceeded = false;
	const auto nestedListener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* actor)
	{
		if (!actor->IsA<AMounteaPickupTestProbe>())
			return;

		if (outerActor)
			nestedActor = actor;
		else
		{
			outerActor = actor;
			nestedDropSucceeded = UMounteaInventoryStatics::DropItem(fullStack, guid, 1);
		}
	}));
	TestTrue(TEXT("Outer drop transfers the two units remaining after the spawn callback"), UMounteaInventoryStatics::DropItem(fullStack, guid, 2));
	world->RemoveOnActorSpawnedHandler(nestedListener);
	TestTrue(TEXT("Spawn callback can drop one unit"), nestedDropSucceeded);
	TestFalse(TEXT("The two drops exhaust the original three-unit pickup"), IsValid(sourceActor));
	TestEqual(TEXT("Outer placement holds the remaining two units"), UMounteaInventoryPickupStatics::GetPickupItem(outerActor).GetQuantity(), 2);
	TestEqual(TEXT("Nested placement holds the transferred unit"), UMounteaInventoryPickupStatics::GetPickupItem(nestedActor).GetQuantity(), 1);
	return true;
}

#endif
