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

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Components/NamedSlot.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Components/MounteaCraftingParticipantUIComponent.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetSwitcher.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Extensions/UIComponentContainer.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "Misc/AutomationTest.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Widgets/MounteaAdvancedInventoryBaseWidget.h"
#include "Widgets/MounteaInventoryWidgetTagsComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaWidgetComponentLookupTest, "Mountea.Inventory.UI.Components.SubtreeLookup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaWidgetComponentLookupTest::RunTest(const FString& Parameters)
{
	using FLookup = UMounteaInventoryBaseUIStatics;
	const FGameplayTag tag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.UI.ActionGroups.Global"));
	auto* footer = NewObject<UMounteaAdvancedInventoryBaseWidget>();
	footer->WidgetTree = NewObject<UWidgetTree>(footer);
	auto* panel = NewObject<UVerticalBox>(footer->WidgetTree);
	footer->WidgetTree->RootWidget = panel;
	auto* slot = NewObject<UNamedSlot>(footer->WidgetTree);
	panel->AddChild(slot);
	auto* nested = NewObject<UMounteaAdvancedInventoryBaseWidget>(footer->WidgetTree);
	slot->AddChild(nested);
	nested->WidgetTree = NewObject<UWidgetTree>(nested);
	auto* innerSlot = NewObject<UNamedSlot>(nested->WidgetTree);
	nested->WidgetTree->RootWidget = innerSlot;

	auto attach = [tag](UUserWidget* UserWidget, UWidget* Target)
	{
		auto* container = NewObject<UUIComponentContainer>(UserWidget);
		auto* component = NewObject<UMounteaInventoryWidgetTagsComponent>(container);
		component->GameplayTags.AddTag(tag);
		container->AddComponent(Target->GetFName(), component);
		UserWidget->AddExtension<UUIComponentUserWidgetExtension>()->InitializeContainer(container);
		container->InitializeComponents(UserWidget);
		return component;
	};

	auto* outerTags = attach(footer, slot);
	auto* innerTags = attach(nested, innerSlot);
	const auto screen = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Crafting"));
	innerTags->GameplayTags.AddTag(screen);
	TestTrue(TEXT("Direct tags exclude nested components"), FLookup::GetWidgetComponentTags(slot) == outerTags->GameplayTags);
	TestTrue(TEXT("Direct tags include both action groups and states"), FLookup::GetWidgetComponentTags(innerSlot).HasTagExact(screen) && FLookup::GetWidgetComponentTags(innerSlot).HasTagExact(tag));
	TestTrue(TEXT("No target returns no tags"), FLookup::GetWidgetComponentTags(nullptr).IsEmpty());
	bool bResult = false;
	const auto components = FLookup::GetAllWidgetComponentsByClass(footer, UUIComponent::StaticClass(), bResult, UNamedSlot::StaticClass());
	TestTrue(TEXT("Finding components sets the result"), bResult);
	TestTrue(TEXT("Base-class filter includes both nested tag components in tree order"),
		components.Num() == 2 && components[0] == outerTags && components[1] == innerTags);
	TestTrue(TEXT("An owner filter with no matching components returns an empty array"),
		FLookup::GetAllWidgetComponentsByClass(footer, UUIComponent::StaticClass(), bResult, UVerticalBox::StaticClass()).IsEmpty());
	TestFalse(TEXT("An empty component search clears the result"), bResult);
	const auto widgets = FLookup::GetAllWidgetsWithComponent(nested, UMounteaInventoryWidgetTagsComponent::StaticClass());
	TestTrue(TEXT("Nested root excludes the outer slot"), widgets.Num() == 1 && widgets[0] == innerSlot);
	TestEqual(TEXT("Owner is the attached widget"), FLookup::GetUIComponentOwnerWidget(innerTags), static_cast<UWidget*>(innerSlot));
	UMounteaInventoryWidgetTagsComponent* match = nullptr;
	TestEqual(TEXT("Matching root precedes its children"), FLookup::FindFirstWidgetWithTag(slot, tag, match, bResult), static_cast<UWidget*>(slot));
	TestTrue(TEXT("Finding a tagged widget sets the result"), bResult);
	TestEqual(TEXT("Matched component belongs to returned slot"), match, outerTags);
	TestNull(TEXT("Parent tag does not match exactly"), FLookup::FindFirstWidgetWithTag(footer, tag.RequestDirectParent(), match, bResult));
	TestFalse(TEXT("A tag miss clears the result"), bResult);
	TestNull(TEXT("A miss clears the component output"), match);
	TestTrue(TEXT("Widget class filter excludes tagged slots"), FLookup::GetAllWidgetsWithComponent(footer, UUIComponent::StaticClass(), UVerticalBox::StaticClass()).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaScreenSlotsTest, "Mountea.Inventory.UI.Components.ScreenSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaScreenSlotsTest::RunTest(const FString& Parameters)
{
	using FUI = UMounteaInventoryBaseUIStatics;
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	config->SetDefaultInteractiveWidgetStates();
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	TGuardValue<TSoftObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig>> scopedConfig(settings->GlobalUIConfig, config);
	const auto inventory = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Inventory"));
	const auto merchant = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Merchant"));
	const auto crafting = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.WidgetState.Crafting"));
	auto* owner = NewObject<UMounteaAdvancedInventoryBaseWidget>();
	owner->WidgetTree = NewObject<UWidgetTree>(owner);
	auto* switcher = NewObject<UWidgetSwitcher>(owner->WidgetTree);
	owner->WidgetTree->RootWidget = switcher;
	auto* container = NewObject<UUIComponentContainer>(owner);
	auto addSlot = [&](FGameplayTag state)
	{
		auto* slot = NewObject<UNamedSlot>(owner->WidgetTree);
		switcher->AddChild(slot);
		auto* tags = NewObject<UMounteaInventoryWidgetTagsComponent>(container);
		tags->GameplayTags.AddTag(state);
		container->AddComponent(slot->GetFName(), tags);
		return tags;
	};
	addSlot(inventory)->GameplayTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.UI.ActionGroups.Global")));
	addSlot(merchant);
	switcher->AddChild(NewObject<UNamedSlot>(owner->WidgetTree));
	auto* last = addSlot(crafting);
	owner->AddExtension<UUIComponentUserWidgetExtension>()->InitializeContainer(container);
	container->InitializeComponents(owner);
	TestTrue(TEXT("Direct open finds the standalone slot"), FUI::FindScreenSlot(switcher, merchant) == switcher->GetWidgetAtIndex(1));
	TestEqual(TEXT("Skip standalone and untagged children"), FUI::GetAdjacentScreenState(switcher, 1), crafting);
	TestEqual(TEXT("Wrap backwards"), FUI::GetAdjacentScreenState(switcher, -1), crafting);
	switcher->SetActiveWidgetIndex(3);
	TestEqual(TEXT("Wrap forward"), FUI::GetAdjacentScreenState(switcher, 1), inventory);
	switcher->SetActiveWidgetIndex(0);
	config->StandaloneWidgetStates.AddTag(crafting);
	TestFalse(TEXT("Only one eligible tab"), FUI::GetAdjacentScreenState(switcher, 1).IsValid());
	config->StandaloneWidgetStates.RemoveTag(crafting);
	last->GameplayTags.AddTag(inventory);
	TestNull(TEXT("Ambiguous slot is excluded"), FUI::FindScreenSlot(switcher, crafting));
	last->GameplayTags.RemoveTag(crafting);
	TestNull(TEXT("Duplicate identities invalidate both slots"), FUI::FindScreenSlot(switcher, inventory));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaScreenBindingsTest, "Mountea.Inventory.UI.Components.ScreenBindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaScreenBindingsTest::RunTest(const FString& Parameters)
{
	auto* inventory = NewObject<UMounteaInventoryUIComponent>();
	auto* crafting = NewObject<UMounteaCraftingParticipantUIComponent>();
	auto* listener = NewObject<UMounteaInventoryUIComponent>();
	FMounteaCategoryWidgetSelectedBinding callback;
	callback.BindUFunction(listener, TEXT("CategorySelected"));

	auto exercise = [&](auto* manager, auto mount, auto remove)
	{
		auto* screen = NewObject<UMounteaAdvancedInventoryBaseWidget>();
		screen->WidgetTree = NewObject<UWidgetTree>(screen);
		auto* row = NewObject<UNamedSlot>(screen->WidgetTree);
		screen->WidgetTree->RootWidget = row;
		auto* external = NewObject<UNamedSlot>();
		mount(screen);
		TestTrue(TEXT("Register a screen listener"), manager->BindCategoryWidgetSelected_Implementation(row, callback));
		TestTrue(TEXT("Register an unrelated listener"), manager->BindCategoryWidgetSelected_Implementation(external, callback));
		TestTrue(TEXT("Mounted row delivers its selection"), manager->TriggerCategoryWidgetSelected_Implementation(row, TEXT("Before")));
		remove();
		TestFalse(TEXT("Detached row cannot deliver a selection before GC"), manager->TriggerCategoryWidgetSelected_Implementation(row, TEXT("After")));
		TestTrue(TEXT("Unrelated listener survives"), manager->TriggerCategoryWidgetSelected_Implementation(external, TEXT("Still bound")));
	};
	exercise(inventory, [&](UUserWidget* screen) { inventory->SetInventoryWidget_Implementation(screen); },
		[&]() { inventory->RemoveInventoryWidget_Implementation(); });
	exercise(crafting, [&](UUserWidget* screen) { crafting->SetCraftingWidget_Implementation(screen); },
		[&]() { crafting->RemoveCraftingWidget_Implementation(); });

	auto* tab = NewObject<UMounteaAdvancedInventoryBaseWidget>();
	tab->WidgetTree = NewObject<UWidgetTree>(tab);
	auto* category = NewObject<UNamedSlot>(tab->WidgetTree);
	tab->WidgetTree->RootWidget = category;
	auto* slot = NewObject<UNamedSlot>();
	slot->AddChild(tab);
	crafting->SetCraftingWidget_Implementation(tab);
	TestTrue(TEXT("Register a tab listener"), crafting->BindCategoryWidgetSelected_Implementation(category, callback));
	crafting->SetCraftingWidget_Implementation(nullptr);
	crafting->SetCraftingWidget_Implementation(tab);
	TestTrue(TEXT("A failed replacement preserves tab bindings"), crafting->TriggerCategoryWidgetSelected_Implementation(category, TEXT("Restored")));
	crafting->SetCraftingWidget_Implementation(nullptr);
	crafting->SetCraftingWidget_Implementation(NewObject<UMounteaAdvancedInventoryBaseWidget>());
	TestFalse(TEXT("Successful replacement releases tab bindings"), crafting->TriggerCategoryWidgetSelected_Implementation(category, TEXT("Replaced")));
	return true;
}

#endif
