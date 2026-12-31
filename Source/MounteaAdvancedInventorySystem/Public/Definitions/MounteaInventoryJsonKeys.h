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

#pragma once

#include "CoreMinimal.h"

// Pin categories shared by default definitions and the runtime JSON validator.
struct FMounteaJsonDefinitionPinTypes
{
	inline static const FName Boolean = TEXT("bool");
	inline static const FName Byte = TEXT("byte");
	inline static const FName Class = TEXT("class");
	inline static const FName Int = TEXT("int");
	inline static const FName Int64 = TEXT("int64");
	inline static const FName Interface = TEXT("interface");
	inline static const FName Name = TEXT("name");
	inline static const FName Object = TEXT("object");
	inline static const FName Real = TEXT("real");
	inline static const FName SoftClass = TEXT("softclass");
	inline static const FName SoftObject = TEXT("softobject");
	inline static const FName String = TEXT("string");
	inline static const FName Struct = TEXT("struct");
	inline static const FName Text = TEXT("text");
};

// Field names are serialized into JSON and used to generate Blueprint pins.
struct FMounteaInventoryJsonFields
{
	inline static const FName Action = TEXT("action");
	inline static const FName ActionContext = TEXT("actionContext");
	inline static const FName Actions = TEXT("actions");
	inline static const FName AffectedEntry = TEXT("affectedEntry");
	inline static const FName BackgroundColor = TEXT("backgroundColor");
	inline static const FName BSelected = TEXT("bSelected");
	inline static const FName CanBeClosed = TEXT("canBeClosed");
	inline static const FName CategoryId = TEXT("categoryId");
	inline static const FName CategoryWidget = TEXT("categoryWidget");
	inline static const FName CategoryWidgetClass = TEXT("categoryWidgetClass");
	inline static const FName Confirmed = TEXT("confirmed");
	inline static const FName CraftingParticipant = TEXT("craftingParticipant");
	inline static const FName DestinationInventory = TEXT("destinationInventory");
	inline static const FName DurabilityDelta = TEXT("durabilityDelta");
	inline static const FName Entries = TEXT("entries");
	inline static const FName GroupId = TEXT("groupId");
	inline static const FName Groups = TEXT("groups");
	inline static const FName HasEnoughIngredients = TEXT("hasEnoughIngredients");
	inline static const FName IngredientTemplate = TEXT("ingredientTemplate");
	inline static const FName ItemActionWidgetClass = TEXT("itemActionWidgetClass");
	inline static const FName ItemGuid = TEXT("itemGuid");
	inline static const FName ItemGuids = TEXT("itemGuids");
	inline static const FName ItemId = TEXT("itemId");
	inline static const FName ItemName = TEXT("itemName");
	inline static const FName ItemWidget = TEXT("itemWidget");
	inline static const FName ItemWidgetClass = TEXT("itemWidgetClass");
	inline static const FName ModalData = TEXT("modalData");
	inline static const FName ModalInitiator = TEXT("modalInitiator");
	inline static const FName ModalType = TEXT("modalType");
	inline static const FName Order = TEXT("order");
	inline static const FName OwningInventory = TEXT("owningInventory");
	inline static const FName ParentCategory = TEXT("parentCategory");
	inline static const FName Quantities = TEXT("quantities");
	inline static const FName Quantity = TEXT("quantity");
	inline static const FName Reason = TEXT("reason");
	inline static const FName RecipeGuid = TEXT("recipeGuid");
	inline static const FName RecipeName = TEXT("recipeName");
	inline static const FName RecipeTemplate = TEXT("recipeTemplate");
	inline static const FName RegistrarObject = TEXT("registrarObject");
	inline static const FName ResponseInitiator = TEXT("responseInitiator");
	inline static const FName Severity = TEXT("severity");
	inline static const FName ShowProgressBar = TEXT("showProgressBar");
	inline static const FName SliderRange = TEXT("sliderRange");
	inline static const FName SourceInventory = TEXT("sourceInventory");
	inline static const FName Standalone = TEXT("standalone");
	inline static const FName SubCategoryId = TEXT("subCategoryId");
	inline static const FName Subject = TEXT("subject");
	inline static const FName Thumbnail = TEXT("thumbnail");
	inline static const FName Type = TEXT("type");
};

