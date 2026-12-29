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
#include "Blueprint/WidgetTree.h"
#include "Components/BoxComponent.h"
#include "Components/Button.h"
#include "Components/CapsuleComponent.h"
#include "Components/MounteaAdvancedInventoryLoadoutComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Components/Slider.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Engine/Engine.h"
#include "Engine/LatentActionManager.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Helpers/MounteaJsonObject.h"
#include "Input/Events.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Misc/App.h"
#include "Misc/ScopeExit.h"
#include "MounteaSharedHUDStateTestListener.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventoryUIConfig.h"
#include "Settings/TemplatesConfig/MounteaLootingWidgetConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Statics/MounteaInventoryGenericWidgetStatics.h"
#include "Statics/MounteaInventoryModalStatics.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"
#include "Statics/MounteaInventorySystemStatics.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "TimerManager.h"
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
	TestTrue(TEXT("Loot window has a title and no automatic timeout"), UMounteaInventoryModalStatics::GetModalConfigFromDataTables(TEXT("LootOpen"), row) && !row.bAutoClose && !row.Title.IsEmpty());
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

	// A preview has no local player. The host still needs to mount content when the request arrives.
	auto* preview = UMounteaInventoryModalStatics::CreateModalWindowWidget(world, nullptr);
	auto* previewHost = Cast<IMounteaAdvancedInventoryModalWidgetInterface>(preview);
	if (!TestNotNull(TEXT("Preview modal host"), previewHost))
		return false;
	TestTrue(TEXT("The host binds presentation without a player"), previewHost->GetOnModalContentAddedToModalWindowHandle().IsBound());
	const FGameplayTag modalTag = UMounteaInventoryGenericWidgetStatics::GetWidgetTag(preview);
	if (!TestTrue(TEXT("V3 modal host declares its widget state"), modalTag.IsValid()))
		return false;
	TestTrue(TEXT("V3 Global UI counts the modal as interactive"), ui->InteractiveWidgetStates.HasTagExact(modalTag));
	UMounteaInventoryModalStatics::CancelModalWindow(preview);

	// A simulated click should resolve the platform key even when the pointer has a separate binding.
	{
		const FGameplayTagContainer modalStates(modalTag);
		const TSet<FKey> pressedButtons;
		const FPointerEvent click(0, FVector2D::ZeroVector, FVector2D::ZeroVector, pressedButtons, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FMounteaWidgetInputActionMapping takeAll;
		FMounteaWidgetInputActionMapping back;
		if (!TestTrue(TEXT("Resolve Take All for remapping"), UMounteaInventoryUIStatics::FindUIActionMappingByKey(
			EKeys::R, FModifierKeysState(), modalStates, ui->UIActionMappings, takeAll)) ||
			!TestTrue(TEXT("Resolve Back for remapping"), UMounteaInventoryUIStatics::FindUIActionMappingByKey(
			EKeys::Escape, FModifierKeysState(), modalStates, ui->UIActionMappings, back)))
			return false;

		takeAll.Keys.Reset();
		takeAll.Keys.Add(EKeys::Virtual_Accept);
		back.Keys.Reset();
		back.Keys.Add(EKeys::Virtual_Accept);
		back.InputPriority = takeAll.InputPriority + 1;
		FMounteaWidgetInputActionMapping mouseOnly;
		mouseOnly.Keys.Add(EKeys::LeftMouseButton);

		TArray<FMounteaWidgetInputActionMapping> matches;
		auto resolve = [&]()
		{
			return UMounteaInventoryUIStatics::FindUIActionMappingsFromVirtualAccept(click, modalStates, {takeAll, back, mouseOnly}, matches);
		};
		TestTrue(TEXT("Virtual accept returns all matches in priority order"), resolve() && matches.Num() == 2 &&
			matches[0].ActionTag == back.ActionTag && matches[1].ActionTag == takeAll.ActionTag);
		back.BlacklistedWidgetStates.AddTag(modalTag);
		TestTrue(TEXT("Modal blacklist excludes Back"), resolve() && matches.Num() == 1 && matches[0].ActionTag == takeAll.ActionTag);
		takeAll.Keys.Reset();
		TestFalse(TEXT("Unbound virtual accept ignores the mouse binding"), resolve());
		TestTrue(TEXT("Unbound virtual accept clears previous matches"), matches.IsEmpty());
	}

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

	auto* listener = NewObject<UMounteaSharedHUDStateTestListener>();
	FMounteaActiveWidgetStateChangedBinding binding;
	binding.BindDynamic(listener, &UMounteaSharedHUDStateTestListener::Record);
	bool active = false;
	TestTrue(TEXT("Bind to the local HUD"), UMounteaInventoryBaseUIStatics::BindToOnActiveWidgetStateChanged(hud, binding, active));
	TestFalse(TEXT("No interactive modal before overlap"), active);

	TestNull(TEXT("No modal outside the trigger"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	auto* config = Cast<UMounteaLootingWidgetConfig>(UMounteaInventoryUIStatics::GetUITemplateConfig(TEXT("LootModal")));
	if (!TestNotNull(TEXT("Loot template"), config) || !TestNotNull(TEXT("Configured Take"), config->LootAction.Get()) ||
		!TestNotNull(TEXT("Configured Take all"), config->LootAllAction.Get()))
		return false;

	const auto executeAction = GET_FUNCTION_NAME_CHECKED(UMounteaInventoryScriptableAction, ExecuteInventoryAction);
	for (const auto* action : {config->LootAction.Get(), config->LootAllAction.Get()})
	{
		const auto* actionClass = action->GetClass();
		TestTrue(*FString::Printf(TEXT("%s derives directly from Scriptable Action"), *actionClass->GetName()),
			actionClass->GetSuperClass() == UMounteaInventoryScriptableAction::StaticClass());
		TestTrue(*FString::Printf(TEXT("%s implements execution in Blueprint"), *actionClass->GetName()),
			actionClass->IsFunctionImplementedInScript(executeAction));
	}

	TGuardValue<bool> allowAll(config->bAllowLootAll, true);
	auto* stack = NewObject<UMounteaInventoryItemTemplate>();
	stack->MaxQuantity = 10;
	stack->ItemFlags = static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable);
	auto* single = NewObject<UMounteaInventoryItemTemplate>();
	single->MaxQuantity = 1;
	auto* extra = NewObject<UMounteaInventoryItemTemplate>();
	extra->MaxQuantity = 1;
	if (!TestTrue(TEXT("Add a stack to the corpse"), UMounteaInventoryStatics::AddItemFromTemplate(source, stack, 5)) ||
		!TestTrue(TEXT("Add a single item to the corpse"), UMounteaInventoryStatics::AddItemFromTemplate(source, single, 1)))
		return false;

	const FVector outside = character->GetActorLocation();
	auto reenter = [this, character, trigger, outside]()
	{
		character->SetActorLocation(outside);
		TestFalse(TEXT("Player leaves the corpse trigger"), trigger->IsOverlappingComponent(character->GetCapsuleComponent()));
		character->SetActorLocation(trigger->GetComponentLocation());
		TestTrue(TEXT("Player re-enters the corpse trigger"), trigger->IsOverlappingComponent(character->GetCapsuleComponent()));
	};
	auto currentModal = [wrapper, modalProperty]()
	{
		return Cast<UMounteaAdvancedInventoryModalBaseWidget>(modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	};

	character->SetActorLocation(trigger->GetComponentLocation());
	TestTrue(TEXT("Player capsule enters the trigger"), trigger->IsOverlappingComponent(character->GetCapsuleComponent()));
	auto* modal = currentModal();
	if (!TestNotNull(TEXT("Overlap opens the V3 modal host"), modal))
		return false;
	TestTrue(TEXT("Loot alone activates the HUD"), listener->Received == TArray<bool>{true});
	auto* content = Cast<UMounteaAdvancedInventoryModalContentBaseWidget>(modal->CurrentModalContentWidget);
	if (!TestNotNull(TEXT("Loot content was mounted"), content))
		return false;
	TestTrue(TEXT("Content matches the Global UI route"), content->GetClass() == loot->WidgetClass.LoadSynchronous());
	TestTrue(TEXT("The loot Blueprint extends the shared modal content base directly"),
		content->GetClass()->GetSuperClass() == UMounteaAdvancedInventoryModalContentBaseWidget::StaticClass());
	auto checkSourceBindings = [this, source, corpse, content](bool Expected)
	{
		auto* events = CastChecked<IMounteaAdvancedInventoryInterface>(source);
		TestEqual(TEXT("Loot panel listens for additions while open"), events->GetOnItemAddedEventHandle().GetAllObjects().Contains(content), Expected);
		TestEqual(TEXT("Loot panel listens for removals while open"), events->GetOnItemRemovedEventHandle().GetAllObjects().Contains(content), Expected);
		TestEqual(TEXT("Loot panel listens for quantity changes while open"), events->GetOnItemQuantityChangedEventHandle().GetAllObjects().Contains(content), Expected);
		const auto destroyed = corpse->OnDestroyed.GetShared();
		TestEqual(TEXT("Loot panel listens for corpse destruction while open"), destroyed && destroyed->GetAllObjects().Contains(content), Expected);
	};
	checkSourceBindings(true);
	TestTrue(TEXT("Player receives the loot"), UMounteaInventoryModalStatics::GetModalInitiator(modal) == inventory);
	UObject* actualSource = nullptr;
	TestTrue(TEXT("Corpse supplies the loot"), UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(
		content->IncomingPayload, TEXT("sourceInventory"), actualSource) && actualSource == source);

	// Exercise the wrapper's configured bindings and modal routing, including state filtering.
	auto press = [this, wrapper](const FKey& Key)
	{
		const FKeyEvent event(Key, FModifierKeysState(), 0, false, 0, 0);
		TestTrue(*FString::Printf(TEXT("Wrapper handles %s"), *Key.ToString()), wrapper->OnKeyDown(FGeometry(), event).NativeReply.IsEventHandled());
	};
	auto moveStick = [this, wrapper](const FKey& Axis)
	{
		for (const float value : {1.f, 0.f, -1.f, 0.f})
		{
			const FAnalogInputEvent event(Axis, FModifierKeysState(), 0, false, 0, 0, value);
			TestTrue(TEXT("Left stick cannot trigger default Slate navigation"), wrapper->OnAnalogValueChanged(FGeometry(), event).NativeReply.IsEventHandled());
		}
	};
	auto stackCount = [stack](UMounteaInventoryComponent* Owner)
	{
		return UMounteaInventoryStatics::FindItem(Owner, FInventoryItemSearchParams(stack)).GetQuantity();
	};

	auto* rowClass = config->LootRowWidgetClass.LoadSynchronous();
	if (!TestNotNull(TEXT("Configured loot row"), rowClass))
		return false;
	auto* payloadProperty = FindFProperty<FObjectPropertyBase>(rowClass, TEXT("RowPayload"));
	if (!TestNotNull(TEXT("V3 loot rows retain their JSON request"), payloadProperty))
		return false;

	auto getRows = [world, content, rowClass]()
	{
		// The panel creates its rows in the async class load callback. The isolated test world does not tick.
		auto& latentActions = world->GetLatentActionManager();
		latentActions.BeginFrame();
		latentActions.ProcessLatentActions(content, 1.f / 60.f);

		TArray<UUserWidget*> rows;
		content->WidgetTree->ForEachWidget([&rows, rowClass](UWidget* Widget)
		{
			if (Widget->IsA(rowClass))
				rows.Add(CastChecked<UUserWidget>(Widget));
		});
		return rows;
	};
	auto getRequest = [payloadProperty](UUserWidget* Row)
	{
		return Cast<UMounteaJsonObject>(payloadProperty->GetObjectPropertyValue_InContainer(Row));
	};
	auto checkSelection = [this, &getRows, &getRequest, source, content](int32 SelectedIndex)
	{
		const auto rows = getRows();
		const auto items = UMounteaInventoryStatics::GetAllItems(source);
		if (!TestEqual(TEXT("One row per source stack"), rows.Num(), items.Num()))
			return false;
		for (int32 index = 0; index < rows.Num(); ++index)
		{
			auto* payload = getRequest(rows[index]);
			UObject* registrar = nullptr;
			UObject* owner = nullptr;
			FGuid guid;
			bool selected = false;
			if (!TestNotNull(TEXT("CreateWidget supplied row JSON"), payload))
				return false;
			TestTrue(TEXT("Row reports selection to this panel"), UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(
				payload, TEXT("registrarObject"), registrar) && registrar == content);
			TestTrue(TEXT("Row reads the source inventory"), UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(
				payload, TEXT("owningInventory"), owner) && owner == source);
			TestTrue(TEXT("Row identifies the stack in navigation order"), payload->GetGuidField(TEXT("itemGuid"), guid) && guid == items[index].GetGuid());
			TestTrue(TEXT("Row selection matches navigation"), payload->GetBoolField(TEXT("bSelected"), selected) && selected == (index == SelectedIndex));
		}
		return true;
	};

	if (!checkSelection(0))
		return false;
	if (!TestTrue(TEXT("Restock while the loot panel is open"), UMounteaInventoryStatics::AddItemFromTemplate(source, extra, 1)))
		return false;
	world->GetTimerManager().Tick(1.f / 60.f);
	if (!TestEqual(TEXT("An external addition refreshes the panel on the next tick"), getRows().Num(), 3) || !checkSelection(0))
		return false;

	IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(content, InventoryUICommands::General::Create, content->IncomingPayload);
	if (!checkSelection(0) || !TestEqual(TEXT("Repeated creation retains three rows"), getRows().Num(), 3))
		return false;

	auto* secondRow = getRows()[1];
	auto* foreignRequest = UMounteaAdvancedInventoryJsonStatics::ParseJsonObjectFromString(content,
		UMounteaAdvancedInventoryJsonStatics::JsonObjectToString(getRequest(secondRow)));
	UMounteaJsonObject* result = nullptr;
	if (!TestTrue(TEXT("Prepare a request from a different inventory"), foreignRequest &&
		UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(foreignRequest, TEXT("owningInventory"), inventory, result)))
		return false;
	IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(content, InventoryUICommands::Items::Selected, foreignRequest);
	checkSelection(0);

	UButton* rowButton = nullptr;
	secondRow->WidgetTree->ForEachWidget([&rowButton](UWidget* Widget)
	{
		if (auto* button = Cast<UButton>(Widget))
			rowButton = button;
	});
	if (!TestNotNull(TEXT("Row selection button"), rowButton))
		return false;
	rowButton->OnClicked.Broadcast();
	checkSelection(1);
	press(EKeys::Up);
	checkSelection(0);

	moveStick(EKeys::Gamepad_LeftY);
	checkSelection(0);
	press(EKeys::Gamepad_DPad_Down);
	checkSelection(1);
	press(EKeys::Gamepad_DPad_Up);
	checkSelection(0);
	press(EKeys::Gamepad_FaceButton_Bottom);
	auto* child = UMounteaInventoryModalStatics::GetChildModalWindow(modal);
	if (!TestNotNull(TEXT("Take opens a child quantity slider"), child))
		return false;
	TestNotNull(TEXT("V3 displays the child in its own modal"), child->GetParent());
	TestTrue(TEXT("Child reports its parent"), UMounteaInventoryModalStatics::GetParentModalWindow(child) == modal);
	auto* request = Cast<UMounteaJsonObject>(UMounteaInventoryModalStatics::GetModalMessage(child));
	TestTrue(TEXT("Slider needs no queued action"), request && !request->HasField(TEXT("action")));

	// Inspect the rendered branch, since input forwarding alone can succeed with an empty child slot.
	USlider* slider = nullptr;
	child->WidgetTree->ForEachWidgetAndDescendants([&slider](UWidget* Widget)
	{
		if (auto* control = Cast<USlider>(Widget))
			slider = control;
	});
	if (!TestNotNull(TEXT("The mounted child contains a slider"), slider))
		return false;
	TestEqual(TEXT("Minimum quantity"), slider->GetMinValue(), 1.f);
	TestEqual(TEXT("Maximum quantity follows the stack"), slider->GetMaxValue(), 5.f);
	TestEqual(TEXT("Initial slider quantity"), slider->GetValue(), 1.f);

	moveStick(EKeys::Gamepad_LeftX);
	TestEqual(TEXT("Left stick cannot change quantity"), slider->GetValue(), 1.f);
	press(EKeys::Gamepad_DPad_Right);
	TestEqual(TEXT("Right increases quantity once"), slider->GetValue(), 2.f);
	press(EKeys::Gamepad_DPad_Left);
	TestEqual(TEXT("Left decreases quantity once"), slider->GetValue(), 1.f);
	press(EKeys::Gamepad_DPad_Down);
	press(EKeys::Gamepad_FaceButton_Left);
	if (!TestTrue(TEXT("Take all cannot bypass the slider"), UMounteaInventoryModalStatics::GetChildModalWindow(modal) == child))
		return false;
	TestEqual(TEXT("The parent stack stays intact"), stackCount(source), 5);
	checkSelection(0);

	if (FApp::CanEverRender())
	{
		auto* surface = NewObject<UWidgetComponent>(controller);
		surface->SetDrawSize(FVector2D(1280, 720));
		surface->SetPivot(FVector2D::ZeroVector);
		surface->RegisterComponent();
		surface->SetWidget(wrapper);
		surface->TickComponent(1.f / 60.f, LEVELTICK_All, nullptr);

		auto* pointer = NewObject<UWidgetInteractionComponent>(controller);
		pointer->InteractionSource = EWidgetInteractionSource::Custom;
		pointer->RegisterComponent();
		auto movePointer = [pointer, surface, slider](float Fraction)
		{
			const FVector2D point = slider->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(Fraction, 0.5f));
			FHitResult hit;
			hit.bBlockingHit = true;
			hit.Component = surface;
			hit.ImpactPoint = surface->GetComponentTransform().TransformPosition(FVector(0, -point.X, -point.Y));
			pointer->SetCustomHitResult(hit);
			pointer->TickComponent(1.f / 60.f, LEVELTICK_All, nullptr);
		};
		movePointer(0.25f);
		pointer->PressPointerKey(EKeys::LeftMouseButton);
		TestEqual(TEXT("Click moves the visible slider"), FMath::RoundToInt(slider->GetValue()), 2);
		movePointer(0.75f);
		pointer->ReleasePointerKey(EKeys::LeftMouseButton);
		TestEqual(TEXT("Drag changes the quantity"), FMath::RoundToInt(slider->GetValue()), 4);
		pointer->DestroyComponent();

		press(EKeys::Left);
		TestEqual(TEXT("Keyboard adjustment continues from the dragged quantity"), slider->GetValue(), 3.f);
	}

	press(EKeys::Gamepad_FaceButton_Right);
	TestNull(TEXT("Back releases only the child"), UMounteaInventoryModalStatics::GetChildModalWindow(modal));
	TestEqual(TEXT("Cancel preserves the stack"), stackCount(source), 5);
	TestTrue(TEXT("Cancel restores the loot content"), content->GetIsEnabled() && modal->CurrentModalContentWidget == content);

	IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(modal, InventoryUICommands::Modal::AddChild, request);
	auto* reopened = UMounteaInventoryModalStatics::GetChildModalWindow(modal);
	TestTrue(TEXT("The standard child command builds a new slider from the request"), reopened && reopened != child &&
		UMounteaInventoryModalStatics::GetModalMessage(reopened) == request);
	IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(modal, InventoryUICommands::Modal::RemoveChild, nullptr);
	TestNull(TEXT("The remove command releases the child"), UMounteaInventoryModalStatics::GetChildModalWindow(modal));

	press(EKeys::E);
	press(EKeys::Right);
	press(EKeys::Right);
	press(EKeys::Gamepad_FaceButton_Bottom);
	TestNull(TEXT("Confirm releases the child"), UMounteaInventoryModalStatics::GetChildModalWindow(modal));
	TestEqual(TEXT("Selected quantity is debited once"), stackCount(source), 2);
	TestEqual(TEXT("Selected quantity is credited once"), stackCount(inventory), 3);
	TestTrue(TEXT("A partial transfer keeps the loot modal open"), currentModal() == modal);

	config->bAllowLootAll = false;
	press(EKeys::R);
	press(EKeys::Gamepad_FaceButton_Left);
	TestEqual(TEXT("Disabled Take all ignores its shortcut"), stackCount(source), 2);
	press(EKeys::Down);
	press(EKeys::E);
	TestNull(TEXT("A single item transfers without a slider"), UMounteaInventoryModalStatics::GetChildModalWindow(modal));
	TestTrue(TEXT("Player receives the single item"), UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(single)).IsItemValid());
	TestTrue(TEXT("The HUD stays active while loot remains"), listener->Received == TArray<bool>{true});

	config->bAllowLootAll = true;
	press(EKeys::Gamepad_FaceButton_Left);
	TestTrue(TEXT("Take all empties the remaining source"), UMounteaInventoryStatics::IsInventoryEmpty(source));
	TestEqual(TEXT("Take all merges the remaining units"), stackCount(inventory), 5);
	TestTrue(TEXT("Take all transfers the next stack after removing the first"),
		UMounteaInventoryStatics::FindItem(inventory, FInventoryItemSearchParams(extra)).IsItemValid());
	TestNull(TEXT("Take all releases the loot content"), modal->CurrentModalContentWidget.Get());
	TestNull(TEXT("Take all clears the wrapper's modal slot"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	TestTrue(TEXT("Take all deactivates the HUD once"), listener->Received == TArray<bool>{true, false});
	checkSourceBindings(false);

	listener->Received.Reset();
	reenter();
	TestNull(TEXT("An empty corpse does not open a modal"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	TestTrue(TEXT("An empty overlap does not toggle the HUD"), listener->Received.IsEmpty());

	if (!TestTrue(TEXT("Restock one unit"), UMounteaInventoryStatics::AddItemFromTemplate(source, stack, 1)))
		return false;
	reenter();
	TestTrue(TEXT("Revisiting the restocked corpse activates the HUD"), listener->Received == TArray<bool>{true});
	press(EKeys::E);
	TestTrue(TEXT("Taking the last item empties the corpse"), UMounteaInventoryStatics::IsInventoryEmpty(source));
	TestEqual(TEXT("The player receives the final unit"), stackCount(inventory), 6);
	TestNull(TEXT("Taking the final item closes the modal"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	TestTrue(TEXT("Taking the final item deactivates the HUD once"), listener->Received == TArray<bool>{true, false});

	listener->Received.Reset();
	if (!TestTrue(TEXT("Restock for manual dismissal"), UMounteaInventoryStatics::AddItemFromTemplate(source, single, 1)))
		return false;
	reenter();
	TestTrue(TEXT("Queue a refresh before closing"), UMounteaInventoryStatics::AddItemFromTemplate(source, extra, 1));
	press(EKeys::Escape);
	TestNull(TEXT("Cancel releases the active modal"), modalProperty->GetObjectPropertyValue_InContainer(wrapper));
	TestTrue(TEXT("Manual dismissal deactivates the HUD once"), listener->Received == TArray<bool>{true, false});
	return true;
}

#endif
