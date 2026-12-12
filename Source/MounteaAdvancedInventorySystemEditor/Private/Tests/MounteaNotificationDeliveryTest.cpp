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

#include "MounteaNotificationTestListener.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/MounteaInventoryComponent.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Helpers/MounteaJsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Statics/MounteaCraftingStatics.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryNotificationsStatics.h"
#include "Statics/MounteaInventoryStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaNotificationDeliveryTest, "Mountea.InventorySystemEditor.Notification.Delivery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaNotificationDeliveryTest::RunTest(const FString& Parameters)
{
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	auto previous = settings->GlobalUIConfig;
	auto previousDefinitions = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalUIConfig = previous;
		settings->GlobalConfig = previousDefinitions;
	};

	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	settings->GlobalUIConfig = config;
	config->SetDefaultNotificationConfig();
	auto* registry = NewObject<UMounteaAdvancedInventoryGlobalConfig>();
	registry->SetupNotificationDefinitions();
	settings->GlobalConfig = registry;

	auto* inventory = NewObject<UMounteaInventoryComponent>();
	auto* listener = NewObject<UMounteaNotificationTestListener>();
	FMounteaInventoryNotificationProcessedBinding binding;
	binding.BindDynamic(listener, &UMounteaNotificationTestListener::Record);
	TestTrue(TEXT("Public notification binding succeeds"), UMounteaInventoryStatics::BindToOnNotificationProcessed(inventory, binding));
	auto* itemTemplate = NewObject<UMounteaInventoryItemTemplate>();
	itemTemplate->DisplayName = FText::FromString(TEXT("Iron"));
	itemTemplate->ItemCategory = TEXT("Material");
	itemTemplate->ItemSubCategory = TEXT("Metal");
	itemTemplate->MaxQuantity = 10;
	itemTemplate->bHasDurability = true;
	itemTemplate->MaxDurability = 10.0f;

	// Deliberately keep this snapshot out of the inventory. Successful presentation cannot rely on FindItem.
	FMounteaInventoryItem item(itemTemplate, 3, 5.0f, inventory);
	FInventoryItemArray array;
	item.PostReplicatedAdd(array);
	item.Quantity = 2;
	item.Durability = 5.5f;
	item.PostReplicatedChange(array);
	item.Durability = 10.0f;
	item.PostReplicatedChange(array);
	item.Durability = 2.0f;
	item.PostReplicatedChange(array);
	item.Durability = 0.0f;
	item.PostReplicatedChange(array);
	item.PostReplicatedChange(array);
	item.PreReplicatedRemove(array);

	const TArray<FString> expected = { TEXT("Item Added"), TEXT("Item Removed"), TEXT("Item Durability Increased"),
		TEXT("Item Durability Max"), TEXT("Item Durability Decreased"), TEXT("Item Durability Zero"), TEXT("Item Removed") };
	if (!TestEqual(TEXT("One delivery per change, including both changes from a single update"), listener->Received.Num(), expected.Num()))
		return false;

	for (int32 index = 0; index < expected.Num(); ++index)
	{
		FString type, category;
		FGuid guid;
		auto* payload = listener->Received[index].Payload.Get();
		if (!TestNotNull(TEXT("Inventory snapshot payload"), payload))
			return false;
		TArray<FString> errors;
		TestTrue(TEXT("Emitted inventory payload matches the notification definition"),
			UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(payload, TEXT("InventoryNotificationPayload"), errors));
		payload->GetStringField(TEXT("type"), type);
		payload->GetStringField(TEXT("subCategoryId"), category);
		payload->GetGuidField(TEXT("itemGuid"), guid);
		TestEqual(TEXT("Notification type and ordering"), type, expected[index]);
		TestEqual(TEXT("Subcategory snapshot"), category, FString(TEXT("Metal")));
		TestEqual(TEXT("Original item identity"), guid, item.GetGuid());
	}
	TestEqual(TEXT("Removal preserves name and absolute quantity"), listener->Received.Last().SubText.ToString(), FString(TEXT("-2x Iron")));
	float delta = 0;
	listener->Received[2].Payload->GetFloatField(TEXT("durabilityDelta"), delta);
	TestEqual(TEXT("Fractional durability is retained"), delta, 0.5f);
	int32 severity = INDEX_NONE;
	TestTrue(TEXT("A broken item supplies its own severity"), listener->Received[5].Payload->GetIntField(TEXT("severity"), severity));
	TestEqual(TEXT("Broken item severity"), severity, static_cast<int32>(EInventoryNotificationCategory::EINC_Error));

	config->NotificationConfigs.FindChecked(TEXT("Item Removed")).bIsEnabled = false;
	item.PreReplicatedRemove(array);
	TestEqual(TEXT("Disabled row produces no delegate delivery"), listener->Received.Num(), expected.Num());
	TestTrue(TEXT("Missing config suppressed"), UMounteaInventoryNotificationsStatics::CreateNotificationFromPayload(TEXT("Missing"), nullptr).bIsSuppressed);

	FInventoryNotificationConfig simple;
	simple.SubText = FText::FromString(TEXT("Ready"));
	config->NotificationConfigs.Add(TEXT("Simple"), simple);
	const auto basic = UMounteaInventoryNotificationsStatics::CreateNotificationFromPayload(TEXT("Simple"), nullptr);
	TestFalse(TEXT("Plain card accepted"), basic.bIsSuppressed);
	TestNull(TEXT("Plain card needs no JSON object"), basic.Payload.Get());

	registry->JsonObjectDefinitions.Add(TEXT("CustomBody"));
	config->NotificationConfigs.FindChecked(TEXT("Simple")).PayloadDefinitionKey = TEXT("CustomBody");
	TestEqual(TEXT("Key getter resolves the configured definition"), UMounteaInventoryNotificationsStatics::GetNotificationPayloadDefinitionKey(TEXT("Simple")), FString(TEXT("CustomBody")));
	TestTrue(TEXT("Dropdown includes the configured custom definition"), config->GetNotificationPayloadDefinitionKeys().ContainsByPredicate([](const FPropertyTextString& Option)
	{
		return Option.ValueString == TEXT("CustomBody");
	}));
	const auto* field = FInventoryNotificationConfig::StaticStruct()->FindPropertyByName(TEXT("PayloadDefinitionKey"));
	const FString optionsPath = field ? field->GetMetaData(TEXT("GetOptions")) : FString();
	TestNotNull(TEXT("Details panel can find the external options function"), FindObject<UFunction>(nullptr, *optionsPath));
	registry->JsonObjectDefinitions.Remove(TEXT("CustomBody"));
	TestTrue(TEXT("Stale definition returns empty"), UMounteaInventoryNotificationsStatics::GetNotificationPayloadDefinitionKey(TEXT("Simple")).IsEmpty());

	auto* recipe = NewObject<UMounteaRecipeTemplate>();
	recipe->ResultItem = itemTemplate;
	FMounteaCraftingResult result;
	result.bCraftingSuccess = true;
	const auto success = UMounteaCraftingStatics::CreateNotificationData(recipe, result);
	TArray<FString> errors;
	TestTrue(TEXT("Emitted recipe GUID matches the crafting notification definition"),
		UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(success.Payload, TEXT("CraftingNotificationPayload"), errors));
	FString category;
	TestTrue(TEXT("Crafting output supplies category context"), success.Payload && success.Payload->GetStringField(TEXT("categoryId"), category));
	TestEqual(TEXT("Crafting output category"), category, itemTemplate->ItemCategory);
	result.bCraftingSuccess = false;
	result.FailureReason = FText::FromString(TEXT("Missing ingredients"));
	config->NotificationConfigs.FindChecked(TEXT("Crafting Failed")).SubText = FText::FromString(TEXT("{reason}"));
	const auto failure = UMounteaCraftingStatics::CreateNotificationData(nullptr, result);
	TestEqual(TEXT("Failure without a recipe or item"), failure.SubText.ToString(), result.FailureReason.ToString());
	severity = INDEX_NONE;
	TestTrue(TEXT("A failed recipe supplies its own severity"), failure.Payload && failure.Payload->GetIntField(TEXT("severity"), severity));
	TestEqual(TEXT("Failed recipe severity"), severity, static_cast<int32>(EInventoryNotificationCategory::EINC_Error));
	return true;
}

#endif
