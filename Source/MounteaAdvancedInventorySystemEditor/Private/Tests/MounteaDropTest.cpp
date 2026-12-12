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

#endif