// Each payload exposes its own fields and the fields supplied by included definitions.
struct FMounteaScreenPresentationJson
{
	inline static const FString Definition = TEXT("ScreenPresentation");
	inline static const FName& Standalone = FMounteaInventoryJsonFields::Standalone;
};

struct FMounteaModalBaseDefinitionJson
{
	inline static const FString Definition = TEXT("ModalBaseDefinition");
	inline static const FName& ModalData = FMounteaInventoryJsonFields::ModalData;
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& ModalInitiator = FMounteaInventoryJsonFields::ModalInitiator;
};

struct FMounteaModalLootDefinitionJson
{
	inline static const FString Definition = TEXT("ModalLootDefinition");
	inline static const FName& ModalData = FMounteaInventoryJsonFields::ModalData;
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& ModalInitiator = FMounteaInventoryJsonFields::ModalInitiator;
	inline static const FName& SourceInventory = FMounteaInventoryJsonFields::SourceInventory;
};

struct FMounteaLootRowCreateRequestJson
{
	inline static const FString Definition = TEXT("LootRowCreateRequest");
	inline static const FName& OwningInventory = FMounteaInventoryJsonFields::OwningInventory;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& RegistrarObject = FMounteaInventoryJsonFields::RegistrarObject;
	inline static const FName& BSelected = FMounteaInventoryJsonFields::BSelected;
};

struct FMounteaLootAllActionDefinitionJson
{
	inline static const FString Definition = TEXT("LootAllActionDefinition");
	inline static const FName& SourceInventory = FMounteaInventoryJsonFields::SourceInventory;
	inline static const FName& DestinationInventory = FMounteaInventoryJsonFields::DestinationInventory;
};

struct FMounteaLootActionDefinitionJson
{
	inline static const FString Definition = TEXT("LootActionDefinition");
	inline static const FName& SourceInventory = FMounteaInventoryJsonFields::SourceInventory;
	inline static const FName& DestinationInventory = FMounteaInventoryJsonFields::DestinationInventory;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& Quantity = FMounteaInventoryJsonFields::Quantity;
};

struct FMounteaModalItemDefinitionJson
{
	inline static const FString Definition = TEXT("ModalItemDefinition");
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
};

struct FMounteaModalSliderDefinitionJson
{
	inline static const FString Definition = TEXT("ModalSliderDefinition");
	inline static const FName& SliderRange = FMounteaInventoryJsonFields::SliderRange;
};

struct FMounteaModalItemQuantityDefinitionJson
{
	inline static const FString Definition = TEXT("ModalItemQuantityDefinition");
	inline static const FName& ModalData = FMounteaInventoryJsonFields::ModalData;
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& ModalInitiator = FMounteaInventoryJsonFields::ModalInitiator;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& SliderRange = FMounteaInventoryJsonFields::SliderRange;
	inline static const FName& Action = FMounteaInventoryJsonFields::Action;
};

struct FMounteaModalResponseBaseDefinitionJson
{
	inline static const FString Definition = TEXT("ModalResponseBaseDefinition");
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& Confirmed = FMounteaInventoryJsonFields::Confirmed;
	inline static const FName& ResponseInitiator = FMounteaInventoryJsonFields::ResponseInitiator;
};

struct FMounteaModalItemResponseDefinitionJson
{
	inline static const FString Definition = TEXT("ModalItemResponseDefinition");
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& Confirmed = FMounteaInventoryJsonFields::Confirmed;
	inline static const FName& ResponseInitiator = FMounteaInventoryJsonFields::ResponseInitiator;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
};

struct FMounteaModalQuantityResponseDefinitionJson
{
	inline static const FString Definition = TEXT("ModalQuantityResponseDefinition");
	inline static const FName& ModalType = FMounteaInventoryJsonFields::ModalType;
	inline static const FName& Confirmed = FMounteaInventoryJsonFields::Confirmed;
	inline static const FName& ResponseInitiator = FMounteaInventoryJsonFields::ResponseInitiator;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& Quantity = FMounteaInventoryJsonFields::Quantity;
};

