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

#include "MounteaSharedHUDStateTestListener.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaSharedHUDDefaultsTest, "Mountea.InventorySystem.SharedHUD.SetupDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaSharedHUDDefaultsTest::RunTest(const FString& Parameters)
{
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	TestTrue(TEXT("Defaults require explicit setup"), config->InteractiveWidgetStates.IsEmpty());
	config->SetDefaultInteractiveWidgetStates();
	const FGameplayTagContainer defaults = config->InteractiveWidgetStates;
	if (!TestEqual(TEXT("Inventory, crafting, merchant and modal are registered"), defaults.Num(), 4))
		return false;

	using FUI = UMounteaInventoryBaseUIStatics;
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	TGuardValue<TSoftObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig>> scopedConfig(settings->GlobalUIConfig, config);
	const auto modal = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Modal"));
	const auto merchant = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Merchant"));
	const auto crafting = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Crafting"));
	const auto standalone = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Standalone"));
	TestTrue(TEXT("Interactive states match config"), FUI::GetInteractiveWidgetStates() == defaults);
	TestTrue(TEXT("Modal requires input"), FUI::DoWidgetStatesRequireUIInput(FGameplayTagContainer(modal)));
	TestFalse(TEXT("Modal is not a screen"), FUI::GetScreenWidgetStates().HasTagExact(modal));
	TestEqual(TEXT("Three root screens"), FUI::GetScreenWidgetStates().Num(), 3);
	TestTrue(TEXT("Merchant is standalone only"), FUI::IsStandaloneOnlyScreen(merchant));
	TestTrue(TEXT("Merchant is the only restricted screen"), FUI::GetStandaloneWidgetStates() == FGameplayTagContainer(merchant));
	TestFalse(TEXT("Crafting also supports tab access"), FUI::IsStandaloneOnlyScreen(crafting));
	TestFalse(TEXT("Mode alone never activates input"), FUI::DoWidgetStatesRequireUIInput(FGameplayTagContainer(standalone)));
	const FGameplayTag custom = defaults.First().RequestDirectParent();
	TestTrue(TEXT("Parent is available as a custom state"), custom.IsValid() && !defaults.HasTagExact(custom));
	config->InteractiveWidgetStates.RemoveTag(defaults.First());
	config->InteractiveWidgetStates.AddTag(custom);
	config->ScreenWidgetStates.AddTag(custom);
	config->StandaloneWidgetStates.AddTag(custom);
	config->SetDefaultInteractiveWidgetStates();
	config->SetDefaultInteractiveWidgetStates();
	TestTrue(TEXT("Setup preserves custom screen rules"), FUI::IsStandaloneOnlyScreen(custom));
	TestTrue(TEXT("Setup restores the missing state"), config->InteractiveWidgetStates.HasAllExact(defaults));
	TestTrue(TEXT("Setup preserves custom states"), config->InteractiveWidgetStates.HasTagExact(custom));
	TestEqual(TEXT("Repeated setup adds no duplicates"), config->InteractiveWidgetStates.Num(), defaults.Num() + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaSharedHUDStateTest, "Mountea.InventorySystem.SharedHUD.ActiveWidgetState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaSharedHUDStateTest::RunTest(const FString& Parameters)
{
	using FUI = UMounteaInventoryBaseUIStatics;

	// Use a registered hierarchy without adding test tags to the project.
	FGameplayTagContainer tags;
	UGameplayTagsManager::Get().RequestAllGameplayTags(tags, true);
	FGameplayTag child;
	for (const FGameplayTag& tag : tags)
	{
		if (tag.RequestDirectParent().RequestDirectParent().IsValid())
		{
			child = tag;
			break;
		}
	}
	if (!TestTrue(TEXT("Registered three-level tag hierarchy"), child.IsValid()))
		return false;

	const FGameplayTag first = child.RequestDirectParent();
	const FGameplayTag second = first.RequestDirectParent();
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	TGuardValue<TSoftObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig>> scopedConfig(settings->GlobalUIConfig, config);
	auto* player = NewObject<ULocalPlayer>(GEngine);
	player->PlayerAdded(nullptr, player->GetControllerId());
	ON_SCOPE_EXIT
	{
		player->PlayerRemoved();
	};

	auto* hud = player->GetSubsystem<UMounteaAdvancedInventorySharedHUDSubsystem>();
	if (!TestNotNull(TEXT("Local player has a shared HUD"), hud))
		return false;

	auto* listener = NewObject<UMounteaSharedHUDStateTestListener>();
	FMounteaActiveWidgetStateChangedBinding binding;
	bool active = true;
	TestFalse(TEXT("Reject empty delegate"), FUI::BindToOnActiveWidgetStateChanged(hud, binding, active));
	TestFalse(TEXT("Invalid bind resets the output"), active);
	binding.BindDynamic(listener, &UMounteaSharedHUDStateTestListener::Record);
	TestFalse(TEXT("Reject missing HUD"), FUI::BindToOnActiveWidgetStateChanged(nullptr, binding, active));
	TestTrue(TEXT("Bind before the wrapper is created"), FUI::BindToOnActiveWidgetStateChanged(hud, binding, active));
	TestFalse(TEXT("Starts inactive"), active);
	TestTrue(TEXT("Register a state with an empty config"), FUI::AddWidgetStateTag(hud, first));
	FUI::ClearWidgetStateTags(hud);
	TestTrue(TEXT("No states are interactive by default"), listener->Received.IsEmpty());

	config->InteractiveWidgetStates.AddTag(first);
	config->InteractiveWidgetStates.AddTag(second);
	config->ScreenWidgetStates.AddTag(first);
	TestFalse(TEXT("Reject invalid tag"), FUI::AddWidgetStateTag(hud, FGameplayTag()));
	TestTrue(TEXT("Child state is tracked"), FUI::AddWidgetStateTag(hud, child));
	TestFalse(TEXT("A child alone is not an open screen"), FUI::HasOpenScreen(hud));
	TestTrue(TEXT("An implicit parent is not interactive"), listener->Received.IsEmpty());
	TestTrue(TEXT("Explicit parent can be added after its child"), FUI::AddWidgetStateTag(hud, first));
	TestTrue(TEXT("The root screen is open"), FUI::HasOpenScreen(hud));
	TestFalse(TEXT("Reject duplicate state"), FUI::AddWidgetStateTag(hud, first));
	TestTrue(TEXT("First interactive state activates the HUD once"), listener->Received == TArray<bool>{true});

	auto* lateListener = NewObject<UMounteaSharedHUDStateTestListener>();
	FMounteaActiveWidgetStateChangedBinding lateBinding;
	lateBinding.BindDynamic(lateListener, &UMounteaSharedHUDStateTestListener::Record);
	TestTrue(TEXT("Late bind succeeds"), FUI::BindToOnActiveWidgetStateChanged(hud, lateBinding, active));
	TestTrue(TEXT("Late listener gets current state on the bind node"), active);
	TestTrue(TEXT("Repeated binding succeeds"), FUI::BindToOnActiveWidgetStateChanged(hud, lateBinding, active));
	TestTrue(TEXT("Append another interactive state"), FUI::AppendWidgetStateTags(hud, config->InteractiveWidgetStates));
	TestFalse(TEXT("Reject duplicate append"), FUI::AppendWidgetStateTags(hud, config->InteractiveWidgetStates));
	TestFalse(TEXT("Reject empty append"), FUI::AppendWidgetStateTags(hud, FGameplayTagContainer()));
	TestTrue(TEXT("Remove one of two active states"), FUI::RemoveWidgetStateTag(hud, first));
	TestFalse(TEXT("Reject missing state"), FUI::RemoveWidgetStateTag(hud, first));
	FUI::SetManagerWidgetStates(hud, FGameplayTagContainer(first));
	FUI::SetManagerWidgetStates(hud, FGameplayTagContainer(first));
	TestTrue(TEXT("Nested and replaced states stay active"), listener->Received == TArray<bool>{true});
	TestTrue(TEXT("Binding and replacement generate no synthetic events"), lateListener->Received.IsEmpty());

	TestTrue(TEXT("Remove the last interactive state"), FUI::RemoveWidgetStateTag(hud, first));
	TestTrue(TEXT("Both listeners see the transition once"), listener->Received == TArray<bool>{true, false} &&
		lateListener->Received == TArray<bool>{false});
	TestTrue(TEXT("Unbind one listener"), FUI::UnbindFromOnActiveWidgetStateChanged(hud, binding));
	TestTrue(TEXT("Append activates the HUD again"), FUI::AppendWidgetStateTags(hud, config->InteractiveWidgetStates));
	FUI::ClearWidgetStateTags(hud);
	FUI::ClearWidgetStateTags(hud);
	FUI::SetManagerWidgetStates(hud, FGameplayTagContainer(second));
	FUI::RemoveWrapperWidget(hud);
	TestTrue(TEXT("Bulk changes and teardown each fire once"), lateListener->Received == TArray<bool>{false, true, false, true, false});
	TestTrue(TEXT("The unbound listener receives no further events"), listener->Received == TArray<bool>{true, false});
	TestFalse(TEXT("Teardown clears tracked states"), FUI::HasAnyWidgetStates(hud));
	return true;
}

#endif
