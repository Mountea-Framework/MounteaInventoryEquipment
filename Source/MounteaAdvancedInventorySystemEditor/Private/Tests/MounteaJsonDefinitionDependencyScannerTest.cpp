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
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Dom/JsonObject.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "UObject/Interface.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Definitions/MounteaInventoryJsonKeys.h"
#include "Helpers/MounteaJsonDefinitionDependencyScanner.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Definitions/MounteaAdvancedInventoryGlobalUIDataTypes.h"
#include "Slate/SMounteaJsonDefinitionDependencyList.h"
#include "Helpers/MounteaJsonDefinitionDeletionCheck.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaJsonDefinitionKeyLiteralCountTest,
	"Mountea.InventorySystemEditor.JsonDefinition.KeyLiteralCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaJsonDefinitionKeyLiteralCountTest::RunTest(const FString& Parameters)
{
	const FString content = TEXT("Make(\"Item\"); Make(\"ItemX\"); Make(\"Item\");");

	TestEqual(TEXT("Quoted key counted, prefix matches ignored"), FMounteaJsonDefinitionDependencyScanner::CountKeyLiterals(content, TEXT("Item")), 2);
	TestEqual(TEXT("Missing key counts zero"), FMounteaJsonDefinitionDependencyScanner::CountKeyLiterals(content, TEXT("Recipe")), 0);
	TestEqual(TEXT("Empty key counts zero"), FMounteaJsonDefinitionDependencyScanner::CountKeyLiterals(content, FString()), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaJsonDefinitionKeyReferenceCountTest,
	"Mountea.InventorySystemEditor.JsonDefinition.KeyReferenceCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaJsonDefinitionKeyReferenceCountTest::RunTest(const FString& Parameters)
{
	const FString content = TEXT("Use(\"ItemAction\"); FMounteaItemActionJson::Definition; FMounteaItemActionJson :: Subject; ")
		TEXT("FMounteaItemActionJson/* spacing */::/* spacing */Action; ")
		TEXT("FMounteaItemActionsJson::Definition; PrefixFMounteaItemActionJson::Definition; ")
		TEXT("FMounteaItemActionJsonSuffix::Definition; FMounteaItemActionJson; ")
		TEXT("// FMounteaItemActionJson::Definition\n/* FMounteaItemActionJson::Subject */ ")
		TEXT("\"FMounteaItemActionJson::Definition\"; 'FMounteaItemActionJson::Definition'; ")
		TEXT("R\"raw(ignored \" FMounteaItemActionJson::Definition)raw\"; ")
		TEXT("u8R\"raw(ignored \" FMounteaItemActionJson::Definition)raw\"; ")
		TEXT("FMounteaItemSelectedItemActionJson::Definition; FMounteaModalLootDefinitionJson::Definition;");

	TestEqual(TEXT("Quoted key and exact scoped constants count together"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(content, TEXT("ItemAction")), 4);
	TestEqual(TEXT("Underscored built-in key maps to its exact symbol"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(content, TEXT("ItemSelected_ItemAction")), 1);
	TestEqual(TEXT("Definition suffix remains part of the struct name"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(content, TEXT("ModalLootDefinition")), 1);
	TestEqual(TEXT("Project key cannot alias a built-in symbol"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(content, TEXT("Item_Action")), 0);
	TestEqual(TEXT("Custom quoted keys remain supported"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(TEXT("Make(\"Custom_Payload\"); Make(\"Custom_PayloadExtra\");"), TEXT("Custom_Payload")), 1);
	TestEqual(TEXT("Empty key has no references"), FMounteaJsonDefinitionDependencyScanner::CountKeyReferences(content, FString()), 0);
	TestTrue(TEXT("Constants declaration header excluded"), FMounteaJsonDefinitionDependencyScanner::ShouldSkipSourceFile(TEXT("Source/Public/Definitions/MounteaInventoryJsonKeys.h")));
	TestTrue(TEXT("Legacy aliases excluded"), FMounteaJsonDefinitionDependencyScanner::ShouldSkipSourceFile(TEXT("Source/Public/Definitions/MounteaInventoryBaseCommands.h")));
	TestTrue(TEXT("Default registration file excluded"), FMounteaJsonDefinitionDependencyScanner::ShouldSkipSourceFile(TEXT("Source/Private/Settings/MounteaAdvancedInventoryGlobalConfig.cpp")));
	TestFalse(TEXT("Consumer source remains included"), FMounteaJsonDefinitionDependencyScanner::ShouldSkipSourceFile(TEXT("Source/Private/Consumer.cpp")));
	TestFalse(TEXT("Similar file names remain included"), FMounteaJsonDefinitionDependencyScanner::ShouldSkipSourceFile(TEXT("Source/Private/MounteaInventoryJsonKeysConsumer.cpp")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaJsonDefinitionSetupDefaultsTest,
	"Mountea.InventorySystemEditor.JsonDefinition.SetupDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaJsonDefinitionSetupDefaultsTest::RunTest(const FString& Parameters)
{
	UMounteaAdvancedInventoryGlobalConfig* config = NewObject<UMounteaAdvancedInventoryGlobalConfig>(GetTransientPackage());
	// Exercise the button on an existing config carrying the old inventory-only shape.
	auto& previous = config->JsonObjectDefinitions.Add(TEXT("ItemAction"));
	previous.Fields.AddDefaulted_GetRef().FieldName = TEXT("owningInventory");
	previous.Fields.AddDefaulted_GetRef().FieldName = TEXT("itemGuid");
	config->SetupDefaults();

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalConfig = previousConfig;
	};
	settings->GlobalConfig = config;

	TestEqual(TEXT("Default definition count"), config->JsonObjectDefinitions.Num(), 38);
	const auto& symbols = FMounteaInventoryJsonKeys::GetDefinitionSymbols();
	TestEqual(TEXT("Scanner covers every built-in definition"), symbols.Num(), config->JsonObjectDefinitions.Num());
	TestFalse(TEXT("Unused key removed"), config->JsonObjectDefinitions.Contains(TEXT("CraftingAction")));

	auto checkField = [this](const FString& DefinitionKey, const FName FieldName, const FName PinCategory,
		UObject* SubCategoryObject, const EPinContainerType ContainerType, const bool Required)
	{
		FMounteaJsonObjectDefinition resolvedDefinition;
		TArray<FString> errors;
		if (!TestTrue(*(DefinitionKey + TEXT(" resolves")), UMounteaAdvancedInventoryJsonStatics::ResolveJsonObjectDefinitionByKey(DefinitionKey, resolvedDefinition, errors)))
			return;

		TestEqual(*(DefinitionKey + TEXT(" resolution errors")), errors.Num(), 0);
		const FMounteaJsonObjectDefinitionField* field = resolvedDefinition.Fields.FindByPredicate([FieldName](const FMounteaJsonObjectDefinitionField& Field)
		{
			return Field.FieldName == FieldName;
		});

		const FString label = DefinitionKey + TEXT(".") + FieldName.ToString();
		if (!TestNotNull(*label, field))
			return;

		TestEqual(*(label + TEXT(" pin category")), field->FieldValueType.PinCategory, PinCategory);
		TestTrue(*(label + TEXT(" subtype")), field->FieldValueType.PinSubCategoryObject.Get() == SubCategoryObject);
		TestTrue(*(label + TEXT(" container")), field->FieldValueType.ContainerType == ContainerType);
		TestEqual(*(label + TEXT(" required")), field->bRequired, Required);
	};

	auto checkDefinition = [this, config](const FString& DefinitionKey, const int32 FieldCount, const int32 IncludeCount = 0)
	{
		const FMounteaJsonObjectDefinition* definition = config->JsonObjectDefinitions.Find(DefinitionKey);
		if (!TestNotNull(*FString::Printf(TEXT("%s exists"), *DefinitionKey), definition))
			return;

		TestEqual(*(DefinitionKey + TEXT(" field count")), definition->Fields.Num(), FieldCount);
		TestEqual(*(DefinitionKey + TEXT(" include count")), definition->IncludedDefinitions.Num(), IncludeCount);
	};

	checkDefinition(TEXT("ScreenPresentation"), 1);
	checkField(TEXT("ScreenPresentation"), TEXT("standalone"), TEXT("bool"), nullptr, EPinContainerType::None, true);
	checkDefinition(TEXT("ItemAction"), 3);
	checkField(TEXT("ItemAction"), TEXT("actionContext"), TEXT("object"), UInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("ItemAction"), TEXT("subject"), TEXT("object"), UMounteaJsonObject::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("ItemAction"), TEXT("action"), TEXT("object"), UMounteaInventoryScriptableAction::StaticClass(), EPinContainerType::None, false);
	checkDefinition(TEXT("ToggleFavoriteState"), 1);
	checkField(TEXT("ToggleFavoriteState"), TEXT("affectedEntry"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);

	checkDefinition(TEXT("ModalLootDefinition"), 1, 1);
	checkField(TEXT("ModalLootDefinition"), TEXT("modalData"), TEXT("struct"), TBaseStructure<FMounteaModalsConfig>::Get(), EPinContainerType::None, true);
	checkField(TEXT("ModalLootDefinition"), TEXT("modalType"), TEXT("string"), nullptr, EPinContainerType::None, true);
	checkField(TEXT("ModalLootDefinition"), TEXT("modalInitiator"), TEXT("object"), UInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("ModalLootDefinition"), TEXT("sourceInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass(), EPinContainerType::None, true);

	checkDefinition(TEXT("ModalItemQuantityDefinition"), 1, 3);
	checkField(TEXT("ModalItemQuantityDefinition"), TEXT("action"), TEXT("softobject"), UMounteaSelectableInventoryItemAction::StaticClass(), EPinContainerType::None, false);

	checkDefinition(TEXT("LootRowCreateRequest"), 2, 1);
	checkField(TEXT("LootRowCreateRequest"), TEXT("owningInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("LootRowCreateRequest"), TEXT("itemGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);
	checkField(TEXT("LootRowCreateRequest"), TEXT("registrarObject"), TEXT("interface"), UMounteaInventoryGenericWidgetInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("LootRowCreateRequest"), TEXT("bSelected"), TEXT("bool"), nullptr, EPinContainerType::None, true);

	checkDefinition(TEXT("LootAllActionDefinition"), 2);
	checkDefinition(TEXT("LootActionDefinition"), 2, 1);
	checkField(TEXT("LootActionDefinition"), TEXT("sourceInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("LootActionDefinition"), TEXT("destinationInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("LootActionDefinition"), TEXT("itemGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);
	checkField(TEXT("LootActionDefinition"), TEXT("quantity"), TEXT("int"), nullptr, EPinContainerType::None, true);

	checkDefinition(TEXT("InventoryActionSubject"), 2);
	checkField(TEXT("InventoryActionSubject"), TEXT("owningInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("InventoryActionSubject"), TEXT("itemGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);

	for (const FString& definitionKey : { FString(TEXT("ItemSelected_ItemActions")), FString(TEXT("ItemSelected_ItemAction")) })
	{
		checkField(definitionKey, TEXT("groupId"), TEXT("struct"), FGameplayTag::StaticStruct(), EPinContainerType::None, true);
		checkField(definitionKey, TEXT("actionContext"), TEXT("object"), UInterface::StaticClass(), EPinContainerType::None, false);
		checkField(definitionKey, TEXT("subject"), TEXT("object"), UMounteaJsonObject::StaticClass(), EPinContainerType::None, false);
		checkField(definitionKey, TEXT("itemActionWidgetClass"), TEXT("softclass"), UUserWidget::StaticClass(), EPinContainerType::None, false);
	}

	checkDefinition(TEXT("CraftingActionSubject"), 1);
	checkField(TEXT("CraftingActionSubject"), TEXT("recipeGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);
	checkDefinition(TEXT("CraftingActionPayload"), 3);
	checkField(TEXT("CraftingActionPayload"), TEXT("craftingParticipant"), TEXT("interface"), UMounteaAdvancedCraftingParticipantInterface::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("CraftingActionPayload"), TEXT("recipeGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, true);
	checkField(TEXT("CraftingActionPayload"), TEXT("recipeTemplate"), TEXT("object"), UMounteaRecipeTemplate::StaticClass(), EPinContainerType::None, true);

	TestEqual(TEXT("Screen presentation constant retains its serialized definition key"), FMounteaScreenPresentationJson::Definition, FString(TEXT("ScreenPresentation")));
	TestEqual(TEXT("Standalone constant retains its serialized spelling"), FMounteaScreenPresentationJson::Standalone.ToString(), FString(TEXT("standalone")));
	UMounteaJsonObject* presentation = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinition(config, config->JsonObjectDefinitions.FindChecked(FMounteaScreenPresentationJson::Definition));
	if (TestNotNull(TEXT("Screen presentation can be constructed"), presentation))
	{
		UMounteaJsonObject* output = nullptr;
		bool standalone = true;
		TestTrue(TEXT("Default standalone is readable through statics"), UMounteaAdvancedInventoryJsonStatics::GetBoolJsonField(presentation, FMounteaScreenPresentationJson::Standalone, standalone));
		TestFalse(TEXT("Default standalone is false"), standalone);
		for (const bool expected : { true, false })
		{
			TestTrue(TEXT("Standalone write through statics succeeds"), UMounteaAdvancedInventoryJsonStatics::SetBoolJsonField(presentation, FMounteaScreenPresentationJson::Standalone, expected, output));
			TestTrue(TEXT("Statics write returns the original payload"), output == presentation);
			standalone = !expected;
			TestTrue(TEXT("Standalone read through statics succeeds"), UMounteaAdvancedInventoryJsonStatics::GetBoolJsonField(presentation, FMounteaScreenPresentationJson::Standalone, standalone));
			TestEqual(TEXT("Standalone boolean round trip"), standalone, expected);
			auto* context = UMounteaInventoryBaseUIStatics::CreateScreenPresentation(config, expected);
			if (!TestNotNull(TEXT("Presentation builder returned a payload"), context))
				continue;

			// FString map lookup ignores case. Check the actual wire spelling instead.
			const FString json = UMounteaAdvancedInventoryJsonStatics::JsonObjectToString(context);
			TestTrue(TEXT("Serialized field name is lowerCamelCase"), json.Contains(TEXT("\"standalone\""), ESearchCase::CaseSensitive));
			TestFalse(TEXT("Serialized field has no capitalized alias"), json.Contains(TEXT("\"Standalone\""), ESearchCase::CaseSensitive));
			auto* parsed = UMounteaAdvancedInventoryJsonStatics::ParseJsonObjectFromString(config, json);
			TestEqual(TEXT("Standalone survives serialization and parsing"), UMounteaInventoryBaseUIStatics::IsStandalonePresentation(parsed), expected);
		}
	}
	UMounteaJsonObject* missingPresentation = NewObject<UMounteaJsonObject>(config);
	TestFalse(TEXT("Missing context permits normal tabs"), UMounteaInventoryBaseUIStatics::IsStandalonePresentation(nullptr));
	TestFalse(TEXT("Missing field permits normal tabs"), UMounteaInventoryBaseUIStatics::IsStandalonePresentation(missingPresentation));
	bool missingStandalone = true;
	TestFalse(TEXT("Missing standalone reports no value through statics"), UMounteaAdvancedInventoryJsonStatics::GetBoolJsonField(missingPresentation, FMounteaScreenPresentationJson::Standalone, missingStandalone));
	TestFalse(TEXT("Missing standalone falls back to false"), missingStandalone);
	TestFalse(TEXT("Reading missing standalone does not create it"), missingPresentation->GetSharedJsonObject()->HasField(TEXT("standalone")));

	for (const TPair<FString, FMounteaJsonObjectDefinition>& pair : config->JsonObjectDefinitions)
	{
		TestTrue(*(pair.Key + TEXT(" has a C++ symbol")), symbols.Contains(pair.Key));
		for (const FMounteaJsonObjectDefinitionField& field : pair.Value.Fields)
		{
			const FString name = field.FieldName.ToString();
			TestTrue(*(pair.Key + TEXT(".") + name + TEXT(" starts with a lower-case letter")), !name.IsEmpty() && FChar::IsLower(name[0]));
		}
	}

	checkDefinition(TEXT("ItemSelected_ItemActions"), 5);
	checkField(TEXT("ItemSelected_ItemActions"), TEXT("actions"), TEXT("object"), UMounteaInventoryScriptableAction::StaticClass(), EPinContainerType::Array, true);
	checkDefinition(TEXT("ItemSelected_ItemAction"), 6);
	checkField(TEXT("ItemSelected_ItemAction"), TEXT("action"), TEXT("object"), UMounteaInventoryScriptableAction::StaticClass(), EPinContainerType::None, true);
	checkField(TEXT("ItemSelected_ItemAction"), TEXT("order"), TEXT("int"), nullptr, EPinContainerType::None, false);

	checkDefinition(TEXT("FooterActionRemove"), 2);
	checkField(TEXT("FooterActionRemove"), TEXT("groupId"), TEXT("struct"), FGameplayTag::StaticStruct(), EPinContainerType::None, true);
	checkField(TEXT("FooterActionRemove"), TEXT("action"), TEXT("object"), UMounteaInventoryScriptableAction::StaticClass(), EPinContainerType::None, true);
	checkDefinition(TEXT("FooterActionsReset"), 1);
	checkField(TEXT("FooterActionsReset"), TEXT("groupId"), TEXT("struct"), FGameplayTag::StaticStruct(), EPinContainerType::None, true);
	checkDefinition(TEXT("FooterActionsSnapshot"), 1);
	checkField(TEXT("FooterActionsSnapshot"), TEXT("groups"), TEXT("object"), UMounteaJsonObject::StaticClass(), EPinContainerType::Array, true);
	checkDefinition(TEXT("FooterActionsSnapshotGroup"), 2);
	checkField(TEXT("FooterActionsSnapshotGroup"), TEXT("groupId"), TEXT("struct"), FGameplayTag::StaticStruct(), EPinContainerType::None, true);
	checkField(TEXT("FooterActionsSnapshotGroup"), TEXT("entries"), TEXT("object"), UMounteaJsonObject::StaticClass(), EPinContainerType::Array, true);
	checkDefinition(TEXT("NotificationBasePayload"), 5);
	checkDefinition(TEXT("NotificationItemContext"), 5);
	for (const FName fieldName : { FName(TEXT("type")), FName(TEXT("severity")), FName(TEXT("backgroundColor")), FName(TEXT("showProgressBar")), FName(TEXT("canBeClosed")) })
	{
		const auto& fields = config->JsonObjectDefinitions.FindChecked(TEXT("NotificationBasePayload")).Fields;
		TestTrue(*(fieldName.ToString() + TEXT(" belongs to shared presentation")), fields.ContainsByPredicate([fieldName](const FMounteaJsonObjectDefinitionField& Field)
		{
			return Field.FieldName == fieldName;
		}));
	}
	for (const FName fieldName : { FName(TEXT("itemGuid")), FName(TEXT("itemName")), FName(TEXT("categoryId")), FName(TEXT("subCategoryId")), FName(TEXT("thumbnail")) })
	{
		const auto& fields = config->JsonObjectDefinitions.FindChecked(TEXT("NotificationItemContext")).Fields;
		TestTrue(*(fieldName.ToString() + TEXT(" belongs to shared item context")), fields.ContainsByPredicate([fieldName](const FMounteaJsonObjectDefinitionField& Field)
		{
			return Field.FieldName == fieldName;
		}));
	}
	checkDefinition(TEXT("InventoryNotificationPayload"), 2, 2);
	checkDefinition(TEXT("CraftingNotificationPayload"), 4, 2);
	for (const FString& definitionKey : { FString(TEXT("InventoryNotificationPayload")), FString(TEXT("CraftingNotificationPayload")) })
	{
		const auto& includes = config->JsonObjectDefinitions.FindChecked(definitionKey).IncludedDefinitions;
		TestTrue(*(definitionKey + TEXT(" includes presentation")), includes.ContainsByPredicate([](const FMounteaJsonObjectDefinitionInclude& Include)
		{
			return Include.DefinitionKey == TEXT("NotificationBasePayload");
		}));
		TestTrue(*(definitionKey + TEXT(" includes item context")), includes.ContainsByPredicate([](const FMounteaJsonObjectDefinitionInclude& Include)
		{
			return Include.DefinitionKey == TEXT("NotificationItemContext");
		}));
		FMounteaJsonObjectDefinition resolved;
		TArray<FString> errors;
		TestTrue(*(definitionKey + TEXT(" resolves flat schema")), UMounteaAdvancedInventoryJsonStatics::ResolveJsonObjectDefinitionByKey(definitionKey, resolved, errors));
		TestEqual(*(definitionKey + TEXT(" resolved field count")), resolved.Fields.Num(), definitionKey == TEXT("InventoryNotificationPayload") ? 12 : 14);
		checkField(definitionKey, TEXT("type"), TEXT("string"), nullptr, EPinContainerType::None, true);
		checkField(definitionKey, TEXT("itemGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, false);
		checkField(definitionKey, TEXT("itemName"), TEXT("text"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("categoryId"), TEXT("string"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("subCategoryId"), TEXT("string"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("thumbnail"), TEXT("string"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("severity"), TEXT("int"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("showProgressBar"), TEXT("bool"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("canBeClosed"), TEXT("bool"), nullptr, EPinContainerType::None, false);
		checkField(definitionKey, TEXT("backgroundColor"), TEXT("string"), nullptr, EPinContainerType::None, false);
		for (const auto& field : resolved.Fields)
		{
			TestEqual(*(definitionKey + TEXT(".") + field.FieldName.ToString() + TEXT(" omission")), field.bOmitIfUnset, !field.bRequired);
		}
	}
	checkField(TEXT("InventoryNotificationPayload"), TEXT("durabilityDelta"), TEXT("real"), nullptr, EPinContainerType::None, false);
	checkField(TEXT("InventoryNotificationPayload"), TEXT("quantity"), TEXT("int"), nullptr, EPinContainerType::None, true);
	checkField(TEXT("CraftingNotificationPayload"), TEXT("recipeGuid"), TEXT("struct"), TBaseStructure<FGuid>::Get(), EPinContainerType::None, false);
	checkField(TEXT("CraftingNotificationPayload"), TEXT("recipeName"), TEXT("text"), nullptr, EPinContainerType::None, false);
	checkField(TEXT("CraftingNotificationPayload"), TEXT("reason"), TEXT("text"), nullptr, EPinContainerType::None, false);
	checkField(TEXT("CraftingNotificationPayload"), TEXT("quantity"), TEXT("int"), nullptr, EPinContainerType::None, false);

	for (const FString& definitionKey : {
		FString(TEXT("ItemAction")),
		FString(TEXT("ItemSelected_ItemActions")),
		FString(TEXT("ItemSelected_ItemAction")),
		FString(TEXT("ModalItemQuantityDefinition")) })
	{
		const FMounteaJsonObjectDefinition& definition = config->JsonObjectDefinitions.FindChecked(definitionKey);
		UMounteaJsonObject* payload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinition(config, definition);
		if (!TestNotNull(*(definitionKey + TEXT(" can be constructed")), payload))
			continue;

		for (const FMounteaJsonObjectDefinitionField& field : definition.Fields)
		{
			if (!field.bRequired)
			{
				TestTrue(*(field.FieldName.ToString() + TEXT(" opts into omission")), field.bOmitIfUnset);
				TestFalse(*(field.FieldName.ToString() + TEXT(" starts absent")), payload->GetSharedJsonObject()->HasField(field.FieldName.ToString()));
			}

			if (field.FieldName == TEXT("order"))
				TestEqual(TEXT("Omitted order fallback"), field.DefaultIntValue, INDEX_NONE);
		}
	}

	FMounteaJsonObjectDefinition defaultDefinition;
	FMounteaJsonObjectDefinitionField defaultField;
	defaultField.FieldName = TEXT("value");
	defaultField.FieldValueType.PinCategory = TEXT("int");
	defaultField.bRequired = false;
	defaultDefinition.Fields.Add(defaultField);
	UMounteaJsonObject* originalDefaults = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinition(config, defaultDefinition);
	if (TestNotNull(TEXT("Existing optional int can be constructed"), originalDefaults))
		TestEqual(TEXT("Existing optional fields retain zero default"), originalDefaults->GetSharedJsonObject()->GetIntegerField(TEXT("value")), 0);

	defaultDefinition.Fields[0].DefaultIntValue = INDEX_NONE;
	UMounteaJsonObject* configuredDefaults = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinition(config, defaultDefinition);
	if (TestNotNull(TEXT("Configured int can be constructed"), configuredDefaults))
		TestEqual(TEXT("Configured int default applied"), configuredDefaults->GetSharedJsonObject()->GetIntegerField(TEXT("value")), INDEX_NONE);


	for (const TPair<FString, FMounteaJsonObjectDefinition>& pair : config->JsonObjectDefinitions)
	{
		TestFalse(*FString::Printf(TEXT("%s has a description"), *pair.Key), pair.Value.Description.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaNotificationDefinitionCompositionTest,
	"Mountea.InventorySystemEditor.Notification.DefinitionComposition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaNotificationDefinitionCompositionTest::RunTest(const FString& Parameters)
{
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalConfig>(GetTransientPackage());
	config->SetupNotificationDefinitions();
	TestEqual(TEXT("Four composable notification definitions are installed"), config->JsonObjectDefinitions.Num(), 4);
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalConfig = previousConfig;
	};
	settings->GlobalConfig = config;

	auto findField = [](FMounteaJsonObjectDefinition& Definition, const FName Name)
	{
		return Definition.Fields.FindByPredicate([Name](const FMounteaJsonObjectDefinitionField& Field)
		{
			return Field.FieldName == Name;
		});
	};
	auto& inventory = config->JsonObjectDefinitions.FindChecked(TEXT("InventoryNotificationPayload"));
	inventory.Description = NSLOCTEXT("NotificationDefinitionTest", "AuthoredSchema", "Project notification schema");
	auto& custom = inventory.Fields.AddDefaulted_GetRef();
	custom.FieldName = TEXT("customMessage");
	custom.bRequired = false;
	custom.bOmitIfUnset = true;
	custom.DefaultIntValue = 19;

	auto* severity = findField(config->JsonObjectDefinitions.FindChecked(TEXT("NotificationBasePayload")), TEXT("severity"));
	auto* thumbnail = findField(config->JsonObjectDefinitions.FindChecked(TEXT("NotificationItemContext")), TEXT("thumbnail"));
	if (!TestNotNull(TEXT("Shared severity exists"), severity) || !TestNotNull(TEXT("Shared thumbnail exists"), thumbnail))
		return false;
	severity->DefaultIntValue = 7;
	thumbnail->DefaultIntValue = 11;

	const auto authoredDefinitions = config->JsonObjectDefinitions;
	config->SetupNotificationDefinitions();
	TestEqual(TEXT("Repeated setup retains definition count"), config->JsonObjectDefinitions.Num(), authoredDefinitions.Num());
	for (const auto& pair : authoredDefinitions)
	{
		const auto* actual = config->JsonObjectDefinitions.Find(pair.Key);
		if (TestNotNull(*(pair.Key + TEXT(" remains after repeated setup")), actual))
			TestTrue(*(pair.Key + TEXT(" preserves authored fields, flags, defaults and includes")), FMounteaJsonObjectDefinition::StaticStruct()->CompareScriptStruct(&pair.Value, actual, 0));
	}

	config->JsonObjectDefinitions.Remove(TEXT("CraftingNotificationPayload"));
	config->SetupNotificationDefinitions();
	TestEqual(TEXT("Setup restores a missing definition"), config->JsonObjectDefinitions.Num(), 4);
	TestTrue(TEXT("Restoring a missing definition preserves other authored definitions"), FMounteaJsonObjectDefinition::StaticStruct()->CompareScriptStruct(&authoredDefinitions.FindChecked(TEXT("InventoryNotificationPayload")), &config->JsonObjectDefinitions.FindChecked(TEXT("InventoryNotificationPayload")), 0));

	for (const FString& key : { FString(TEXT("InventoryNotificationPayload")), FString(TEXT("CraftingNotificationPayload")) })
	{
		FMounteaJsonObjectDefinition resolved;
		TArray<FString> errors;
		if (!TestTrue(*(key + TEXT(" resolves")), UMounteaAdvancedInventoryJsonStatics::ResolveJsonObjectDefinitionByKey(key, resolved, errors)))
			return false;
		TestEqual(*(key + TEXT(" resolution errors")), errors.Num(), 0);
		const auto* inheritedSeverity = findField(resolved, TEXT("severity"));
		if (TestNotNull(*(key + TEXT(" inherits edited severity")), inheritedSeverity))
			TestEqual(*(key + TEXT(" shared presentation edits propagate")), inheritedSeverity->DefaultIntValue, 7);
		const auto* resolvedThumbnail = findField(resolved, TEXT("thumbnail"));
		if (TestNotNull(*(key + TEXT(" inherits edited thumbnail")), resolvedThumbnail))
			TestEqual(*(key + TEXT(" shared item context edits propagate")), resolvedThumbnail->DefaultIntValue, 11);
		if (key == TEXT("CraftingNotificationPayload"))
			TestNull(TEXT("Crafting has no durability delta"), findField(resolved, TEXT("durabilityDelta")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaNotificationSettingsTest,
	"Mountea.InventorySystemEditor.Notification.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaNotificationSettingsTest::RunTest(const FString& Parameters)
{
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	TestNull(TEXT("Empty UI config suppresses an absent built-in notification"), config->FindNotificationConfig(MounteaInventoryNotificationBaseTypes::ItemAdded));
	TestNull(TEXT("Unknown type stays unavailable"), config->FindNotificationConfig(TEXT("Unknown")));
	FInventoryNotificationConfig authored;
	authored.Text = NSLOCTEXT("NotificationSettingsTest", "CustomTitle", "Custom title");
	authored.SubText = NSLOCTEXT("NotificationSettingsTest", "CustomBody", "Custom body");
	authored.bIsEnabled = false;
	authored.ExpireDuration = 17.0f;
	authored.NotificationWidgetClassOverride = TSoftClassPtr<UUserWidget>(FSoftObjectPath(TEXT("/Game/Tests/WBP_Custom.WBP_Custom_C")));
	config->NotificationTypes.Add(TEXT("Custom Notification"));
	config->NotificationConfigs.Add(TEXT("Custom Notification"), authored);
	config->NotificationConfigs.Add(MounteaInventoryNotificationBaseTypes::ItemAdded, authored);
	TestTrue(TEXT("Lookup returns the authored custom row"), config->FindNotificationConfig(TEXT("Custom Notification")) == config->NotificationConfigs.Find(TEXT("Custom Notification")));
	config->SetDefaultNotificationConfig();
	const auto& retained = config->NotificationConfigs.FindChecked(MounteaInventoryNotificationBaseTypes::ItemAdded);
	TestTrue(TEXT("Adding defaults preserves every authored row value"), FInventoryNotificationConfig::StaticStruct()->CompareScriptStruct(&authored, &retained, 0));
	TestTrue(TEXT("Durability zero default is supplied"), config->NotificationConfigs.Contains(MounteaInventoryNotificationBaseTypes::DurabilityZero));
	TestTrue(TEXT("Crafting failure default is supplied"), config->NotificationConfigs.Contains(TEXT("Crafting Failed")));
	TestEqual(TEXT("Inventory defaults use the inventory schema"), config->NotificationConfigs.FindChecked(MounteaInventoryNotificationBaseTypes::DurabilityZero).PayloadDefinitionKey, FString(TEXT("InventoryNotificationPayload")));
	TestEqual(TEXT("Crafting defaults use the crafting schema"), config->NotificationConfigs.FindChecked(TEXT("Crafting Failed")).PayloadDefinitionKey, FString(TEXT("CraftingNotificationPayload")));
	config->NotificationConfigs.Remove(MounteaInventoryNotificationBaseTypes::ItemRemoved);
	TestNull(TEXT("Deleting a default row suppresses that notification"), config->FindNotificationConfig(MounteaInventoryNotificationBaseTypes::ItemRemoved));

	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto previousConfig = settings->GlobalConfig;
	ON_SCOPE_EXIT
	{
		settings->GlobalConfig = previousConfig;
	};
	auto* globalConfig = NewObject<UMounteaAdvancedInventoryGlobalConfig>();
	globalConfig->SetupNotificationDefinitions();
	globalConfig->JsonObjectDefinitions.Add(TEXT("custom_ProjectPayload"));
	settings->GlobalConfig = globalConfig;
	const TArray<FPropertyTextString> payloadOptions = UMounteaAdvancedInventoryGlobalUIConfig::GetNotificationPayloadDefinitionKeys();
	TestEqual(TEXT("Payload options include all definitions and None"), payloadOptions.Num(), 6);
	TestTrue(TEXT("Payload None option stores an empty key"), payloadOptions.Num() > 0 && payloadOptions[0].ValueString.IsEmpty());
	TestTrue(TEXT("Payload None option has a visible label"), payloadOptions.Num() > 0 && !payloadOptions[0].DisplayName.IsEmpty());
	for (const auto& pair : globalConfig->JsonObjectDefinitions)
	{
		TestTrue(*(pair.Key + TEXT(" appears as a payload option")), payloadOptions.ContainsByPredicate([&pair](const FPropertyTextString& Option)
		{
			return Option.ValueString == pair.Key && !Option.DisplayName.IsEmpty();
		}));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaJsonDefinitionGroupBlueprintUsagesTest,
	"Mountea.InventorySystemEditor.JsonDefinition.GroupBlueprintUsages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaJsonDefinitionGroupBlueprintUsagesTest::RunTest(const FString& Parameters)
{
	TArray<FMounteaJsonDefinitionUsage> usages;
	usages.Add({ TEXT("Blueprint"), TEXT("/Game/B/Zed.Zed"), 1 });
	usages.Add({ TEXT("Blueprint"), TEXT("/Game/A/Yak.Yak"), 2 });
	usages.Add({ TEXT("Blueprint"), TEXT("/Game/A/Ant.Ant"), 1 });
	usages.Add({ TEXT("C++"), TEXT("C:/Src/Foo.cpp"), 3 });

	const TArray<FMounteaJsonDependencyGroup> groups = SMounteaJsonDefinitionDependencyList::GroupBlueprintUsages(usages);
	TestEqual(TEXT("C++ excluded, two folders"), groups.Num(), 2);
	if (groups.Num() != 2)
	{
		return true;
	}

	TestEqual(TEXT("Folders sorted"), groups[0].FolderPath, FString(TEXT("/Game/A")));
	TestEqual(TEXT("Usages in folder"), groups[0].Usages.Num(), 2);
	TestEqual(TEXT("Usages sorted by path"), groups[0].Usages[0].Path, FString(TEXT("/Game/A/Ant.Ant")));
	TestEqual(TEXT("Count kept"), groups[0].Usages[1].Count, 2);
	TestEqual(TEXT("Second folder"), groups[1].FolderPath, FString(TEXT("/Game/B")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaJsonDefinitionDeletionCheckTest,
	"Mountea.InventorySystemEditor.JsonDefinition.DeletionCheck",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaJsonDefinitionDeletionCheckTest::RunTest(const FString& Parameters)
{
	UMounteaAdvancedInventoryGlobalConfig* config = NewObject<UMounteaAdvancedInventoryGlobalConfig>(GetTransientPackage());
	FMounteaJsonObjectDefinition& parent = config->JsonObjectDefinitions.Add(TEXT("Parent"));
	FMounteaJsonObjectDefinitionInclude include;
	include.DefinitionKey = TEXT("Child");
	parent.IncludedDefinitions.Add(include);
	config->JsonObjectDefinitions.Add(TEXT("Child"));
	config->JsonObjectDefinitions.Add(TEXT("Lonely"));

	const FMounteaJsonDefinitionDeletionReport childReport = FMounteaJsonDefinitionDeletionCheck::Check(*config, TEXT("Child"), {});
	TestTrue(TEXT("Included key blocks deletion"), childReport.HasBlockers());
	TestEqual(TEXT("Includer reported"), childReport.IncludedBy.Num(), 1);

	const FMounteaJsonDefinitionDeletionReport lonelyReport = FMounteaJsonDefinitionDeletionCheck::Check(*config, TEXT("Lonely"), {});
	TestFalse(TEXT("Unused key can be deleted"), lonelyReport.HasBlockers());

	FMounteaJsonDefinitionDeletionReport unknownReport;
	TestTrue(TEXT("No scan requires confirmation even without includes"), unknownReport.RequiresConfirmation());
	const FString unknownDescription = FMounteaJsonDefinitionDeletionCheck::Describe(TEXT("Lonely"), unknownReport).ToString();
	TestFalse(TEXT("Unknown usages are not described as known usage"), unknownDescription.Contains(TEXT("is still in use")));
	TestTrue(TEXT("Unknown usages are disclosed"), unknownDescription.Contains(TEXT("usages are unknown")));
	TestTrue(TEXT("Deletion confirmation is requested"), unknownDescription.Contains(TEXT("Delete anyway?")));
	unknownReport.bScanned = true;
	TestFalse(TEXT("Scanned unused definition requires no confirmation"), unknownReport.RequiresConfirmation());
	unknownReport.IncludedBy.Add(TEXT("Parent"));
	TestTrue(TEXT("Known includes still require confirmation"), unknownReport.RequiresConfirmation());

	TArray<FMounteaJsonDefinitionUsage> usages;
	for (int32 index = 0; index < 12; index++)
	{
		usages.Add({ TEXT("C++"), FString::Printf(TEXT("File%d.cpp"), index), 1 });
	}

	const FMounteaJsonDefinitionDeletionReport usedReport = FMounteaJsonDefinitionDeletionCheck::Check(*config, TEXT("Lonely"), usages);
	TestTrue(TEXT("Usages block deletion"), usedReport.HasBlockers());
	TestTrue(TEXT("Describe lists at most 10 entries"), FMounteaJsonDefinitionDeletionCheck::Describe(TEXT("Lonely"), usedReport).ToString().Contains(TEXT("and 2 more")));
	return true;
}

#endif
