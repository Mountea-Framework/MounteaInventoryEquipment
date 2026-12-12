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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaPickupDispatchTest, "Mountea.InventorySystem.Drop.PickupDispatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaPickupDispatchTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create pickup dispatch world"), testWorld.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	if (!TestTrue(TEXT("Start pickup dispatch world"), testWorld.BeginPlayInTestWorld()))
		return false;

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->AdvancedInventorySettingsConfig;
	ON_SCOPE_EXIT
	{
		settings->AdvancedInventorySettingsConfig = previousConfig;
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* config = NewObject<UMounteaAdvancedInventorySettingsConfig>();
	auto* dropConfig = NewObject<UMounteaInventoryDropConfig>();
	dropConfig->SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	config->TemplatesConfig.Add(TEXT("ItemDropConfig"), dropConfig);
	settings->AdvancedInventorySettingsConfig = config;
	auto* world = testWorld.GetTestWorld();
	auto* owner = world->SpawnActor<AActor>();
	auto* inventory = NewObject<UMounteaPickupInventoryTestProbe>(owner);
	owner->AddInstanceComponent(inventory);
	inventory->RegisterComponent();

	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
	UMounteaInventoryStatics::AddItemFromTemplate(inventory, itemTemplate, 4);
	const auto items = UMounteaInventoryStatics::GetAllItems(inventory);
	if (!TestEqual(TEXT("One source stack"), items.Num(), 1))
		return false;
	const FGuid guid = items[0].GetGuid();

	AMounteaPickupTestProbe* actorPickup = nullptr;
	bool rejectPickup = false;
	int32 spawnedCount = 0;
	const auto listener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* Actor)
	{
		if (auto* probe = Cast<AMounteaPickupTestProbe>(Actor))
		{
			actorPickup = probe;
			probe->bAcceptPickup = !rejectPickup;
			++spawnedCount;
		}
	}));
	ON_SCOPE_EXIT
	{
		world->RemoveOnActorSpawnedHandler(listener);
	};

	TestFalse(TEXT("Null pickup target refuses initialization"), UMounteaInventoryPickupStatics::InitializePickup(nullptr, items[0]));
	TestFalse(TEXT("Null pickup target returns an invalid item"), UMounteaInventoryPickupStatics::GetPickupItem(nullptr).IsItemValid());
	TestFalse(TEXT("Unsupported object refuses initialization"), UMounteaInventoryPickupStatics::InitializePickup(itemTemplate, items[0]));
	TestTrue(TEXT("Actor contract is an eligible drop class"), UMounteaInventoryPickupStatics::IsValidPickupClass(AMounteaPickupTestProbe::StaticClass()));
	TestFalse(TEXT("Plain actors are not eligible drop classes"), UMounteaInventoryPickupStatics::IsValidPickupClass(AActor::StaticClass()));
	TestFalse(TEXT("Unset actor class is not eligible"), UMounteaInventoryPickupStatics::IsValidPickupClass(TSoftClassPtr<AActor>()));

	const FMounteaInventoryItem componentOnlyItem(itemTemplate, 4);
	auto* plainActor = world->SpawnActor<AActor>();
	auto* strayComponent = NewObject<UMounteaInventoryPickupComponent>(plainActor);
	plainActor->AddInstanceComponent(strayComponent);
	strayComponent->RegisterComponent();
	TestTrue(TEXT("Pickup component implements the pickup contract"), strayComponent->GetClass()->ImplementsInterface(UMounteaInventoryPickup::StaticClass()));
	TestTrue(TEXT("Owned component supplies the actor pickup contract"), UMounteaInventoryPickupStatics::InitializePickup(plainActor, componentOnlyItem));
	TestTrue(TEXT("Actor resolves its owned pickup component"), UMounteaInventoryPickupStatics::GetPickupInventory(plainActor) == strayComponent);
	TestTrue(TEXT("Component directly exposes itself as pickup inventory"), UMounteaInventoryPickupStatics::GetPickupInventory(strayComponent) == strayComponent);
	TestEqual(TEXT("Component-only actor preserves stack identity"), strayComponent->GetStack().GetGuid(), componentOnlyItem.GetGuid());
	TestTrue(TEXT("Component-only actor assigns inventory ownership"), strayComponent->GetStack().GetOwningInventory().GetObject() == strayComponent);
	TestEqual(TEXT("Component-only actor exposes initialized quantity"), UMounteaInventoryPickupStatics::GetPickupItem(plainActor).GetQuantity(), 4);
	TestFalse(TEXT("Runtime component does not make the plain actor class eligible"), UMounteaInventoryPickupStatics::IsValidPickupClass(AActor::StaticClass()));
	auto* unsupportedActor = world->SpawnActor<AActor>();
	TestFalse(TEXT("Actor without a provider refuses initialization"), UMounteaInventoryPickupStatics::InitializePickup(unsupportedActor, componentOnlyItem));
	TestNull(TEXT("Actor without a provider exposes no pickup inventory"), UMounteaInventoryPickupStatics::GetPickupInventory(unsupportedActor));

	inventory->bRefuseDrop = true;
	const int32 dropCallsBefore = inventory->DropCalls;
	TestFalse(TEXT("Canonical drop honors source interface override"), UMounteaInventoryStatics::DropItem(inventory, guid, 1));
	TestEqual(TEXT("Canonical drop dispatches source override once"), inventory->DropCalls, dropCallsBefore + 1);
	TestEqual(TEXT("Source drop override refusal creates no actor"), spawnedCount, 0);
	TestEqual(TEXT("Source drop override refusal preserves quantity"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).GetQuantity(), 4);
	inventory->bRefuseDrop = false;

	itemTemplate->SpawnActor = AActor::StaticClass();
	TestFalse(TEXT("Invalid actor class prevents dropping"), UMounteaInventoryStatics::DropItem(inventory, guid, 1));
	TestEqual(TEXT("Invalid class spawns no pickup"), spawnedCount, 0);
	TestEqual(TEXT("Invalid class preserves source quantity"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).GetQuantity(), 4);
	itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
	if (!TestTrue(TEXT("Actor contract accepts partial drop"), UMounteaInventoryStatics::DropItem(inventory, guid, 1)) ||
		!TestNotNull(TEXT("Custom pickup actor spawned"), actorPickup))
		return false;

	const auto actorItem = UMounteaInventoryPickupStatics::GetPickupItem(actorPickup);
	TestEqual(TEXT("Actor receives one initialization"), actorPickup->InitializeCalls, 1);
	TestTrue(TEXT("Actor exposes its default pickup inventory"), UMounteaInventoryPickupStatics::GetPickupInventory(actorPickup) == actorPickup->PickupInventory);
	TestEqual(TEXT("Component owns the dropped quantity"), actorPickup->PickupInventory->GetStack().GetQuantity(), 1);
	TestTrue(TEXT("Actor and component expose identical stack state"), actorPickup->PickupInventory->GetStack().HasSameStackState(actorItem));
	TestTrue(TEXT("Actor split receives a new identity"), actorItem.GetGuid() != guid);
	TArray<UMounteaInventoryPickupComponent*> components;
	actorPickup->GetComponents<UMounteaInventoryPickupComponent>(components);
	TestEqual(TEXT("Drop reuses exactly one default inventory"), components.Num(), 1);

	rejectPickup = true;
	TestFalse(TEXT("Actor initialization refusal aborts drop"), UMounteaInventoryStatics::DropItem(inventory, guid, 2));
	TestFalse(TEXT("Refused pickup actor destroyed"), IsValid(actorPickup));
	TestEqual(TEXT("Pickup refusal preserves remaining source quantity"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).GetQuantity(), 3);

	rejectPickup = false;
	TMap<FGuid, int32> quantities;
	quantities.Add(guid, 3);
	const FGuid missingGuid = FGuid::NewGuid();
	quantities.Add(missingGuid, 1);
	const auto results = UMounteaInventoryPickupStatics::DropItems(inventory, quantities);
	TestEqual(TEXT("Batch reports both requests"), results.Num(), 2);
	const bool* validResult = results.Find(guid);
	const bool* missingResult = results.Find(missingGuid);
	TestTrue(TEXT("Batch valid request succeeds"), validResult && *validResult);
	TestTrue(TEXT("Batch missing stack fails independently"), missingResult && !*missingResult);
	TestFalse(TEXT("Batch whole-stack source removed"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(guid)).IsItemValid());
	if (!TestNotNull(TEXT("Whole pickup spawned"), actorPickup))
		return false;
	auto* worldSource = actorPickup;
	TestEqual(TEXT("Whole drop identity resides in pickup inventory"), worldSource->PickupInventory->GetStack().GetGuid(), guid);
	TestEqual(TEXT("Whole drop quantity resides in pickup inventory"), worldSource->PickupInventory->GetStack().GetQuantity(), 3);
	worldSource->GetOnPickupDepletedEventHandle().AddDynamic(worldSource, &AMounteaPickupTestProbe::RecordDepleted);

	if (!TestTrue(TEXT("A world inventory can drop one unit through the same transfer"), UMounteaInventoryStatics::DropItem(worldSource->PickupInventory, guid, 1)))
		return false;
	TestEqual(TEXT("Partial re-drop reduces the original pickup"), worldSource->PickupInventory->GetStack().GetQuantity(), 2);
	TestTrue(TEXT("The split pickup has independent identity"), actorPickup->PickupInventory->GetStack().GetGuid() != guid);
	if (!TestTrue(TEXT("A world inventory can drop its entire remainder"), UMounteaInventoryStatics::DropItem(worldSource->PickupInventory, guid, 2)))
		return false;
	TestFalse(TEXT("Full re-drop exhausts the original pickup"), IsValid(worldSource));
	TestEqual(TEXT("Ordinary source removal emits depletion exactly once"), worldSource->DepletedCalls, 1);
	TestEqual(TEXT("Full re-drop keeps the original GUID"), actorPickup->PickupInventory->GetStack().GetGuid(), guid);
	TestEqual(TEXT("Full re-drop stores two units"), actorPickup->PickupInventory->GetStack().GetQuantity(), 2);

	const FMounteaInventoryItem refusedRemovalItem(itemTemplate, 1);
	if (!TestTrue(TEXT("Seed inventory whose removal refuses the drop"), UMounteaInventoryStatics::AddItem(inventory, refusedRemovalItem)))
		return false;
	inventory->bRefuseRemoval = true;
	TestFalse(TEXT("Failed source removal reports an incomplete drop"), UMounteaInventoryStatics::DropItem(inventory, refusedRemovalItem.GetGuid(), 1));
	if (!TestTrue(TEXT("Failed source removal retains the credited pickup actor"), IsValid(actorPickup)))
		return false;
	TestEqual(TEXT("Failed source removal leaves accepted pickup quantity"), actorPickup->PickupInventory->GetStack().GetQuantity(), 1);
	TestEqual(TEXT("Failed source removal retains source quantity"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(refusedRemovalItem.GetGuid())).GetQuantity(), 1);

	inventory->bRefuseRemoval = false;
	UMounteaInventoryStatics::ClearInventory(inventory);
	itemTemplate->SpawnActor = AMounteaPickupActorInventoryTestProbe::StaticClass();
	itemTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	const FMounteaInventoryItem actorInventoryItem(itemTemplate, 3);
	if (!TestTrue(TEXT("Seed actor-interface drop source"), UMounteaInventoryStatics::AddItem(inventory, actorInventoryItem)) ||
		!TestTrue(TEXT("Drop accepts an opted-in actor implementing inventory itself"), UMounteaInventoryStatics::DropItem(inventory, actorInventoryItem.GetGuid(), 2)))
		return false;

	auto* actorInventory = Cast<AMounteaPickupActorInventoryTestProbe>(actorPickup);
	if (!TestNotNull(TEXT("Spawned actor implements the generic inventory contract"), actorInventory))
		return false;
	TestTrue(TEXT("Spawned actor inventory takes precedence over its component"), UMounteaInventoryStatics::GetInventoryInterface(actorInventory).GetObject() == actorInventory);
	TestEqual(TEXT("Drop dispatches receipt on actor inventory override"), actorInventory->ActorAddCalls, 1);
	const auto actorInventoryItems = UMounteaInventoryStatics::GetAllItems(actorInventory);
	if (!TestEqual(TEXT("Actor inventory stores one dropped stack"), actorInventoryItems.Num(), 1))
		return false;
	TestEqual(TEXT("Actor inventory receives the selected quantity"), actorInventoryItems[0].GetQuantity(), 2);
	TestEqual(TEXT("The actor and its storage component cannot transfer their shared stack to itself"),
		UMounteaInventoryStatics::TransferItem(actorInventory->PickupInventory, actorInventory, actorInventoryItems[0].GetGuid(), 2), 0);
	TestEqual(TEXT("Actor inventory drop debits the source exactly once"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(actorInventoryItem.GetGuid())).GetQuantity(), 1);
	TestEqual(TEXT("Actor interface can transfer back into an ordinary component"), UMounteaInventoryStatics::TransferItem(actorInventory, inventory, actorInventoryItems[0].GetGuid(), 1), 1);
	TestEqual(TEXT("Canonical transfer dispatches actor source override"), actorInventory->ActorTransferCalls, 1);
	TestEqual(TEXT("Actor source retains its untransferred unit"), UMounteaInventoryStatics::FindItem(actorInventory, FInventoryItemSearchParams(actorInventoryItems[0].GetGuid())).GetQuantity(), 1);
	TestTrue(TEXT("Actor interface can drop its final unit"), UMounteaInventoryStatics::DropItem(actorInventory, actorInventoryItems[0].GetGuid(), 1));
	TestEqual(TEXT("Canonical drop dispatches actor source override once"), actorInventory->ActorDropCalls, 1);
	TestFalse(TEXT("Actor-backed pickup is destroyed after final source debit"), IsValid(actorInventory));
	auto* redroppedActorInventory = Cast<AMounteaPickupActorInventoryTestProbe>(actorPickup);
	if (!TestNotNull(TEXT("Actor-backed source spawns a second actor inventory"), redroppedActorInventory))
		return false;
	const int32 redroppedQuantity = UMounteaInventoryPickupStatics::GetPickupItem(redroppedActorInventory).GetQuantity();
	TestEqual(TEXT("Second actor receives the whole remaining unit"), redroppedQuantity, 1);
	TestEqual(TEXT("Second actor receipt uses its actor override"), redroppedActorInventory->ActorAddCalls, 1);
	TestEqual(TEXT("Actor and component transfers conserve all original units"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(actorInventoryItem.GetGuid())).GetQuantity() + redroppedQuantity, 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaPickupCollectionTest, "Mountea.InventorySystem.Pickup.Collection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaPickupCollectionTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create pickup collection world"), testWorld.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	if (!TestTrue(TEXT("Start pickup collection world"), testWorld.BeginPlayInTestWorld()))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* world = testWorld.GetTestWorld();
	auto createInventory = [&]()
	{
		auto* owner = world->SpawnActor<AActor>();
		auto* inventory = NewObject<UMounteaPickupInventoryTestProbe>(owner);
		owner->AddInstanceComponent(inventory);
		inventory->RegisterComponent();
		return inventory;
	};
	auto* firstInventory = createInventory();
	auto* secondInventory = createInventory();
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	const FMounteaInventoryItem originalItem(itemTemplate, 5);
	auto* pickupActor = world->SpawnActor<AMounteaPickupTestProbe>();
	auto* pickup = pickupActor->PickupInventory.Get();
	pickupActor->GetOnPickupDepletedEventHandle().AddDynamic(pickupActor, &AMounteaPickupTestProbe::RecordDepleted);
	if (!TestTrue(TEXT("Initialize world pickup through explicit actor contract"), UMounteaInventoryPickupStatics::InitializePickup(pickupActor, originalItem)))
		return false;

	TestEqual(TEXT("Null pickup cannot be collected"), UMounteaInventoryPickupStatics::CollectPickup(nullptr, firstInventory, 1), 0);
	TestEqual(TEXT("Null interactor cannot collect"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, nullptr, 1), 0);
	TestEqual(TEXT("Interactor without inventory cannot collect"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, itemTemplate, 1), 0);
	TestEqual(TEXT("Zero collection quantity rejected"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, firstInventory, 0), 0);
	TestEqual(TEXT("Negative collection quantity rejected"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, firstInventory, -1), 0);
	TestEqual(TEXT("Rejected requests preserve world quantity"), UMounteaInventoryPickupStatics::GetPickupItem(pickupActor).GetQuantity(), 5);
	TestEqual(TEXT("Rejected requests add nothing"), UMounteaInventoryStatics::GetAllItems(firstInventory).Num(), 0);

	firstInventory->Deactivate();
	TestEqual(TEXT("Refusing inventory accepts no pickup units"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, firstInventory, 2), 0);
	TestEqual(TEXT("Inventory refusal preserves world quantity"), UMounteaInventoryPickupStatics::GetPickupItem(pickupActor).GetQuantity(), 5);
	firstInventory->Activate();

	TestEqual(TEXT("Inventory component collects requested partial quantity"), UMounteaInventoryPickupStatics::CollectPickup(pickup, firstInventory, 2), 2);
	if (!TestTrue(TEXT("Partial pickup actor remains alive"), IsValid(pickupActor)))
		return false;
	const auto remainder = UMounteaInventoryPickupStatics::GetPickupItem(pickupActor);
	TestEqual(TEXT("World remainder keeps original identity"), remainder.GetGuid(), originalItem.GetGuid());
	TestEqual(TEXT("Partial collection leaves three world units"), remainder.GetQuantity(), 3);
	const auto firstItems = UMounteaInventoryStatics::GetAllItems(firstInventory);
	if (!TestEqual(TEXT("Partial collection creates one recipient stack"), firstItems.Num(), 1))
		return false;
	TestEqual(TEXT("Partial recipient receives two units"), firstItems[0].GetQuantity(), 2);
	TestTrue(TEXT("Partial recipient stack gets independent identity"), firstItems[0].GetGuid() != originalItem.GetGuid());
	TestTrue(TEXT("Partial recipient owns its new stack"), firstItems[0].GetOwningInventory().GetObject() == firstInventory);

	TestEqual(TEXT("Oversized request through actor with inventory clamps to full remainder"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, secondInventory->GetOwner(), 30), 3);
	TestFalse(TEXT("Exhausted default pickup destroys its actor"), IsValid(pickupActor));
	TestEqual(TEXT("Full collection broadcasts depletion exactly once"), pickupActor->DepletedCalls, 1);
	TestEqual(TEXT("Full collection reports the removed stack"), pickupActor->LastRemovedGuid, originalItem.GetGuid());
	TestTrue(TEXT("Depletion is broadcast before actor destruction"), pickupActor->bAliveDuringDepletion);
	TestTrue(TEXT("Depletion observers see an empty inventory"), pickupActor->bEmptyDuringDepletion);
	TestEqual(TEXT("Depletion provides the exhausted stack identity"), pickupActor->LastDepletedItem.GetGuid(), originalItem.GetGuid());
	const auto secondItems = UMounteaInventoryStatics::GetAllItems(secondInventory);
	if (!TestEqual(TEXT("Full remainder creates one second recipient stack"), secondItems.Num(), 1))
		return false;
	TestEqual(TEXT("Full recipient receives all remaining units"), secondItems[0].GetQuantity(), 3);
	TestEqual(TEXT("Full handover preserves world stack identity"), secondItems[0].GetGuid(), originalItem.GetGuid());
	TestTrue(TEXT("Full recipient owns the transferred stack"), secondItems[0].GetOwningInventory().GetObject() == secondInventory);
	TestEqual(TEXT("Destroyed pickup cannot be collected twice"), UMounteaInventoryPickupStatics::CollectPickup(pickupActor, secondInventory->GetOwner(), 3), 0);
	TestEqual(TEXT("Destroyed pickup does not broadcast again"), pickupActor->DepletedCalls, 1);
	TestEqual(TEXT("Repeated collection preserves recipient quantity"), UMounteaInventoryStatics::GetAllItems(secondInventory)[0].GetQuantity(), 3);
	TestEqual(TEXT("Independent partial recipient remains unchanged"), UMounteaInventoryStatics::GetAllItems(firstInventory)[0].GetQuantity(), 2);

	auto* customPickup = world->SpawnActor<AMounteaPickupTestProbe>();
	const FMounteaInventoryItem customItem(itemTemplate, 4);
	customPickup->GetOnPickupDepletedEventHandle().AddDynamic(customPickup, &AMounteaPickupTestProbe::RecordDepleted);
	if (!TestTrue(TEXT("Custom actor pickup initializes"), UMounteaInventoryPickupStatics::InitializePickup(customPickup, customItem)))
		return false;
	const auto customStoredItem = UMounteaInventoryPickupStatics::GetPickupItem(customPickup);
	auto* refusingInventory = createInventory();
	refusingInventory->bRefuseValidation = true;
	TestEqual(TEXT("Normal CanAddItem validation can refuse collection"), UMounteaInventoryPickupStatics::CollectPickup(customPickup, refusingInventory, 2), 0);
	TestTrue(TEXT("Validation refusal preserves every source stack field"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).HasSameStackState(customStoredItem));
	TestTrue(TEXT("Validation refusal adds no destination items"), UMounteaInventoryStatics::GetAllItems(refusingInventory).IsEmpty());
	refusingInventory->bRefuseValidation = false;
	refusingInventory->bRefuseReceipt = true;
	TestEqual(TEXT("Destination AddItem can refuse a partial receipt"), UMounteaInventoryPickupStatics::CollectPickup(customPickup, refusingInventory, 2), 0);
	TestTrue(TEXT("Refusal preserves all source state"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).HasSameStackState(customStoredItem));
	TestEqual(TEXT("Destination can refuse a whole pickup"), UMounteaInventoryPickupStatics::CollectPickup(customPickup, refusingInventory, 4), 0);
	TestTrue(TEXT("Whole pickup survives refusal"), IsValid(customPickup));
	TestEqual(TEXT("Failed transfers never broadcast depletion"), customPickup->DepletedCalls, 0);
	TestTrue(TEXT("Failed whole transfer preserves every stack field"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).HasSameStackState(customStoredItem));
	refusingInventory->bRefuseReceipt = false;
	TestTrue(TEXT("No rejected transfer reaches the inventory"), UMounteaInventoryStatics::GetAllItems(refusingInventory).IsEmpty());
	TestFalse(TEXT("Null quantity update rejected"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(nullptr, 2));
	TestFalse(TEXT("Negative quantity update rejected"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(customPickup, -1));
	TestEqual(TEXT("Invalid update preserves actor payload"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).GetQuantity(), 4);
	TestTrue(TEXT("Quantity update changes the actor pickup inventory"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(customPickup, 3));
	TestEqual(TEXT("Custom actor exposes updated quantity"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).GetQuantity(), 3);
	TestEqual(TEXT("Quantity update preserves identity"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).GetGuid(), customItem.GetGuid());
	TestEqual(TEXT("Custom actor collection changes its sole inventory entry"), UMounteaInventoryPickupStatics::CollectPickup(customPickup, firstInventory, 1), 1);
	TestEqual(TEXT("Custom actor retains two units after collection"), UMounteaInventoryPickupStatics::GetPickupItem(customPickup).GetQuantity(), 2);
	TestTrue(TEXT("Zero quantity update completes custom pickup lifecycle"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(customPickup, 0));
	TestFalse(TEXT("Custom actor handles exhaustion"), IsValid(customPickup));

	auto* limitedInventory = createInventory();
	UMounteaInventoryStatics::AddItemFromTemplate(limitedInventory, itemTemplate, 8);
	auto* limitedPickupActor = world->SpawnActor<AMounteaPickupTestProbe>();
	const FMounteaInventoryItem limitedItem(itemTemplate, 5);
	if (!TestTrue(TEXT("Initialize pickup for limited recipient"), UMounteaInventoryPickupStatics::InitializePickup(limitedPickupActor, limitedItem)))
		return false;
	const auto limitedSourceBeforeCapacity = UMounteaInventoryPickupStatics::GetPickupItem(limitedPickupActor);
	const auto limitedDestinationBeforeCapacity = UMounteaInventoryStatics::GetAllItems(limitedInventory);
	TestEqual(TEXT("Pickup capacity reports available recipient space"), UMounteaInventoryPickupStatics::GetPickupCapacity(limitedPickupActor, limitedInventory->GetOwner(), 5), 2);
	TestEqual(TEXT("Pickup capacity clamps to requested quantity"), UMounteaInventoryPickupStatics::GetPickupCapacity(limitedPickupActor, limitedInventory, 1), 1);
	TestEqual(TEXT("Pickup capacity rejects an interactor without inventory"), UMounteaInventoryPickupStatics::GetPickupCapacity(limitedPickupActor, itemTemplate, 5), 0);
	TestEqual(TEXT("Pickup capacity rejects its own inventory as recipient"), UMounteaInventoryPickupStatics::GetPickupCapacity(limitedPickupActor, limitedPickupActor->PickupInventory, 5), 0);
	TestTrue(TEXT("Capacity queries preserve every world stack field"), UMounteaInventoryPickupStatics::GetPickupItem(limitedPickupActor).HasSameStackState(limitedSourceBeforeCapacity));
	const auto limitedDestinationAfterCapacity = UMounteaInventoryStatics::GetAllItems(limitedInventory);
	if (!TestEqual(TEXT("Capacity queries preserve recipient entry count"), limitedDestinationAfterCapacity.Num(), limitedDestinationBeforeCapacity.Num()))
		return false;
	TestTrue(TEXT("Capacity queries preserve every recipient stack field"), limitedDestinationAfterCapacity[0].HasSameStackState(limitedDestinationBeforeCapacity[0]));
	TestEqual(TEXT("Near-full destination accepts only available space"), UMounteaInventoryPickupStatics::CollectPickup(limitedPickupActor, limitedInventory->GetOwner(), 5), 2);
	TestTrue(TEXT("Partially accepted pickup remains alive"), IsValid(limitedPickupActor));
	TestEqual(TEXT("Limited destination reaches its stack maximum"), UMounteaInventoryStatics::GetAllItems(limitedInventory)[0].GetQuantity(), 10);
	TestEqual(TEXT("Only accepted units removed from world"), UMounteaInventoryPickupStatics::GetPickupItem(limitedPickupActor).GetQuantity(), 3);
	TestEqual(TEXT("Partial acceptance retains world identity"), UMounteaInventoryPickupStatics::GetPickupItem(limitedPickupActor).GetGuid(), limitedItem.GetGuid());
	limitedInventory->Deactivate();
	TestEqual(TEXT("Refusing destination accepts no additional units"), UMounteaInventoryPickupStatics::CollectPickup(limitedPickupActor, limitedInventory, 3), 0);
	TestEqual(TEXT("Destination rejection preserves world remainder"), UMounteaInventoryPickupStatics::GetPickupItem(limitedPickupActor).GetQuantity(), 3);

	auto* statefulInventory = createInventory();
	auto* statefulTemplate = NewObject<UMounteaInventoryItemTemplate>();
	statefulTemplate->MaxQuantity = 10;
	statefulTemplate->bHasDurability = true;
	statefulTemplate->MaxDurability = 1.f;
	statefulTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	UMounteaInventoryStatics::AddItemFromTemplate(statefulInventory, statefulTemplate, 8, 0.75f);
	const auto statefulItemsBefore = UMounteaInventoryStatics::GetAllItems(statefulInventory);
	const FMounteaInventoryItem wornItem(statefulTemplate, 3, 0.25f);
	auto* wornPickup = world->SpawnActor<AMounteaPickupTestProbe>();
	if (!TestTrue(TEXT("Initialize stateful pickup"), UMounteaInventoryPickupStatics::InitializePickup(wornPickup, wornItem)))
		return false;
	const auto wornSourceBefore = UMounteaInventoryPickupStatics::GetPickupItem(wornPickup);
	TestEqual(TEXT("Pickup capacity refuses an incompatible recipient stack"), UMounteaInventoryPickupStatics::GetPickupCapacity(wornPickup, statefulInventory, 3), 0);
	TestEqual(TEXT("Incompatible durability refuses the normal recipient merge"), UMounteaInventoryPickupStatics::CollectPickup(wornPickup, statefulInventory, 3), 0);
	const auto statefulItems = UMounteaInventoryStatics::GetAllItems(statefulInventory);
	if (!TestEqual(TEXT("Refused stateful pickup preserves recipient entry count"), statefulItems.Num(), 1))
		return false;
	TestTrue(TEXT("Incompatible receipt preserves every recipient field"), statefulItems[0].HasSameStackState(statefulItemsBefore[0]));
	TestTrue(TEXT("Incompatible receipt preserves every world stack field"), UMounteaInventoryPickupStatics::GetPickupItem(wornPickup).HasSameStackState(wornSourceBefore));
	TestTrue(TEXT("Incompatible receipt leaves world actor alive"), IsValid(wornPickup));

	auto* clearInventory = createInventory();
	FMounteaInventoryItem metadataItem(statefulTemplate, 1, 0.25f);
	const auto metadataTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.Category.QuestItems"), false);
	if (!TestTrue(TEXT("Known stateful metadata tag is available"), metadataTag.IsValid()))
		return false;
	metadataItem.SetCustomData(FGameplayTagContainer(metadataTag));
	TMap<FGameplayTag, FGuid> affectorSlots;
	affectorSlots.Add(metadataTag, FGuid::NewGuid());
	metadataItem.SetAffectorSlots(affectorSlots);
	auto* metadataPickup = world->SpawnActor<AMounteaPickupTestProbe>();
	if (!TestTrue(TEXT("Initialize single-unit pickup with attached-item metadata"), UMounteaInventoryPickupStatics::InitializePickup(metadataPickup, metadataItem)))
		return false;
	TestEqual(TEXT("Clear recipient accepts full single-unit metadata handoff"), UMounteaInventoryPickupStatics::CollectPickup(metadataPickup, clearInventory, 1), 1);
	const auto metadataItems = UMounteaInventoryStatics::GetAllItems(clearInventory);
	if (!TestEqual(TEXT("Full metadata handoff creates one recipient entry"), metadataItems.Num(), 1))
		return false;
	metadataItem.SetOwningInventory(clearInventory);
	TestTrue(TEXT("Full handoff preserves identity, quantity, durability, custom data and affectors"), metadataItems[0].HasSameStackState(metadataItem));
	TestFalse(TEXT("Full metadata handoff destroys exhausted pickup actor"), IsValid(metadataPickup));

	auto* nonStackableInventory = createInventory();
	auto* nonStackableTemplate = NewObject<UMounteaInventoryItemTemplate>();
	nonStackableTemplate->MaxQuantity = 10;
	nonStackableTemplate->ItemFlags &= ~static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	const FMounteaInventoryItem nonStackableItem(nonStackableTemplate, 3);
	auto* nonStackablePickup = world->SpawnActor<AMounteaPickupTestProbe>();
	if (!TestTrue(TEXT("Initialize non-stackable pickup"), UMounteaInventoryPickupStatics::InitializePickup(nonStackablePickup, nonStackableItem)))
		return false;
	TestEqual(TEXT("Empty recipient accepts requested non-stackable quantity within template limit"), UMounteaInventoryPickupStatics::CollectPickup(nonStackablePickup, nonStackableInventory, 3), 3);
	TestFalse(TEXT("Complete non-stackable handover exhausts the pickup"), IsValid(nonStackablePickup));
	const auto nonStackableItems = UMounteaInventoryStatics::GetAllItems(nonStackableInventory);
	if (!TestEqual(TEXT("Non-stackable receipt creates one stack"), nonStackableItems.Num(), 1))
		return false;
	TestEqual(TEXT("Non-stackable destination contains the accepted quantity"), nonStackableItems[0].GetQuantity(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaPickupSingleStackTest, "Mountea.InventorySystem.Pickup.SingleStackInvariant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaPickupSingleStackTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create single stack world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start single stack world"), testWorld.BeginPlayInTestWorld()))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* world = testWorld.GetTestWorld();
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	const FMounteaInventoryItem original(itemTemplate, 4);
	auto* otherTemplate = NewObject<UMounteaInventoryItemTemplate>();
	otherTemplate->MaxQuantity = 10;
	const FMounteaInventoryItem other(otherTemplate, 2);
	auto createPickup = [&]()
	{
		auto* actor = world->SpawnActor<AMounteaPickupTestProbe>();
		actor->GetOnPickupDepletedEventHandle().AddDynamic(actor, &AMounteaPickupTestProbe::RecordDepleted);
		UMounteaInventoryPickupStatics::InitializePickup(actor, original);
		return actor;
	};
	auto* pickupActor = createPickup();
	auto* pickup = pickupActor->PickupInventory.Get();
	TestEqual(TEXT("Pickup is a normal inventory with exactly one entry"), UMounteaInventoryStatics::GetAllItems(pickup).Num(), 1);
	TestEqual(TEXT("Inventory searches find the world stack"), UMounteaInventoryStatics::FindItem(pickup, FInventoryItemSearchParams(original.GetGuid())).GetQuantity(), 4);
	TestTrue(TEXT("Pickup stack belongs to its inventory"), pickup->GetStack().GetOwningInventory().GetObject() == pickup);
	TestFalse(TEXT("Initialization cannot replace an existing stack"), IMounteaInventoryPickup::Execute_InitializePickup(pickup, other));
	TestFalse(TEXT("Inherited AddItem cannot append another entry"), UMounteaInventoryStatics::AddItem(pickup, other));
	TestFalse(TEXT("Inherited AddItem rejects the existing stack identity"), UMounteaInventoryStatics::AddItem(pickup, original));
	TestFalse(TEXT("Inherited AddItemFromTemplate cannot append another entry"), UMounteaInventoryStatics::AddItemFromTemplate(pickup, otherTemplate, 1));
	TestFalse(TEXT("Pickup's normal inventory validation rejects a second item type"), IMounteaAdvancedInventoryInterface::Execute_CanAddItem(pickup, other));
	TestEqual(TEXT("All rejected additions preserve exactly one entry"), UMounteaInventoryStatics::GetAllItems(pickup).Num(), 1);
	TestEqual(TEXT("All rejected additions preserve quantity"), pickup->GetStack().GetQuantity(), 4);
	TestEqual(TEXT("All rejected additions preserve identity"), pickup->GetStack().GetGuid(), original.GetGuid());
	TestEqual(TEXT("Rejected additions never deplete the stack"), pickupActor->DepletedCalls, 0);
	const FMounteaInventoryItem compatible(itemTemplate, 2);
	TestTrue(TEXT("A compatible different identity merges into the existing stack"), UMounteaInventoryStatics::AddItem(pickup, compatible));
	TestEqual(TEXT("Compatible merge preserves one entry"), UMounteaInventoryStatics::GetAllItems(pickup).Num(), 1);
	TestEqual(TEXT("Compatible merge preserves original identity"), pickup->GetStack().GetGuid(), original.GetGuid());
	TestEqual(TEXT("Compatible merge combines quantity"), pickup->GetStack().GetQuantity(), 6);
	TestFalse(TEXT("Negative direct quantity is rejected"), IMounteaInventoryPickup::Execute_UpdatePickupQuantity(pickup, -1));
	TestFalse(TEXT("Above-template quantity is rejected"), IMounteaInventoryPickup::Execute_UpdatePickupQuantity(pickup, 11));
	TestTrue(TEXT("Inherited quantity decrease mutates the same entry"), UMounteaInventoryStatics::DecreaseItemQuantity(pickup, original.GetGuid(), 1));
	TestEqual(TEXT("Quantity decrease retains one entry"), UMounteaInventoryStatics::GetAllItems(pickup).Num(), 1);
	TestEqual(TEXT("Quantity decrease changes pickup getter"), pickup->GetStack().GetQuantity(), 5);
	TestTrue(TEXT("Inherited quantity increase mutates the same entry"), UMounteaInventoryStatics::IncreaseItemQuantity(pickup, original.GetGuid(), 1));
	TestEqual(TEXT("Quantity increase changes pickup getter"), pickup->GetStack().GetQuantity(), 6);
	UMounteaInventoryStatics::ClearInventory(pickup);
	TestEqual(TEXT("Clear broadcasts depletion once"), pickupActor->DepletedCalls, 1);
	TestEqual(TEXT("Clear reports the removed stack"), pickupActor->LastRemovedGuid, original.GetGuid());
	TestTrue(TEXT("Clear broadcasts before destruction"), pickupActor->bAliveDuringDepletion);
	TestTrue(TEXT("Clear event observes an empty inventory"), pickupActor->bEmptyDuringDepletion);
	TestEqual(TEXT("Clear event retains removed identity"), pickupActor->LastDepletedItem.GetGuid(), original.GetGuid());
	TestEqual(TEXT("Clear event retains last quantity"), pickupActor->LastDepletedItem.GetQuantity(), 6);
	TestFalse(TEXT("Clear destroys pickup owner"), IsValid(pickupActor));
	UMounteaInventoryStatics::ClearInventory(pickup);
	TestEqual(TEXT("Repeated clear never broadcasts twice"), pickupActor->DepletedCalls, 1);

	for (int32 removalPath = 0; removalPath < 4; ++removalPath)
	{
		auto* actor = createPickup();
		auto* component = actor->PickupInventory.Get();
		if (removalPath == 0)
			TestTrue(TEXT("Inherited RemoveItem removes last stack"), UMounteaInventoryStatics::RemoveItem(component, original.GetGuid()));
		else if (removalPath == 1)
			TestTrue(TEXT("Inherited template removal removes last stack"), UMounteaInventoryStatics::RemoveItemFromTemplate(component, itemTemplate, 4));
		else if (removalPath == 2)
			TestTrue(TEXT("Inherited quantity decrease can exhaust stack"), UMounteaInventoryStatics::DecreaseItemQuantity(component, original.GetGuid(), 4));
		else
			TestTrue(TEXT("Public quantity setter can exhaust stack"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(actor, 0));
		TestEqual(TEXT("Every removal path broadcasts once"), actor->DepletedCalls, 1);
		TestEqual(TEXT("Every removal path reports the removed stack"), actor->LastRemovedGuid, original.GetGuid());
		TestTrue(TEXT("Every removal broadcasts before destroy"), actor->bAliveDuringDepletion);
		TestTrue(TEXT("Every removal event observes empty inventory"), actor->bEmptyDuringDepletion);
		TestFalse(TEXT("Every removal path destroys the actor"), IsValid(actor));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaPickupInventoryTransferTest, "Mountea.InventorySystem.Pickup.ExplicitInventoryTransfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaPickupInventoryTransferTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create explicit inventory transfer world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start explicit inventory transfer world"), testWorld.BeginPlayInTestWorld()))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* world = testWorld.GetTestWorld();
	auto createInventory = [&]()
	{
		auto* owner = world->SpawnActor<AActor>();
		auto* inventory = NewObject<UMounteaPickupInventoryTestProbe>(owner);
		owner->AddInstanceComponent(inventory);
		inventory->RegisterComponent();
		return inventory;
	};
	auto* destination = createInventory();
	auto* refusingDestination = createInventory();
	refusingDestination->bRefuseReceipt = true;
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	const FMounteaInventoryItem original(itemTemplate, 5);
	auto* actor = world->SpawnActor<AMounteaPickupTestProbe>();
	actor->GetOnPickupDepletedEventHandle().AddDynamic(actor, &AMounteaPickupTestProbe::RecordDepleted);
	if (!TestTrue(TEXT("Initialize UI-facing pickup source"), UMounteaInventoryPickupStatics::InitializePickup(actor, original)))
		return false;

	auto selectedItem = UMounteaInventoryPickupStatics::GetPickupItem(actor);
	TestTrue(TEXT("Loot selection comes from actual pickup inventory"), selectedItem.GetOwningInventory().GetObject() == actor->PickupInventory);
	TestTrue(TEXT("Loot selection requests two units from five"), selectedItem.SetQuantity(2));
	TestEqual(TEXT("Explicit transfer accepts pickup-owned selection"), UMounteaInventoryStatics::TransferItem(UMounteaInventoryStatics::GetInventoryInterface(actor), destination, selectedItem.GetGuid(), selectedItem.GetQuantity()), 2);
	TestTrue(TEXT("UI-facing partial receipt preserves world actor"), IsValid(actor));
	TestEqual(TEXT("UI-facing partial receipt leaves three world units"), actor->PickupInventory->GetStack().GetQuantity(), 3);
	TestEqual(TEXT("UI-facing partial receipt retains source GUID"), actor->PickupInventory->GetStack().GetGuid(), original.GetGuid());
	const auto receivedItems = UMounteaInventoryStatics::GetAllItems(destination);
	if (!TestEqual(TEXT("UI-facing partial receipt creates one destination stack"), receivedItems.Num(), 1))
		return false;
	TestEqual(TEXT("UI-facing destination receives selected quantity"), receivedItems[0].GetQuantity(), 2);
	TestTrue(TEXT("UI-facing partial destination gets a different GUID"), receivedItems[0].GetGuid() != original.GetGuid());
	TestTrue(TEXT("UI-facing destination owns received stack"), receivedItems[0].GetOwningInventory().GetObject() == destination);

	const auto beforeRefusal = UMounteaInventoryPickupStatics::GetPickupItem(actor);
	selectedItem = beforeRefusal;
	selectedItem.SetQuantity(2);
	TestEqual(TEXT("Explicit transfer reports refused pickup receipt"), UMounteaInventoryStatics::TransferItem(actor->PickupInventory, refusingDestination, selectedItem.GetGuid(), selectedItem.GetQuantity()), 0);
	TestTrue(TEXT("Refused UI-facing receipt preserves every world stack field"), actor->PickupInventory->GetStack().HasSameStackState(beforeRefusal));
	TestTrue(TEXT("Refused UI-facing receipt preserves actor"), IsValid(actor));
	TestEqual(TEXT("Refused UI-facing receipt never broadcasts depletion"), actor->DepletedCalls, 0);
	TestTrue(TEXT("Refused UI-facing receipt adds no destination items"), UMounteaInventoryStatics::GetAllItems(refusingDestination).IsEmpty());

	refusingDestination->bRefuseReceipt = false;
	TestEqual(TEXT("Explicit transfer accepts complete remaining selection"), UMounteaInventoryStatics::TransferItem(actor->PickupInventory, refusingDestination, beforeRefusal.GetGuid(), beforeRefusal.GetQuantity()), 3);
	const auto finalItems = UMounteaInventoryStatics::GetAllItems(refusingDestination);
	if (!TestEqual(TEXT("Complete UI-facing receipt creates one destination stack"), finalItems.Num(), 1))
		return false;
	TestEqual(TEXT("Complete UI-facing receipt retains world GUID"), finalItems[0].GetGuid(), original.GetGuid());
	TestEqual(TEXT("Complete UI-facing receipt transfers three remaining units"), finalItems[0].GetQuantity(), 3);
	TestFalse(TEXT("Complete UI-facing receipt destroys exhausted world actor"), IsValid(actor));
	TestEqual(TEXT("Complete UI-facing receipt depletes once"), actor->DepletedCalls, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaInventoryTransferTest, "Mountea.InventorySystem.Transfer.ExplicitHandover",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaInventoryTransferTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create normal transfer world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start normal transfer world"), testWorld.BeginPlayInTestWorld()))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto createInventory = [&]()
	{
		auto* owner = testWorld.GetTestWorld()->SpawnActor<AActor>();
		auto* inventory = NewObject<UMounteaPickupInventoryTestProbe>(owner);
		owner->AddInstanceComponent(inventory);
		inventory->RegisterComponent();
		return inventory;
	};
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 10;
	itemTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	itemTemplate->bHasDurability = true;
	itemTemplate->MaxDurability = 1.f;
	const FMounteaInventoryItem original(itemTemplate, 5, 0.375f);
	auto* source = createInventory();
	auto* splitDestination = createInventory();
	auto* fullDestination = createInventory();
	if (!TestTrue(TEXT("Seed ordinary source with AddItem"), UMounteaInventoryStatics::AddItem(source, original)))
		return false;

	const auto sourceBefore = UMounteaInventoryStatics::FindItem(source, FInventoryItemSearchParams(original.GetGuid()));
	source->bRefuseTransfer = true;
	const int32 refusedTransferCallsBefore = source->TransferCalls;
	TestEqual(TEXT("Canonical transfer honors source interface override"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), 2), 0);
	TestEqual(TEXT("Canonical transfer dispatches source override once"), source->TransferCalls, refusedTransferCallsBefore + 1);
	TestTrue(TEXT("Source override refusal preserves source stack"), UMounteaInventoryStatics::FindItem(source, FInventoryItemSearchParams(original.GetGuid())).HasSameStackState(sourceBefore));
	TestTrue(TEXT("Source override refusal leaves recipient empty"), UMounteaInventoryStatics::GetAllItems(splitDestination).IsEmpty());
	source->bRefuseTransfer = false;
	TestEqual(TEXT("Legacy transfer wrapper refuses same-inventory mutation"), UMounteaInventoryTransferStatics::TransferItemBetweenInventories(source, source, original.GetGuid(), 2), 0);
	TestEqual(TEXT("Zero transfer refuses mutation"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), 0), 0);
	TestEqual(TEXT("Negative transfer refuses mutation"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), -1), 0);
	TestEqual(TEXT("Missing source stack refuses mutation"), UMounteaInventoryStatics::TransferItem(source, splitDestination, FGuid::NewGuid(), 1), 0);
	TestTrue(TEXT("Rejected requests preserve source state"), UMounteaInventoryStatics::FindItem(source, FInventoryItemSearchParams(original.GetGuid())).HasSameStackState(sourceBefore));
	TestTrue(TEXT("Rejected requests preserve empty recipient"), UMounteaInventoryStatics::GetAllItems(splitDestination).IsEmpty());

	splitDestination->bRefuseValidation = true;
	TestEqual(TEXT("Explicit transfer honors recipient validation refusal"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), 2), 0);
	splitDestination->bRefuseValidation = false;
	splitDestination->bRefuseReceipt = true;
	TestEqual(TEXT("Explicit transfer honors recipient receipt refusal"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), 5), 0);
	TestTrue(TEXT("Recipient refusal preserves complete source state"), UMounteaInventoryStatics::FindItem(source, FInventoryItemSearchParams(original.GetGuid())).HasSameStackState(sourceBefore));
	TestTrue(TEXT("Recipient refusal adds nothing"), UMounteaInventoryStatics::GetAllItems(splitDestination).IsEmpty());
	splitDestination->bRefuseReceipt = false;

	splitDestination->ReceiptSource = source;
	splitDestination->ReceiptSourceGuid = original.GetGuid();
	const int32 addCallsBefore = splitDestination->AddCalls;
	TestEqual(TEXT("Normal inventory transfers a split quantity"), UMounteaInventoryStatics::TransferItem(source, splitDestination, original.GetGuid(), 2), 2);
	TestEqual(TEXT("Transfer dispatches recipient AddItem override"), splitDestination->AddCalls, addCallsBefore + 1);
	TestEqual(TEXT("Recipient AddItem runs before the source is reduced"), splitDestination->SourceQuantityDuringReceipt, 5);
	const auto splitItems = UMounteaInventoryStatics::GetAllItems(splitDestination);
	if (!TestEqual(TEXT("Split creates one recipient entry"), splitItems.Num(), 1))
		return false;
	TestTrue(TEXT("Split recipient has an independent GUID"), splitItems[0].GetGuid() != original.GetGuid());
	TestEqual(TEXT("Split recipient receives selected quantity"), splitItems[0].GetQuantity(), 2);
	TestEqual(TEXT("Split preserves instance durability"), splitItems[0].GetDurability(), original.GetDurability());
	TestTrue(TEXT("Split assigns recipient ownership"), splitItems[0].GetOwningInventory().GetObject() == splitDestination);
	TestEqual(TEXT("Split debits source exactly once"), UMounteaInventoryStatics::FindItem(source, FInventoryItemSearchParams(original.GetGuid())).GetQuantity(), 3);
	const int32 removeCallsBefore = source->RemoveCalls;
	TestEqual(TEXT("Normal inventory transfers its full remainder"), UMounteaInventoryStatics::TransferItem(source, fullDestination, original.GetGuid(), 3), 3);
	TestEqual(TEXT("Whole handover dispatches source RemoveItem override"), source->RemoveCalls, removeCallsBefore + 1);
	const auto fullItems = UMounteaInventoryStatics::GetAllItems(fullDestination);
	if (!TestEqual(TEXT("Full remainder creates one recipient entry"), fullItems.Num(), 1))
		return false;
	TestEqual(TEXT("Full remainder retains source GUID"), fullItems[0].GetGuid(), original.GetGuid());
	TestTrue(TEXT("Full remainder assigns recipient ownership"), fullItems[0].GetOwningInventory().GetObject() == fullDestination);
	TestTrue(TEXT("Full remainder removes source entry"), UMounteaInventoryStatics::GetAllItems(source).IsEmpty());

	auto* limitedDestination = createInventory();
	const FMounteaInventoryItem existing(itemTemplate, 8, original.GetDurability());
	if (!TestTrue(TEXT("Seed recipient near its stack limit"), UMounteaInventoryStatics::AddItem(limitedDestination, existing)))
		return false;
	TestEqual(TEXT("Explicit transfer accepts only available stack capacity"), UMounteaInventoryStatics::TransferItem(fullDestination, limitedDestination, original.GetGuid(), 3), 2);
	TestEqual(TEXT("Partial fit fills recipient to maximum"), UMounteaInventoryStatics::GetAllItems(limitedDestination)[0].GetQuantity(), 10);
	TestEqual(TEXT("Partial fit retains recipient identity"), UMounteaInventoryStatics::GetAllItems(limitedDestination)[0].GetGuid(), existing.GetGuid());
	TestEqual(TEXT("Partial fit leaves unaccepted source quantity"), UMounteaInventoryStatics::FindItem(fullDestination, FInventoryItemSearchParams(original.GetGuid())).GetQuantity(), 1);
	TestEqual(TEXT("Full recipient refuses further transfer"), UMounteaInventoryStatics::TransferItem(fullDestination, limitedDestination, original.GetGuid(), 1), 0);
	TestEqual(TEXT("Full recipient refusal preserves remainder"), UMounteaInventoryStatics::FindItem(fullDestination, FInventoryItemSearchParams(original.GetGuid())).GetQuantity(), 1);

	auto* refusingSource = createInventory();
	auto* creditedRecipient = createInventory();
	const FMounteaInventoryItem refusedRemovalItem(itemTemplate, 1);
	if (!TestTrue(TEXT("Seed source that refuses removal"), UMounteaInventoryStatics::AddItem(refusingSource, refusedRemovalItem)))
		return false;
	refusingSource->bRefuseRemoval = true;
	TestEqual(TEXT("Failed source removal reports no completed transfer"), UMounteaInventoryStatics::TransferItem(refusingSource, creditedRecipient, refusedRemovalItem.GetGuid(), 1), 0);
	TestEqual(TEXT("Source RemoveItem override receives the handover"), refusingSource->RemoveCalls, 1);
	TestEqual(TEXT("Failed removal leaves the source untouched"), UMounteaInventoryStatics::FindItem(refusingSource, FInventoryItemSearchParams(refusedRemovalItem.GetGuid())).GetQuantity(), 1);
	TestEqual(TEXT("Failed removal leaves the accepted recipient credit in place"), UMounteaInventoryStatics::FindItem(creditedRecipient, FInventoryItemSearchParams(refusedRemovalItem.GetGuid())).GetQuantity(), 1);

	const auto ownedSelection = UMounteaInventoryStatics::FindItem(fullDestination, FInventoryItemSearchParams(original.GetGuid()));
	const FMounteaInventoryItem independentItem(itemTemplate, 1);
	TestTrue(TEXT("Ordinary AddItem accepts an independent addition"), UMounteaInventoryStatics::AddItem(source, independentItem));
	TestTrue(TEXT("Ordinary RemoveItem removes only the addressed inventory entry"), UMounteaInventoryStatics::RemoveItem(source, independentItem.GetGuid()));
	TestTrue(TEXT("Ordinary RemoveItem preserves the other inventory"), UMounteaInventoryStatics::FindItem(fullDestination, FInventoryItemSearchParams(original.GetGuid())).HasSameStackState(ownedSelection));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaShippedPickupTest, "Mountea.InventorySystem.Drop.ShippedPickupTemplates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaShippedPickupTest::RunTest(const FString& Parameters)
{
	const FName pickupFunctions[] =
	{
		TEXT("GetPickupCapacity"),
		TEXT("ReceivePickupStack"),
		TEXT("InitializePickup"),
		TEXT("CanInitializePickup"),
		TEXT("GetPickupInventory"),
		TEXT("GetPickupItem"),
		TEXT("UpdatePickupQuantity"),
		TEXT("CollectPickup")
	};
	for (const FName functionName : pickupFunctions)
	{
		TestNull(FString::Printf(TEXT("Generic inventory interface does not reflect %s"), *functionName.ToString()),
			UMounteaAdvancedInventoryInterface::StaticClass()->FindFunctionByName(functionName));
		TestNull(FString::Printf(TEXT("Generic inventory component does not reflect %s"), *functionName.ToString()),
			UMounteaInventoryComponent::StaticClass()->FindFunctionByName(functionName));
		TestNull(FString::Printf(TEXT("Generic equipment base does not reflect %s"), *functionName.ToString()),
			AMounteaEquipmentItemBase::StaticClass()->FindFunctionByName(functionName));
	}
	TestFalse(TEXT("Native equipment base does not implement pickup contract"),
		AMounteaEquipmentItemBase::StaticClass()->ImplementsInterface(UMounteaInventoryPickup::StaticClass()));

	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create shipped pickup world"), testWorld.CreateTestWorld(EWorldType::GamePreview)) ||
		!TestTrue(TEXT("Start shipped pickup world"), testWorld.BeginPlayInTestWorld()))
		return false;

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->AdvancedInventorySettingsConfig;
	ON_SCOPE_EXIT
	{
		settings->AdvancedInventorySettingsConfig = previousConfig;
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* config = NewObject<UMounteaAdvancedInventorySettingsConfig>();
	auto* dropConfig = NewObject<UMounteaInventoryDropConfig>();
	dropConfig->SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	config->TemplatesConfig.Add(TEXT("ItemDropConfig"), dropConfig);
	settings->AdvancedInventorySettingsConfig = config;
	auto* world = testWorld.GetTestWorld();
	auto* owner = world->SpawnActor<AActor>();
	auto* root = NewObject<USceneComponent>(owner);
	owner->SetRootComponent(root);
	root->RegisterComponent();
	auto* inventory = NewObject<UMounteaInventoryComponent>(owner);
	owner->AddInstanceComponent(inventory);
	inventory->RegisterComponent();

	auto* equipmentBaseClass = LoadClass<AActor>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Blueprints/BaseClasses/BP_EquipmentItemBase.BP_EquipmentItemBase_C"));
	if (!TestNotNull(TEXT("Load shared equipment Blueprint base"), equipmentBaseClass))
		return false;
	TestFalse(TEXT("Shared equipment Blueprint base does not implement pickup contract"),
		equipmentBaseClass->ImplementsInterface(UMounteaInventoryPickup::StaticClass()));
	TestFalse(TEXT("Shared equipment Blueprint base is not an eligible pickup class"),
		UMounteaInventoryPickupStatics::IsValidPickupClass(TSoftClassPtr<AActor>(equipmentBaseClass)));
	for (const FName functionName : pickupFunctions)
	{
		TestNull(FString::Printf(TEXT("Shared equipment Blueprint base does not reflect %s"), *functionName.ToString()),
			equipmentBaseClass->FindFunctionByName(functionName));
	}
	auto* equipmentBase = world->SpawnActor<AActor>(equipmentBaseClass);
	if (!TestNotNull(TEXT("Spawn shared equipment Blueprint base"), equipmentBase))
		return false;
	TArray<UMounteaInventoryPickupComponent*> inheritedPickups;
	equipmentBase->GetComponents<UMounteaInventoryPickupComponent>(inheritedPickups);
	TestTrue(TEXT("Shared equipment base does not supply an inherited pickup component"), inheritedPickups.IsEmpty());
	TestNull(TEXT("Shared equipment base does not expose a pickup inventory"), UMounteaInventoryPickupStatics::GetPickupInventory(equipmentBase));
	equipmentBase->Destroy();

	auto* componentPickupClass = LoadClass<AActor>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Blueprints/BaseClasses/BP_DropItem.BP_DropItem_C"));
	if (!TestNotNull(TEXT("Load component-only Drop Blueprint"), componentPickupClass))
		return false;

	TestFalse(TEXT("BP_DropItem relies on its component instead of an actor interface"), componentPickupClass->ImplementsInterface(UMounteaInventoryPickup::StaticClass()));
	TestTrue(TEXT("BP_DropItem authored component makes its class eligible"), UMounteaInventoryPickupStatics::IsValidPickupClass(componentPickupClass));
	auto* componentTemplate = NewObject<UMounteaInventoryItemTemplate>();
	componentTemplate->MaxQuantity = 10;
	componentTemplate->ItemFlags |= static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	componentTemplate->SpawnActor = componentPickupClass;
	const FSoftObjectPath selectedActorPath = componentTemplate->SpawnActor.ToSoftObjectPath();
	auto* spawnActorProperty = FindFProperty<FProperty>(UMounteaInventoryItemTemplate::StaticClass(), GET_MEMBER_NAME_CHECKED(UMounteaInventoryItemTemplate, SpawnActor));
	if (!TestNotNull(TEXT("Find editable SpawnActor property"), spawnActorProperty))
		return false;
	TestFalse(TEXT("SpawnActor picker does not require the actor itself to implement pickup"), spawnActorProperty->HasMetaData(TEXT("MustImplement")));
	FPropertyChangedEvent spawnActorChanged(spawnActorProperty, EPropertyChangeType::ValueSet);
	static_cast<UObject*>(componentTemplate)->PostEditChangeProperty(spawnActorChanged);
	TestEqual(TEXT("Editor property validation retains component-only Blueprint selection"), componentTemplate->SpawnActor.ToSoftObjectPath(), selectedActorPath);

	if (!TestTrue(TEXT("Source accepts component-only pickup template"), UMounteaInventoryStatics::AddItemFromTemplate(inventory, componentTemplate, 3)))
		return false;
	const auto componentSourceItems = UMounteaInventoryStatics::GetAllItems(inventory);
	if (!TestEqual(TEXT("Component-only test starts with one source stack"), componentSourceItems.Num(), 1))
		return false;
	const FGuid componentSourceGuid = componentSourceItems[0].GetGuid();
	AActor* componentPickupActor = nullptr;
	const auto componentListener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* Actor)
	{
		if (Actor->IsA(componentPickupClass))
			componentPickupActor = Actor;
	}));
	ON_SCOPE_EXIT
	{
		world->RemoveOnActorSpawnedHandler(componentListener);
	};

	if (!TestTrue(TEXT("Drop spawns component-only BP_DropItem"), UMounteaInventoryStatics::DropItem(inventory, componentSourceGuid, 2)) ||
		!TestNotNull(TEXT("Component-only Blueprint was actually spawned"), componentPickupActor))
		return false;
	auto* componentPickupInventory = UMounteaInventoryPickupStatics::GetPickupInventory(componentPickupActor);
	if (!TestNotNull(TEXT("Component-only Blueprint resolves its authored pickup inventory"), componentPickupInventory))
		return false;
	TArray<UMounteaInventoryPickupComponent*> componentPickups;
	componentPickupActor->GetComponents<UMounteaInventoryPickupComponent>(componentPickups);
	TestEqual(TEXT("Drop reuses BP_DropItem's single authored component"), componentPickups.Num(), 1);
	TestTrue(TEXT("Resolved component belongs to BP_DropItem"), componentPickupInventory->GetOwner() == componentPickupActor);
	const auto componentItem = UMounteaInventoryPickupStatics::GetPickupItem(componentPickupActor);
	TestEqual(TEXT("BP_DropItem stores selected drop quantity"), componentItem.GetQuantity(), 2);
	TestTrue(TEXT("BP_DropItem stores selected template"), componentItem.GetTemplate() == componentTemplate);
	TestTrue(TEXT("BP_DropItem split has independent identity"), componentItem.GetGuid() != componentSourceGuid);
	TestTrue(TEXT("BP_DropItem stores its stack in the authored component"), componentItem.GetOwningInventory().GetObject() == componentPickupInventory);
	TestTrue(TEXT("Actor and component expose identical initialized state"), componentItem.HasSameStackState(UMounteaInventoryPickupStatics::GetPickupItem(componentPickupInventory)));
	TestEqual(TEXT("Component-only drop debits exactly the selected quantity"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(componentSourceGuid)).GetQuantity(), 1);

	auto* recipientOwner = world->SpawnActor<AActor>();
	auto* recipient = NewObject<UMounteaInventoryComponent>(recipientOwner);
	recipientOwner->AddInstanceComponent(recipient);
	recipient->RegisterComponent();
	TestEqual(TEXT("Component-only Blueprint collects through its actor"), UMounteaInventoryPickupStatics::CollectPickup(componentPickupActor, recipient, 1), 1);
	TestEqual(TEXT("Partial component-only collection leaves one world unit"), UMounteaInventoryPickupStatics::GetPickupItem(componentPickupActor).GetQuantity(), 1);
	TestTrue(TEXT("Partial component-only collection leaves its actor alive"), IsValid(componentPickupActor));
	TestEqual(TEXT("Component-only Blueprint collects through its component"), UMounteaInventoryPickupStatics::CollectPickup(componentPickupInventory, recipient, 1), 1);
	TestFalse(TEXT("Exhausted component-only Blueprint destroys its actor"), IsValid(componentPickupActor));
	const auto collectedItems = UMounteaInventoryStatics::GetAllItems(recipient);
	if (!TestEqual(TEXT("Component-only collection produces one recipient stack"), collectedItems.Num(), 1))
		return false;
	TestEqual(TEXT("Component-only recipient receives exactly both dropped units"), collectedItems[0].GetQuantity(), 2);
	TestTrue(TEXT("Collected component-only item retains its template"), collectedItems[0].GetTemplate() == componentTemplate);
	TestTrue(TEXT("Collected component-only item belongs to recipient"), collectedItems[0].GetOwningInventory().GetObject() == recipient);
	UMounteaInventoryStatics::ClearInventory(inventory);

	const TCHAR* templatePaths[] =
	{
		TEXT("/MounteaAdvancedInventorySystem/Data/Items/ShortSword.ShortSword"),
		TEXT("/MounteaAdvancedInventorySystem/Data/Items/VitalityDraught.VitalityDraught")
	};
	for (const TCHAR* templatePath : templatePaths)
	{
		auto* itemTemplate = LoadObject<UMounteaInventoryItemTemplate>(nullptr, templatePath);
		if (!TestNotNull(FString::Printf(TEXT("Load shipped item %s"), templatePath), itemTemplate))
			return false;
		auto* pickupClass = itemTemplate->SpawnActor.LoadSynchronous();
		if (!TestNotNull(TEXT("Load shipped pickup actor Blueprint class"), pickupClass))
			return false;
		const bool isPickupClass = UMounteaInventoryPickupStatics::IsValidPickupClass(itemTemplate->SpawnActor);
		auto* configuredActor = world->SpawnActor<AActor>(pickupClass);
		if (!TestNotNull(TEXT("Spawn configured class to inspect its authored providers"), configuredActor))
			return false;
		TInlineComponentArray<UActorComponent*> authoredComponents(configuredActor);
		bool hasPickupProvider = pickupClass->ImplementsInterface(UMounteaInventoryPickup::StaticClass());
		for (const auto* component : authoredComponents)
		{
			hasPickupProvider |= component->GetClass()->ImplementsInterface(UMounteaInventoryPickup::StaticClass());
		}
		TestEqual(TEXT("Configured class eligibility matches actor or authored component pickup contract"), isPickupClass, hasPickupProvider);
		configuredActor->Destroy();
		TestTrue(TEXT("Source inventory accepts shipped item"), UMounteaInventoryStatics::AddItemFromTemplate(inventory, itemTemplate, 1));
		const auto sourceItems = UMounteaInventoryStatics::GetAllItems(inventory);
		if (!TestEqual(TEXT("One shipped source stack exists"), sourceItems.Num(), 1))
			return false;
		const FGuid sourceGuid = sourceItems[0].GetGuid();
		AActor* spawnedPickup = nullptr;
		const auto listener = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&](AActor* Actor)
		{
			if (Actor->IsA(pickupClass))
				spawnedPickup = Actor;
		}));
		ON_SCOPE_EXIT
		{
			world->RemoveOnActorSpawnedHandler(listener);
		};
		if (!isPickupClass)
		{
			TestFalse(TEXT("Configured equipment actor without pickup opt-in refuses drop"), UMounteaInventoryStatics::DropItem(inventory, sourceGuid, 1));
			TestNull(TEXT("Refused equipment class creates no actor"), spawnedPickup);
			const auto remainingItems = UMounteaInventoryStatics::GetAllItems(inventory);
			if (!TestEqual(TEXT("Refused equipment drop preserves source entry"), remainingItems.Num(), 1))
				return false;
			TestTrue(TEXT("Refused equipment drop preserves every source stack field"), remainingItems[0].HasSameStackState(sourceItems[0]));
			TestTrue(TEXT("Refused equipment drop preserves source owner"), remainingItems[0].GetOwningInventory().GetObject() == inventory);
			UMounteaInventoryStatics::ClearInventory(inventory);
			continue;
		}
		if (!TestTrue(TEXT("Real shipped Blueprint accepts initialization through DropItem"), UMounteaInventoryStatics::DropItem(inventory, sourceGuid, 1)) ||
			!TestNotNull(TEXT("Real shipped actor Blueprint spawned"), spawnedPickup))
			return false;
		auto* pickupInventory = UMounteaInventoryPickupStatics::GetPickupInventory(spawnedPickup);
		if (!TestNotNull(TEXT("Shipped actor exposes its own pickup inventory"), pickupInventory))
			return false;
		TestTrue(TEXT("Shipped pickup component belongs to its actor"), pickupInventory->GetOwner() == spawnedPickup);
		TArray<UMounteaInventoryPickupComponent*> components;
		spawnedPickup->GetComponents<UMounteaInventoryPickupComponent>(components);
		TestEqual(TEXT("Shipped actor has exactly one authored pickup inventory"), components.Num(), 1);
		const auto pickupItems = UMounteaInventoryStatics::GetAllItems(pickupInventory);
		if (!TestEqual(TEXT("Shipped Blueprint initialized one actual inherited inventory entry"), pickupItems.Num(), 1))
			return false;
		TestTrue(TEXT("Shipped Blueprint preserves loaded template"), pickupItems[0].GetTemplate() == itemTemplate);
		TestEqual(TEXT("Shipped Blueprint preserves whole-stack GUID"), pickupItems[0].GetGuid(), sourceGuid);
		TestEqual(TEXT("Shipped Blueprint stores the dropped quantity"), pickupItems[0].GetQuantity(), 1);
		TestTrue(TEXT("Shipped Blueprint assigns pickup inventory ownership"), pickupItems[0].GetOwningInventory().GetObject() == pickupInventory);
		TestTrue(TEXT("Public actor getter reads its actual inventory entry"), UMounteaInventoryPickupStatics::GetPickupItem(spawnedPickup).HasSameStackState(pickupItems[0]));
		TestTrue(TEXT("Loot inventory lookup resolves shipped actor's component"), UMounteaInventoryStatics::GetInventoryInterface(spawnedPickup).GetObject() == pickupInventory);
		TestTrue(TEXT("Successful shipped drop empties source inventory"), UMounteaInventoryStatics::GetAllItems(inventory).IsEmpty());
		spawnedPickup->Destroy();
	}
	return true;
}

#endif