struct FMounteaCategorySelectedRequestJson
{
	inline static const FString Definition = TEXT("CategorySelectedRequest");
	inline static const FName& CategoryWidget = FMounteaInventoryJsonFields::CategoryWidget;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
};

struct FMounteaCategorySelectedResponseJson
{
	inline static const FString Definition = TEXT("CategorySelectedResponse");
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
};

struct FMounteaCategoriesCreateRequestJson
{
	inline static const FString Definition = TEXT("CategoriesCreateRequest");
	inline static const FName& CategoryWidgetClass = FMounteaInventoryJsonFields::CategoryWidgetClass;
	inline static const FName& RegistrarObject = FMounteaInventoryJsonFields::RegistrarObject;
};

struct FMounteaItemsCreateRequestJson
{
	inline static const FString Definition = TEXT("ItemsCreateRequest");
	inline static const FName& ItemWidgetClass = FMounteaInventoryJsonFields::ItemWidgetClass;
	inline static const FName& RegistrarObject = FMounteaInventoryJsonFields::RegistrarObject;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
	inline static const FName& ItemGuids = FMounteaInventoryJsonFields::ItemGuids;
};

struct FMounteaItemCreateRequestJson
{
	inline static const FString Definition = TEXT("ItemCreateRequest");
	inline static const FName& RegistrarObject = FMounteaInventoryJsonFields::RegistrarObject;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
};

struct FMounteaItemSelectedRequestJson
{
	inline static const FString Definition = TEXT("ItemSelectedRequest");
	inline static const FName& ItemWidget = FMounteaInventoryJsonFields::ItemWidget;
	inline static const FName& ItemId = FMounteaInventoryJsonFields::ItemId;
	inline static const FName& ParentCategory = FMounteaInventoryJsonFields::ParentCategory;
};

struct FMounteaItemSelectedResponseJson
{
	inline static const FString Definition = TEXT("ItemSelectedResponse");
	inline static const FName& ItemId = FMounteaInventoryJsonFields::ItemId;
	inline static const FName& ParentCategory = FMounteaInventoryJsonFields::ParentCategory;
};

struct FMounteaToggleFavoriteStateJson
{
	inline static const FString Definition = TEXT("ToggleFavoriteState");
	inline static const FName& AffectedEntry = FMounteaInventoryJsonFields::AffectedEntry;
};

struct FMounteaInventoryItemChangePayloadJson
{
	inline static const FString Definition = TEXT("InventoryItemChangePayload");
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
};

struct FMounteaInventoryItemQuantityChangePayloadJson
{
	inline static const FString Definition = TEXT("InventoryItemQuantityChangePayload");
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& Quantity = FMounteaInventoryJsonFields::Quantity;
};

struct FMounteaCraftingIngredientPayloadJson
{
	inline static const FString Definition = TEXT("CraftingIngredientPayload");
	inline static const FName& IngredientTemplate = FMounteaInventoryJsonFields::IngredientTemplate;
	inline static const FName& Quantities = FMounteaInventoryJsonFields::Quantities;
};

struct FMounteaCraftingRecipePayloadJson
{
	inline static const FString Definition = TEXT("CraftingRecipePayload");
	inline static const FName& RecipeTemplate = FMounteaInventoryJsonFields::RecipeTemplate;
	inline static const FName& HasEnoughIngredients = FMounteaInventoryJsonFields::HasEnoughIngredients;
};

struct FMounteaItemActionJson
{
	inline static const FString Definition = TEXT("ItemAction");
	inline static const FName& ActionContext = FMounteaInventoryJsonFields::ActionContext;
	inline static const FName& Subject = FMounteaInventoryJsonFields::Subject;
	inline static const FName& Action = FMounteaInventoryJsonFields::Action;
};

struct FMounteaInventoryActionSubjectJson
{
	inline static const FString Definition = TEXT("InventoryActionSubject");
	// Older action payloads used this name for the owning inventory.
	inline static const FName LegacyInventory = TEXT("inventory");
	inline static const FName& OwningInventory = FMounteaInventoryJsonFields::OwningInventory;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
};

struct FMounteaCraftingActionSubjectJson
{
	inline static const FString Definition = TEXT("CraftingActionSubject");
	inline static const FName& RecipeGuid = FMounteaInventoryJsonFields::RecipeGuid;
};

