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
#include "Components/VerticalBox.h"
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

#endif
