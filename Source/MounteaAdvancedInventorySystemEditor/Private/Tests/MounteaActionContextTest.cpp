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
#include "UObject/StrongObjectPtr.h"
#include "Components/MounteaCraftingParticipantUIComponent.h"
#include "Components/MounteaInventoryUIComponent.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Decorations/MounteaCallbackInventoryItemAction.h"
#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaItemActionContextStatics.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaActionHierarchyTest, "Mountea.InventorySystem.ActionContext.Hierarchy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaActionHierarchyTest::RunTest(const FString& Parameters)
{
	auto* base = UMounteaInventoryScriptableAction::StaticClass();
	TestEqual(TEXT("Selectable actions directly inherit the shared base"), UMounteaSelectableInventoryItemAction::StaticClass()->GetSuperClass(), base);
	TestEqual(TEXT("Callbacks directly inherit the shared base"), UMounteaCallbackInventoryItemAction::StaticClass()->GetSuperClass(), base);

	for (const TCHAR* oldClass : { TEXT("/Script/MounteaAdvancedInventorySystem.MounteaInventoryItemAction"), TEXT("/Script/MounteaAdvancedInventorySystem.MounteaCraftingAction") })
	{
		FSoftClassPath path(oldClass);
		TestTrue(oldClass, path.FixupCoreRedirects());
		TestEqual(TEXT("Existing class reference resolves to the shared base"), path.TryLoadClass<UObject>(), base);
	}

	return true;
}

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
	const FGameplayTag blockedTag = FGameplayTag::RequestGameplayTag(TEXT("Mountea_Inventory.Category.QuestItems"));
	FGameplayTagContainer blockedTags(blockedTag);
	configured->SetBlockingTags(blockedTags);
	inventory->ItemTags = blockedTags;
	TestFalse(TEXT("Matching item custom data disables the action"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	TestTrue(TEXT("Blocked item remains a valid action subject"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	configured->SetBlockingTags(FGameplayTagContainer());
	TestNull(TEXT("Read checks leave configured payload untouched"), configured->GetPayload());
	TestFalse(TEXT("Unsupported provider has no valid item action"), UMounteaItemActionContextStatics::IsItemActionValid(itemTemplate, configured, subject));

	const TSubclassOf<UMounteaInventoryScriptableAction> itemActionClass = UMounteaActionContextItemProbe::StaticClass();
	auto* classConfigured = itemActionClass.GetDefaultObject();
	TestTrue(TEXT("Inventory action class default is a valid candidate"), UMounteaItemActionContextStatics::IsItemActionValid(provider, classConfigured, subject));
	TestTrue(TEXT("Inventory action class default is enabled"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, classConfigured, subject));
	auto* classInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, classConfigured, subject);
	TestTrue(TEXT("Inventory class candidate produces a separate invocation"), classInvocation && classInvocation != classConfigured);
	TestTrue(TEXT("Inventory invocation from class candidate executes"), UMounteaInventoryStatics::ExecuteInventoryAction(classInvocation));
	TestTrue(TEXT("Inventory class default stays configured"), classConfigured->IsConfiguredAction());
	TestNull(TEXT("Inventory class default keeps no invocation payload"), Cast<UMounteaActionContextItemProbe>(classConfigured)->GetPayload());
	TestFalse(TEXT("Inventory class default cannot execute directly"), UMounteaInventoryStatics::ExecuteInventoryAction(classConfigured));

	auto* command = NewObject<UMounteaActionContextCommandProbe>();
	command->SetCommand(TEXT("Inventory.CustomPresentation"));
	auto* originScreen = NewObject<UMounteaActionContextWidgetProbe>();
	auto* replacementScreen = NewObject<UMounteaActionContextWidgetProbe>();
	IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(provider, originScreen);
	auto* commandInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	if (!TestNotNull(TEXT("Generic inventory command initializes with an open screen"), commandInvocation))
		return false;

	UMounteaJsonObject* changedSubject = nullptr;
	subject->SetGuidField(TEXT("itemGuid"), secondId, changedSubject);
	UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(subject, TEXT("owningInventory"), otherInventory, changedSubject);
	IMounteaAdvancedInventoryUIManagerInterface::Execute_ItemSelected(provider, secondId);
	IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(provider, replacementScreen);
	originScreen->ResetCommands();
	replacementScreen->ResetCommands();
	TestTrue(TEXT("Unrelated inventory command is forwarded after selection and screen change"), UMounteaInventoryStatics::ExecuteInventoryAction(commandInvocation));
	UMounteaJsonObject* retainedMessage = nullptr;
	UMounteaJsonObject* retainedSubject = nullptr;
	if (TestEqual(TEXT("Current inventory screen receives one command"), replacementScreen->Commands.Num(), 1))
	{
		TestEqual(TEXT("Command name is forwarded unchanged"), replacementScreen->Commands[0], FString(TEXT("Inventory.CustomPresentation")));
		TestTrue(TEXT("Screen receives a JSON ItemAction envelope"), replacementScreen->AllPayloadsAreJson && replacementScreen->AllContextsValid);
		TestTrue(TEXT("JSON action field identifies exact inventory invocation"), replacementScreen->Actions[0] == commandInvocation);
		TestTrue(TEXT("Screen sees the originating provider"), replacementScreen->Providers[0] == provider);
		TestTrue(TEXT("Screen sees a copied subject"), replacementScreen->Subjects[0] != subject);
		TestEqual(TEXT("Copied item GUID survives source mutation"), replacementScreen->ItemGuids[0], firstId);
		TestTrue(TEXT("Copied inventory survives source mutation"), replacementScreen->InventoryOwners[0] == inventory);
		retainedMessage = replacementScreen->Messages[0].Get();
		retainedSubject = replacementScreen->Subjects[0].Get();
	}

	const TStrongObjectPtr<UMounteaJsonObject> messageGuard(retainedMessage);
	const TStrongObjectPtr<UMounteaJsonObject> subjectGuard(retainedSubject);
	FGuid retainedItemGuid;
	TestNull(TEXT("Inventory invocation cleans up its own subject after dispatch"), commandInvocation->GetInvocationSubject());
	TestTrue(TEXT("JSON nested inventory subject survives invocation cleanup"), IsValid(retainedSubject) &&
		retainedSubject->GetGuidField(TEXT("itemGuid"), retainedItemGuid) && retainedItemGuid == firstId);
	TestTrue(TEXT("Previous inventory screen receives no command after replacement"), originScreen->Commands.IsEmpty());
	TestFalse(TEXT("Command invocation cannot be dispatched twice"), UMounteaInventoryStatics::ExecuteInventoryAction(commandInvocation));
	subject->SetGuidField(TEXT("itemGuid"), firstId, changedSubject);
	UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(subject, TEXT("owningInventory"), inventory, changedSubject);
	IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(provider, nullptr);
	auto* missingScreenInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(provider, replacementScreen);
	replacementScreen->ResetCommands();
	if (!TestNotNull(TEXT("Inventory action initializes before a screen is open"), missingScreenInvocation))
		return false;

	TestTrue(TEXT("Inventory command resolves a screen opened after initialization"), UMounteaInventoryStatics::ExecuteInventoryAction(missingScreenInvocation));
	if (TestEqual(TEXT("Later inventory screen receives the command"), replacementScreen->Commands.Num(), 1))
	{
		TestTrue(TEXT("Later screen receives the exact inventory invocation"), replacementScreen->Actions[0] == missingScreenInvocation);
		TestTrue(TEXT("Later screen receives original inventory provider"), replacementScreen->Providers[0] == provider);
		TestTrue(TEXT("Later inventory command also carries a JSON envelope"), replacementScreen->AllPayloadsAreJson && replacementScreen->AllContextsValid);
		TestEqual(TEXT("Later screen receives captured item"), replacementScreen->ItemGuids[0], firstId);
		TestTrue(TEXT("Independent activations use different JSON messages"), replacementScreen->Messages[0].Get() != retainedMessage);
		TestTrue(TEXT("Independent activations use different nested inventory subjects"), replacementScreen->Subjects[0].Get() != retainedSubject);
		if (IsValid(replacementScreen->Subjects[0].Get()))
			replacementScreen->Subjects[0]->SetGuidField(TEXT("itemGuid"), FGuid::NewGuid(), changedSubject);

		TestTrue(TEXT("Mutating second envelope leaves first inventory subject intact"), IsValid(retainedSubject) &&
			retainedSubject->GetGuidField(TEXT("itemGuid"), retainedItemGuid) && retainedItemGuid == firstId);
	}

	auto* closedScreenInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	if (!TestNotNull(TEXT("Inventory action initializes while a screen is open"), closedScreenInvocation))
		return false;

	IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(provider, nullptr);
	originScreen->ResetCommands();
	replacementScreen->ResetCommands();
	TestFalse(TEXT("Inventory command fails when screen closes before execution"), UMounteaInventoryStatics::ExecuteInventoryAction(closedScreenInvocation));
	TestTrue(TEXT("Closed inventory screens receive no command"), originScreen->Commands.IsEmpty() && replacementScreen->Commands.IsEmpty());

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
	TestTrue(TEXT("Concrete recipe action permits available recipe"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	participant->CraftingPossible = false;
	TestTrue(TEXT("Unavailable recipe remains valid"), UMounteaItemActionContextStatics::IsItemActionValid(provider, configured, subject));
	TestFalse(TEXT("Concrete recipe action rejects missing ingredients"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, configured, subject));
	const TSubclassOf<UMounteaInventoryScriptableAction> recipeActionClass = UMounteaActionContextRecipeProbe::StaticClass();
	auto* classConfigured = recipeActionClass.GetDefaultObject();
	TestTrue(TEXT("Generic recipe action class default is a valid candidate"), UMounteaItemActionContextStatics::IsItemActionValid(provider, classConfigured, subject));
	TestFalse(TEXT("Generic recipe action class still requires ingredients"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, classConfigured, subject));
	const TSubclassOf<UMounteaInventoryScriptableAction> commandActionClass = UMounteaActionContextCommandProbe::StaticClass();
	auto* classCommand = commandActionClass.GetDefaultObject();
	TestTrue(TEXT("Generic command class remains valid without ingredients"), UMounteaItemActionContextStatics::IsItemActionValid(provider, classCommand, subject));
	TestTrue(TEXT("Generic command class remains enabled without ingredients"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, classCommand, subject));
	TestNull(TEXT("Generic command class default has no captured subject"), classCommand->GetInvocationSubject());
	TestTrue(TEXT("Generic command class default stays configured"), classCommand->IsConfiguredAction());

	auto* command = NewObject<UMounteaActionContextCommandProbe>();
	command->SetCommand(TEXT("Crafting.CustomPresentation"));
	auto* originScreen = NewObject<UMounteaActionContextWidgetProbe>();
	auto* replacementScreen = NewObject<UMounteaActionContextWidgetProbe>();
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(provider, originScreen);
	auto* classCommandInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, classCommand, subject);
	TestTrue(TEXT("Generic command class produces a separate invocation"), classCommandInvocation && classCommandInvocation != classCommand);
	TestTrue(TEXT("Unrelated crafting command stays enabled without ingredients"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, command, subject));
	auto* commandInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	if (!TestNotNull(TEXT("Generic crafting command initializes with an open screen"), commandInvocation))
		return false;

	const FGuid replacementRecipeId = FGuid::NewGuid();
	subject->SetGuidField(TEXT("recipeGuid"), replacementRecipeId, result);
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_CraftableItemSelected(provider, replacementRecipeId);
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(provider, replacementScreen);
	originScreen->ResetCommands();
	replacementScreen->ResetCommands();
	TestTrue(TEXT("Unrelated crafting command forwards without ingredients after screen change"), UMounteaInventoryStatics::ExecuteInventoryAction(commandInvocation));
	UMounteaJsonObject* retainedMessage = nullptr;
	UMounteaJsonObject* retainedSubject = nullptr;
	if (TestEqual(TEXT("Current crafting screen receives one command"), replacementScreen->Commands.Num(), 1))
	{
		TestEqual(TEXT("Crafting command name is forwarded unchanged"), replacementScreen->Commands[0], FString(TEXT("Crafting.CustomPresentation")));
		TestTrue(TEXT("Crafting screen receives a JSON ItemAction envelope"), replacementScreen->AllPayloadsAreJson && replacementScreen->AllContextsValid);
		TestTrue(TEXT("JSON action field identifies exact crafting invocation"), replacementScreen->Actions[0] == commandInvocation);
		TestTrue(TEXT("Crafting screen sees its original provider"), replacementScreen->Providers[0] == provider);
		TestTrue(TEXT("Crafting screen sees a copied subject"), replacementScreen->Subjects[0] != subject);
		TestEqual(TEXT("Captured recipe survives highlight and source changes"), replacementScreen->RecipeGuids[0], recipe->RecipeGuid);
		TestTrue(TEXT("Resolved nested subject includes crafting participant"), replacementScreen->CraftingParticipants[0] == participant);
		TestTrue(TEXT("Resolved nested subject includes recipe template"), replacementScreen->RecipeTemplates[0] == recipe);
		retainedMessage = replacementScreen->Messages[0].Get();
		retainedSubject = replacementScreen->Subjects[0].Get();
	}

	const TStrongObjectPtr<UMounteaJsonObject> messageGuard(retainedMessage);
	const TStrongObjectPtr<UMounteaJsonObject> subjectGuard(retainedSubject);
	FGuid retainedRecipeGuid;
	TestNull(TEXT("Crafting invocation cleans up its own subject after dispatch"), commandInvocation->GetInvocationSubject());
	TestTrue(TEXT("JSON nested crafting subject survives invocation cleanup"), IsValid(retainedSubject) &&
		retainedSubject->GetGuidField(TEXT("recipeGuid"), retainedRecipeGuid) && retainedRecipeGuid == recipe->RecipeGuid);
	TestTrue(TEXT("Previous crafting screen receives no command after replacement"), originScreen->Commands.IsEmpty());
	TestFalse(TEXT("Crafting command cannot dispatch twice"), UMounteaInventoryStatics::ExecuteInventoryAction(commandInvocation));
	subject->SetGuidField(TEXT("recipeGuid"), recipe->RecipeGuid, result);
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(provider, nullptr);
	auto* missingScreenInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(provider, replacementScreen);
	replacementScreen->ResetCommands();
	if (!TestNotNull(TEXT("Crafting action initializes before a screen is open"), missingScreenInvocation))
		return false;

	TestTrue(TEXT("Crafting command resolves a screen opened after initialization"), UMounteaInventoryStatics::ExecuteInventoryAction(missingScreenInvocation));
	if (TestEqual(TEXT("Later crafting screen receives the command"), replacementScreen->Commands.Num(), 1))
	{
		TestTrue(TEXT("Later screen receives exact crafting invocation"), replacementScreen->Actions[0] == missingScreenInvocation);
		TestTrue(TEXT("Later screen receives original crafting provider"), replacementScreen->Providers[0] == provider);
		TestTrue(TEXT("Later crafting command also carries a JSON envelope"), replacementScreen->AllPayloadsAreJson && replacementScreen->AllContextsValid);
		TestEqual(TEXT("Later screen receives captured recipe"), replacementScreen->RecipeGuids[0], recipe->RecipeGuid);
		TestTrue(TEXT("Independent crafting activations use different JSON messages"), replacementScreen->Messages[0].Get() != retainedMessage);
		TestTrue(TEXT("Independent activations use different nested crafting subjects"), replacementScreen->Subjects[0].Get() != retainedSubject);
		if (IsValid(replacementScreen->Subjects[0].Get()))
			replacementScreen->Subjects[0]->SetGuidField(TEXT("recipeGuid"), FGuid::NewGuid(), result);

		TestTrue(TEXT("Mutating second envelope leaves first recipe subject intact"), IsValid(retainedSubject) &&
			retainedSubject->GetGuidField(TEXT("recipeGuid"), retainedRecipeGuid) && retainedRecipeGuid == recipe->RecipeGuid);
	}

	auto* closedScreenInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, command, subject);
	if (!TestNotNull(TEXT("Crafting action initializes while a screen is open"), closedScreenInvocation))
		return false;

	IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(provider, nullptr);
	originScreen->ResetCommands();
	replacementScreen->ResetCommands();
	TestFalse(TEXT("Crafting command fails when screen closes before execution"), UMounteaInventoryStatics::ExecuteInventoryAction(closedScreenInvocation));
	TestTrue(TEXT("Closed crafting screens receive no command"), originScreen->Commands.IsEmpty() && replacementScreen->Commands.IsEmpty());

	participant->CraftingPossible = true;
	TestTrue(TEXT("Generic recipe class enables when ingredients become available"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, classConfigured, subject));
	auto* classInvocation = UMounteaInventoryStatics::CreateInitializedItemAction(provider, classConfigured, subject);
	TestTrue(TEXT("Generic recipe class produces a separate initialized invocation"), classInvocation && classInvocation != classConfigured);
	TestTrue(TEXT("Recipe class default stays configured"), classConfigured->IsConfiguredAction());
	TestNull(TEXT("Recipe class default keeps no invocation payload"), Cast<UMounteaActionContextRecipeProbe>(classConfigured)->GetPayload());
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
	TestFalse(TEXT("Generic command class rejects a forgotten recipe"), UMounteaItemActionContextStatics::IsItemActionEnabled(provider, classCommand, subject));
	TestNull(TEXT("Generic command class cannot initialize for a forgotten recipe"), UMounteaInventoryStatics::CreateInitializedItemAction(provider, classCommand, subject));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaCategorySelectedResponseTest, "Mountea.InventorySystem.UI.CategorySelectedResponse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaCategorySelectedResponseTest::RunTest(const FString& Parameters)
{
	auto* inventory = NewObject<UMounteaInventoryUIComponent>();
	auto* crafting = NewObject<UMounteaCraftingParticipantUIComponent>();

	for (const bool isCrafting : { false, true })
	{
		auto* screen = NewObject<UMounteaActionContextWidgetProbe>();
		const FString domain = isCrafting ? TEXT("Crafting") : TEXT("Inventory");

		if (isCrafting)
			IMounteaAdvancedCraftingParticipantUIInterface::Execute_SetCraftingWidget(crafting, screen);
		else
			IMounteaAdvancedInventoryUIManagerInterface::Execute_SetInventoryWidget(inventory, screen);

		auto selectCategory = [&](const FString& CategoryId)
		{
			if (isCrafting)
				IMounteaAdvancedCraftingParticipantUIInterface::Execute_CraftingCategorySelected(crafting, CategoryId);
			else
				IMounteaAdvancedInventoryUIManagerInterface::Execute_CategorySelected(inventory, CategoryId);
		};

		auto verifyResponse = [&](int32 ExpectedCount, const FString& ExpectedCategoryId)
		{
			if (!TestEqual(*(domain + TEXT(" dispatch count")), screen->Commands.Num(), ExpectedCount) ||
				!TestEqual(*(domain + TEXT(" payload count")), screen->Messages.Num(), ExpectedCount))
				return;

			TestEqual(*(domain + TEXT(" exact category command")), screen->Commands.Last(), FString(TEXT("CategorySelected")));
			auto* payload = screen->Messages.Last().Get();

			if (!TestNotNull(*(domain + TEXT(" category JSON payload")), payload))
				return;

			TArray<FString> errors;
			TestTrue(*(domain + TEXT(" CategorySelectedResponse schema")),
				UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(payload, TEXT("CategorySelectedResponse"), errors));
			FString categoryId;
			TestTrue(*(domain + TEXT(" CategoryId field exists")), payload->GetStringField(TEXT("CategoryId"), categoryId));
			TestEqual(*(domain + TEXT(" CategoryId value")), categoryId, ExpectedCategoryId);
		};

		screen->ResetCommands();
		selectCategory(TEXT("Weapons"));
		verifyResponse(1, TEXT("Weapons"));
		selectCategory(TEXT("wEaPoNs"));
		verifyResponse(1, TEXT("Weapons"));
		selectCategory(TEXT(""));
		verifyResponse(2, TEXT(""));
		selectCategory(TEXT(""));
		verifyResponse(2, TEXT(""));
	}

	return true;
}

#endif
