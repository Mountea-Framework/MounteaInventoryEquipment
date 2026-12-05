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

#include "MounteaActionContextTestTypes.h"
#include "Tests/AutomationCommon.h"
#include "Misc/ScopeExit.h"
#include "Engine/World.h"
#include "Components/MounteaCraftingParticipantUIComponent.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaItemActionContextStatics.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MounteaActionContextBlocked, "Mountea.Test.ActionContext.Blocked");

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaInventoryActionContextTest, "Mountea.InventorySystem.ActionContext.Inventory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaInventoryActionContextTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper world;
	if (!TestTrue(TEXT("Create inventory test world"), world.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	ON_SCOPE_EXIT
	{
		world.ForwardErrorMessages(this);
		world.DestroyTestWorld(true);
	};

	auto* actor = world.GetTestWorld()->SpawnActor<AActor>();
	auto* inventory = NewObject<UMounteaActionContextInventoryProbe>(actor);
	actor->AddInstanceComponent(inventory);
	inventory->RegisterComponent();
	auto* otherInventory = NewObject<UMounteaInventoryComponent>(actor);
	actor->AddInstanceComponent(otherInventory);
	otherInventory->RegisterComponent();
	auto* provider = NewObject<UMounteaInventoryUIComponent>();
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->MaxQuantity = 1;
	IMounteaAdvancedInventoryInterface::Execute_AddItemFromTemplate(inventory, itemTemplate, 1, 1.f);
	IMounteaAdvancedInventoryInterface::Execute_AddItemFromTemplate(otherInventory, itemTemplate, 1, 1.f);
	const auto firstItems = IMounteaAdvancedInventoryInterface::Execute_GetAllItems(inventory);
	const auto secondItems = IMounteaAdvancedInventoryInterface::Execute_GetAllItems(otherInventory);
	if (!TestEqual(TEXT("Sword A exists"), firstItems.Num(), 1) || !TestEqual(TEXT("Sword B exists"), secondItems.Num(), 1))
		return false;

	const auto firstId = firstItems[0].GetGuid();
	const auto secondId = secondItems[0].GetGuid();
	auto* configured = NewObject<UMounteaActionContextItemProbe>(itemTemplate);
	auto* subject = UMounteaInventoryStatics::CreateItemActionPayload(inventory, firstId);
	if (!TestNotNull(TEXT("Inventory subject"), subject))
		return false;

	TestTrue(TEXT("Existing item is valid before activation"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestTrue(TEXT("Allowed inventory action is enabled"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	configured->AllowAction = false;
	TestTrue(TEXT("Custom policy does not hide a valid item"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestFalse(TEXT("Custom action policy disables inventory action"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	configured->AllowAction = true;
	const FGameplayTag blockedTag = TAG_MounteaActionContextBlocked;
	FGameplayTagContainer blockedTags(blockedTag);
	configured->SetBlockingTags(blockedTags);
	inventory->ItemTags = blockedTags;
	TestFalse(TEXT("Matching item custom data disables the action"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	TestTrue(TEXT("Blocked item remains a valid action subject"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	configured->SetBlockingTags(FGameplayTagContainer());
	TestNull(TEXT("Read checks leave configured payload untouched"), configured->GetPayload());
	TestFalse(TEXT("Unsupported provider has no valid item action"), UMounteaItemActionContextStatics::IsItemActionValid(itemTemplate, configured, subject));

	auto activate = [&]() { return Cast<UMounteaActionContextItemProbe>(UMounteaInventoryStatics::CreateInitializedItemAction(provider, configured, subject)); };
	auto* first = activate();
	auto* repeated = activate();
	subject = UMounteaInventoryStatics::CreateItemActionPayload(otherInventory, secondId);
	auto* second = activate();
	if (!TestNotNull(TEXT("First action"), first) || !TestNotNull(TEXT("Second action"), second) || !TestNotNull(TEXT("Repeated action"), repeated))
		return false;

	TestTrue(TEXT("Independent actions"), first != second && first != repeated && repeated != second);
	TestTrue(TEXT("Independent payloads"), first->GetPayload() != second->GetPayload() && first->GetPayload() != repeated->GetPayload());
	FGuid id;
	TestTrue(TEXT("First still holds A"), first->GetPayload()->GetGuidField(TEXT("itemGuid"), id) && id == firstId);
	TestTrue(TEXT("Second holds B"), second->GetPayload()->GetGuidField(TEXT("itemGuid"), id) && id == secondId);
	TestNull(TEXT("Configured object is untouched"), configured->GetPayload());
	TestFalse(TEXT("Template execution is rejected"), UMounteaInventoryStatics::ExecuteInventoryAction(configured));
	TestTrue(TEXT("First executes"), UMounteaInventoryStatics::ExecuteInventoryAction(first));
	TestFalse(TEXT("Consumed invocation cannot execute again"), UMounteaInventoryStatics::ExecuteInventoryAction(first));
	TestNotNull(TEXT("Second survives first cleanup"), second->GetPayload());
	IMounteaAdvancedInventoryInterface::Execute_ClearInventory(otherInventory);
	TestNull(TEXT("Missing item rejected"), activate());
	TestFalse(TEXT("Removed captured item becomes invalid"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestFalse(TEXT("Removed captured item becomes disabled"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	TestNull(TEXT("Unsupported provider rejected"), UMounteaInventoryStatics::CreateInitializedItemAction(itemTemplate, configured, subject));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaCraftingActionContextTest, "Mountea.InventorySystem.ActionContext.Crafting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaCraftingActionContextTest::RunTest(const FString& Parameters)
{
	auto* provider = NewObject<UMounteaCraftingParticipantUIComponent>();
	auto* participant = NewObject<UMounteaActionContextParticipantProbe>();
	auto* recipe = NewObject<UMounteaRecipeTemplate>();
	participant->KnownRecipe = recipe;
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingParticipant(provider, participant);
	auto* subject = NewObject<UMounteaJsonObject>();
	UMounteaJsonObject* result = nullptr;
	subject->SetGuidField(TEXT("recipeGuid"), recipe->RecipeGuid, result);
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_CraftableItemSelected(provider, FGuid::NewGuid());

	auto* configured = NewObject<UMounteaActionContextRecipeProbe>();
	TestTrue(TEXT("Known recipe is valid"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestTrue(TEXT("Available recipe is enabled by native crafting policy"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	participant->CraftingPossible = false;
	TestTrue(TEXT("Unavailable recipe remains valid"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestFalse(TEXT("Unavailable recipe is disabled"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	participant->CraftingPossible = true;
	configured->AllowAction = false;
	TestFalse(TEXT("Custom crafting action policy is respected"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	configured->AllowAction = true;
	TestNull(TEXT("Crafting read checks do not initialize configured actions"), configured->GetPayload());

	auto* action = Cast<UMounteaActionContextRecipeProbe>(UMounteaInventoryStatics::CreateInitializedItemAction(provider, configured, subject));
	if (!TestNotNull(TEXT("Recipe selection initializes a crafting action"), action))
		return false;

	FGuid id;
	TestTrue(TEXT("Captured recipe survives a highlight change"), action->GetPayload()->GetGuidField(TEXT("recipeGuid"), id) && id == recipe->RecipeGuid);
	auto* itemAction = NewObject<UMounteaActionContextItemProbe>();
	TestNull(TEXT("Action can reject the provider payload"), UMounteaInventoryStatics::CreateInitializedItemAction(provider, itemAction, subject));
	participant->KnownRecipe = nullptr;
	TestFalse(TEXT("Forgotten recipe becomes invalid"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestFalse(TEXT("Forgotten recipe becomes disabled"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	TestNull(TEXT("Unknown recipe rejected"), UMounteaInventoryStatics::CreateInitializedItemAction(provider, configured, subject));
	return true;
}

#endif