struct FMounteaCraftingActionPayloadJson
{
	inline static const FString Definition = TEXT("CraftingActionPayload");
	inline static const FName& CraftingParticipant = FMounteaInventoryJsonFields::CraftingParticipant;
	inline static const FName& RecipeGuid = FMounteaInventoryJsonFields::RecipeGuid;
	inline static const FName& RecipeTemplate = FMounteaInventoryJsonFields::RecipeTemplate;
};

struct FMounteaItemSelectedItemActionsJson
{
	inline static const FString Definition = TEXT("ItemSelected_ItemActions");
	inline static const FName& GroupId = FMounteaInventoryJsonFields::GroupId;
	inline static const FName& Actions = FMounteaInventoryJsonFields::Actions;
	inline static const FName& ActionContext = FMounteaInventoryJsonFields::ActionContext;
	inline static const FName& Subject = FMounteaInventoryJsonFields::Subject;
	inline static const FName& ItemActionWidgetClass = FMounteaInventoryJsonFields::ItemActionWidgetClass;
};

struct FMounteaItemSelectedItemActionJson
{
	inline static const FString Definition = TEXT("ItemSelected_ItemAction");
	inline static const FName& GroupId = FMounteaInventoryJsonFields::GroupId;
	inline static const FName& Action = FMounteaInventoryJsonFields::Action;
	inline static const FName& ActionContext = FMounteaInventoryJsonFields::ActionContext;
	inline static const FName& Subject = FMounteaInventoryJsonFields::Subject;
	inline static const FName& ItemActionWidgetClass = FMounteaInventoryJsonFields::ItemActionWidgetClass;
	inline static const FName& Order = FMounteaInventoryJsonFields::Order;
};

struct FMounteaFooterActionRemoveJson
{
	inline static const FString Definition = TEXT("FooterActionRemove");
	inline static const FName& GroupId = FMounteaInventoryJsonFields::GroupId;
	inline static const FName& Action = FMounteaInventoryJsonFields::Action;
};

struct FMounteaFooterActionsResetJson
{
	inline static const FString Definition = TEXT("FooterActionsReset");
	inline static const FName& GroupId = FMounteaInventoryJsonFields::GroupId;
};

struct FMounteaFooterActionsSnapshotJson
{
	inline static const FString Definition = TEXT("FooterActionsSnapshot");
	inline static const FName& Groups = FMounteaInventoryJsonFields::Groups;
};

struct FMounteaFooterActionsSnapshotGroupJson
{
	inline static const FString Definition = TEXT("FooterActionsSnapshotGroup");
	inline static const FName& GroupId = FMounteaInventoryJsonFields::GroupId;
	inline static const FName& Entries = FMounteaInventoryJsonFields::Entries;
};

struct FMounteaNotificationBasePayloadJson
{
	inline static const FString Definition = TEXT("NotificationBasePayload");
	inline static const FName& Type = FMounteaInventoryJsonFields::Type;
	inline static const FName& Severity = FMounteaInventoryJsonFields::Severity;
	inline static const FName& ShowProgressBar = FMounteaInventoryJsonFields::ShowProgressBar;
	inline static const FName& CanBeClosed = FMounteaInventoryJsonFields::CanBeClosed;
	inline static const FName& BackgroundColor = FMounteaInventoryJsonFields::BackgroundColor;
};

struct FMounteaNotificationItemContextJson
{
	inline static const FString Definition = TEXT("NotificationItemContext");
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& ItemName = FMounteaInventoryJsonFields::ItemName;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
	inline static const FName& SubCategoryId = FMounteaInventoryJsonFields::SubCategoryId;
	inline static const FName& Thumbnail = FMounteaInventoryJsonFields::Thumbnail;
};

