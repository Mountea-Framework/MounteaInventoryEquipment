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
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MounteaAdvancedInventoryLoadoutComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventoryUIConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryModalStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "Widgets/Modals/MounteaAdvancedInventoryModalBaseWidget.h"
#include "Widgets/Modals/MounteaAdvancedInventoryModalContentBaseWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaLootModalTest, "Mountea.InventorySystem.Loot.V3CorpseOverlap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaLootModalTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create an isolated game world"), testWorld.CreateTestWorld(EWorldType::Game)))
		return false;

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousUI = settings->GlobalUIConfig;
	const auto previousInventoryUI = settings->AdvancedInventoryUISettingsConfig;
	const auto previousGlobal = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalUIConfig = previousUI;
		settings->AdvancedInventoryUISettingsConfig = previousInventoryUI;
		settings->GlobalConfig = previousGlobal;
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	settings->GlobalUIConfig = LoadObject<UMounteaAdvancedInventoryGlobalUIConfig>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/Config/V3/DA_V3_GlobalUI.DA_V3_GlobalUI"));
	settings->AdvancedInventoryUISettingsConfig = LoadObject<UMounteaAdvancedInventoryUIConfig>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/Config/V3/DA_V3_InventoryUI.DA_V3_InventoryUI"));
	settings->GlobalConfig = LoadObject<UMounteaAdvancedInventoryGlobalConfig>(nullptr,
		TEXT("/MounteaAdvancedInventorySystem/Data/Config/DefaultMounteaGlobalConfig.DefaultMounteaGlobalConfig"));
	auto* ui = settings->GlobalUIConfig.Get();
	if (!TestNotNull(TEXT("V3 global UI"), ui))
		return false;

	const auto* loot = ui->Modals.Find(TEXT("Loot.Open"));
	if (!TestNotNull(TEXT("Registered loot modal"), loot))
		return false;
	TestTrue(TEXT("Open is selectable"), ui->ModalTypes.Contains(TEXT("Loot.Open")));
	TestEqual(TEXT("Open uses the V3 loot panel"), loot->WidgetClass.ToSoftObjectPath().GetAssetName(), FString(TEXT("WBP_V3_ModalContent_Loot_C")));
	TestTrue(TEXT("Take uses the quantity slider"), ui->Modals.FindRef(TEXT("Loot.TakeItem")).WidgetClass.ToSoftObjectPath().GetAssetName() == TEXT("WBP_V3_ModalContent_QuantitySlider_C"));
	FMounteaModalsConfig row{};
	TestTrue(TEXT("Loot window stays open"), UMounteaInventoryModalStatics::GetModalConfigFromDataTables(TEXT("LootOpen"), row) && !row.bAutoClose && !row.Title.IsEmpty());
	TestTrue(TEXT("Quantity dialog has a row"), UMounteaInventoryModalStatics::GetModalConfigFromDataTables(TEXT("LootTakeItem"), row));

	auto* world = testWorld.GetTestWorld();
	auto* corpseClass = LoadClass<AActor>(nullptr, TEXT("/MounteaAdvancedInventorySystem/Blueprints/LevelExample/Lootable/BP_LootableCorpse.BP_LootableCorpse_C"));
	if (!TestNotNull(TEXT("Example corpse class"), corpseClass))
		return false;
	auto* corpse = world->SpawnActor<AActor>(corpseClass, FVector(1000, 0, 0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Example corpse"), corpse))
		return false;
	// Exercise the real overlap graph without loading example equipment or items in the test world.
	if (auto* loadout = corpse->FindComponentByClass<UMounteaAdvancedInventoryLoadoutComponent>())
		loadout->DestroyComponent();
	auto* trigger = corpse->FindComponentByClass<UBoxComponent>();
	auto* source = corpse->FindComponentByClass<UMounteaInventoryComponent>();
	if (!TestNotNull(TEXT("Corpse trigger"), trigger) || !TestNotNull(TEXT("Corpse inventory"), source) ||
		!TestTrue(TEXT("Begin play"), testWorld.BeginPlayInTestWorld()))
		return false;

	auto* player = NewObject<ULocalPlayer>(GEngine);
	player->PlayerAdded(nullptr, player->GetControllerId());
	ON_SCOPE_EXIT
	{
		player->PlayerRemoved();
	};
	auto* controller = world->SpawnActor<APlayerController>();
	controller->SetPlayer(player);
	auto* character = world->SpawnActor<ACharacter>();
	auto* inventory = NewObject<UMounteaInventoryComponent>(character);
	character->AddInstanceComponent(inventory);
	inventory->RegisterComponent();
	TestFalse(TEXT("Standalone world actors are not local players"), UMounteaInventorySystemStatics::IsLocalPlayer(corpse));
	TestFalse(TEXT("An unpossessed pawn is not a local player"), UMounteaInventorySystemStatics::IsLocalPlayer(character));
	controller->Possess(character);
	TestTrue(TEXT("Local player pawn passes the guard"), UMounteaInventorySystemStatics::IsLocalPlayer(character));

	auto* hud = player->GetSubsystem<UMounteaAdvancedInventorySharedHUDSubsystem>();
	auto* wrapper = CreateWidget<UUserWidget>(controller, ui->UserInterfaceWrapperClass.LoadSynchronous());
	if (!TestNotNull(TEXT("Shared HUD"), hud) || !TestNotNull(TEXT("V3 wrapper"), wrapper))
		return false;
	auto* wrapperProperty = FindFProperty<FObjectPropertyBase>(hud->GetClass(), TEXT("SharedUserInterface"));
	auto* modalProperty = FindFProperty<FObjectPropertyBase>(wrapper->GetClass(), TEXT("ModalWidget"));
	if (!TestNotNull(TEXT("Wrapper slot"), wrapperProperty) || !TestNotNull(TEXT("Modal slot"), modalProperty))
		return false;
	wrapperProperty->SetObjectPropertyValue_InContainer(hud, wrapper);
	IMounteaInventorySystemWrapperWidgetInterface::Execute_InitializeWrapperWidget(wrapper, hud);

	TestNull(TEXT("No modal outside the trigger"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	character->SetActorLocation(trigger->GetComponentLocation());
	TestTrue(TEXT("Player capsule enters the trigger"), trigger->IsOverlappingComponent(character->GetCapsuleComponent()));
	auto* modal = Cast<UMounteaAdvancedInventoryModalBaseWidget>(modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	if (!TestNotNull(TEXT("Overlap opens the V3 modal host"), modal))
		return false;
	auto* content = Cast<UMounteaAdvancedInventoryModalContentBaseWidget>(modal->CurrentModalContentWidget);
	if (!TestNotNull(TEXT("Loot content was mounted"), content))
		return false;
	TestTrue(TEXT("Content matches the Global UI route"), content->GetClass() == loot->WidgetClass.LoadSynchronous());
	TestTrue(TEXT("Player receives the loot"), UMounteaInventoryModalStatics::GetModalInitiator(modal) == inventory);
	UObject* actualSource = nullptr;
	TestTrue(TEXT("Corpse supplies the loot"), UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(
		content->IncomingPayload, TEXT("sourceInventory"), actualSource) && actualSource == source);
	UMounteaInventoryModalStatics::CancelModalWindow(modal);
	TestNull(TEXT("Cancel releases the active modal"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	return true;
}

#endif