struct FMounteaInventoryNotificationPayloadJson
{
	inline static const FString Definition = TEXT("InventoryNotificationPayload");
	inline static const FName& Type = FMounteaInventoryJsonFields::Type;
	inline static const FName& Severity = FMounteaInventoryJsonFields::Severity;
	inline static const FName& ShowProgressBar = FMounteaInventoryJsonFields::ShowProgressBar;
	inline static const FName& CanBeClosed = FMounteaInventoryJsonFields::CanBeClosed;
	inline static const FName& BackgroundColor = FMounteaInventoryJsonFields::BackgroundColor;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& ItemName = FMounteaInventoryJsonFields::ItemName;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
	inline static const FName& SubCategoryId = FMounteaInventoryJsonFields::SubCategoryId;
	inline static const FName& Thumbnail = FMounteaInventoryJsonFields::Thumbnail;
	inline static const FName& Quantity = FMounteaInventoryJsonFields::Quantity;
	inline static const FName& DurabilityDelta = FMounteaInventoryJsonFields::DurabilityDelta;
};

struct FMounteaCraftingNotificationPayloadJson
{
	inline static const FString Definition = TEXT("CraftingNotificationPayload");
	inline static const FName& Type = FMounteaInventoryJsonFields::Type;
	inline static const FName& Severity = FMounteaInventoryJsonFields::Severity;
	inline static const FName& ShowProgressBar = FMounteaInventoryJsonFields::ShowProgressBar;
	inline static const FName& CanBeClosed = FMounteaInventoryJsonFields::CanBeClosed;
	inline static const FName& BackgroundColor = FMounteaInventoryJsonFields::BackgroundColor;
	inline static const FName& ItemGuid = FMounteaInventoryJsonFields::ItemGuid;
	inline static const FName& ItemName = FMounteaInventoryJsonFields::ItemName;
	inline static const FName& CategoryId = FMounteaInventoryJsonFields::CategoryId;
	inline static const FName& SubCategoryId = FMounteaInventoryJsonFields::SubCategoryId;
	inline static const FName& Thumbnail = FMounteaInventoryJsonFields::Thumbnail;
	inline static const FName& Quantity = FMounteaInventoryJsonFields::Quantity;
	inline static const FName& RecipeGuid = FMounteaInventoryJsonFields::RecipeGuid;
	inline static const FName& RecipeName = FMounteaInventoryJsonFields::RecipeName;
	inline static const FName& Reason = FMounteaInventoryJsonFields::Reason;
};

#if WITH_EDITOR
/** Maps registered built-in keys to their C++ identifiers for source dependency scans. */
struct FMounteaInventoryJsonKeys
{
	static const TMap<FString, FString>& GetDefinitionSymbols()
	{
#define MOUNTEA_JSON_SYMBOL(Payload) { Payload::Definition, TEXT(#Payload) }
		static const TMap<FString, FString> symbols = {
			MOUNTEA_JSON_SYMBOL(FMounteaScreenPresentationJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalBaseDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalLootDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaLootRowCreateRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaLootAllActionDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaLootActionDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalItemDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalSliderDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalItemQuantityDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalResponseBaseDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalItemResponseDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaModalQuantityResponseDefinitionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCategorySelectedRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCategorySelectedResponseJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCategoriesCreateRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemsCreateRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemCreateRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemSelectedRequestJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemSelectedResponseJson),
			MOUNTEA_JSON_SYMBOL(FMounteaToggleFavoriteStateJson),
			MOUNTEA_JSON_SYMBOL(FMounteaInventoryItemChangePayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaInventoryItemQuantityChangePayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCraftingIngredientPayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCraftingRecipePayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemActionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaInventoryActionSubjectJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCraftingActionSubjectJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCraftingActionPayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemSelectedItemActionsJson),
			MOUNTEA_JSON_SYMBOL(FMounteaItemSelectedItemActionJson),
			MOUNTEA_JSON_SYMBOL(FMounteaFooterActionRemoveJson),
			MOUNTEA_JSON_SYMBOL(FMounteaFooterActionsResetJson),
			MOUNTEA_JSON_SYMBOL(FMounteaFooterActionsSnapshotJson),
			MOUNTEA_JSON_SYMBOL(FMounteaFooterActionsSnapshotGroupJson),
			MOUNTEA_JSON_SYMBOL(FMounteaNotificationBasePayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaNotificationItemContextJson),
			MOUNTEA_JSON_SYMBOL(FMounteaInventoryNotificationPayloadJson),
			MOUNTEA_JSON_SYMBOL(FMounteaCraftingNotificationPayloadJson),
		};
#undef MOUNTEA_JSON_SYMBOL
		return symbols;
	}
};
#endif
