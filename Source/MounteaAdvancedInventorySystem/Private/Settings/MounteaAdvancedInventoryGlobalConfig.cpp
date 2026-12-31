// Copyright (C) 2025 Dominik (Pavlicek) Morse. All rights reserved.
//
// Developed for the Mountea Framework as a free tool. This solution is provided
// for use and sharing without charge. Redistribution is allowed under the following conditions:
//
// - You may use this solution in commercial products, provided the product is not
//   this solution itself (or unless significant modifications have been made to the solution).
// - You may not resell or redistribute the original, unmodified solution.
//
// For more information, visit: https://mountea.tools

#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"

#include "Definitions/MounteaInventoryJsonKeys.h"

#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "Definitions/MounteaAdvancedInventoryGlobalUIDataTypes.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "UObject/Interface.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"

static FMounteaJsonObjectDefinitionField MakeJsonDefinitionField(const FName FieldName, const FName PinCategory, UObject* SubCategoryObject = nullptr)
{
	FMounteaJsonObjectDefinitionField field;
	field.FieldName = FieldName;
	field.FieldValueType.PinCategory = PinCategory;
	field.FieldValueType.PinSubCategoryObject = SubCategoryObject;

	return field;
}

static FMounteaJsonObjectDefinitionField MakeJsonIntDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::Int);
}

static FMounteaJsonObjectDefinitionField MakeJsonFloatDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::Real);
}

static FMounteaJsonObjectDefinitionField MakeJsonStringDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::String);
}

static FMounteaJsonObjectDefinitionField MakeJsonBooleanDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::Boolean);
}

static FMounteaJsonObjectDefinitionField MakeJsonStructDefinitionField(const FName FieldName, UScriptStruct* StructType)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::Struct, StructType);
}

static FMounteaJsonObjectDefinitionField MakeJsonArrayDefinitionField(const FName FieldName, const FName PinCategory, UObject* SubCategoryObject = nullptr)
{
	FMounteaJsonObjectDefinitionField field = MakeJsonDefinitionField(FieldName, PinCategory, SubCategoryObject);
	field.FieldValueType.ContainerType = EPinContainerType::Array;

	return field;
}

static FMounteaJsonObjectDefinitionField MakeJsonUObjectDefinitionField(const FName FieldName, UClass* ObjectClass = nullptr)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::Object, ObjectClass ? ObjectClass : UObject::StaticClass());
}

static FMounteaJsonObjectDefinitionField MakeJsonSoftObjectPtrDefinitionField(const FName FieldName, UClass* ObjectClass = nullptr)
{
	return MakeJsonDefinitionField(FieldName, FMounteaJsonDefinitionPinTypes::SoftObject, ObjectClass ? ObjectClass : UObject::StaticClass());
}

static FMounteaJsonObjectDefinitionInclude MakeJsonDefinitionInclude(const FString& DefinitionKey)
{
	FMounteaJsonObjectDefinitionInclude include;
	include.DefinitionKey = DefinitionKey;

	return include;
}

static FMounteaJsonObjectDefinition MakeJsonObjectDefinition(
	const TCHAR* Description,
	TArray<FMounteaJsonObjectDefinitionField> Fields,
	TArray<FMounteaJsonObjectDefinitionInclude> IncludedDefinitions = {})
{
	FMounteaJsonObjectDefinition definition;
	definition.Description = FText::FromString(Description);
	definition.Fields = MoveTemp(Fields);
	definition.IncludedDefinitions = MoveTemp(IncludedDefinitions);

	return definition;
}

#if WITH_EDITOR

void UMounteaAdvancedInventoryGlobalConfig::SetupDefaults()
{
	this->SetupNotificationDefinitions();

	this->JsonObjectDefinitions.Add(FMounteaScreenPresentationJson::Definition, MakeJsonObjectDefinition(
		TEXT("Presentation context for a screen opened independently of tab navigation."),
		{
			MakeJsonBooleanDefinitionField(FMounteaScreenPresentationJson::Standalone)
		}
	));

	// ModalBaseDefinition
	JsonObjectDefinitions.Add(FMounteaModalBaseDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Shared base for modal requests: the modal data and the modal type."),
		{
			MakeJsonStructDefinitionField(FMounteaModalBaseDefinitionJson::ModalData, TBaseStructure<FMounteaModalsConfig>::Get()),
			MakeJsonStringDefinitionField(FMounteaModalBaseDefinitionJson::ModalType),
			MakeJsonUObjectDefinitionField(FMounteaModalBaseDefinitionJson::ModalInitiator, UInterface::StaticClass())
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaModalLootDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Opens a loot panel for the source inventory. The modal initiator is the inventory that receives the items."),
		{
			MakeJsonDefinitionField(FMounteaModalLootDefinitionJson::SourceInventory, FMounteaJsonDefinitionPinTypes::Interface, UMounteaAdvancedInventoryInterface::StaticClass())
		},
		{
			MakeJsonDefinitionInclude(FMounteaModalBaseDefinitionJson::Definition)
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaLootRowCreateRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Creates a loot row for one inventory stack. The registrar receives the row's selection command."),
		{
			MakeJsonDefinitionField(FMounteaLootRowCreateRequestJson::RegistrarObject, FMounteaJsonDefinitionPinTypes::Interface, UMounteaInventoryGenericWidgetInterface::StaticClass()),
			MakeJsonBooleanDefinitionField(FMounteaLootRowCreateRequestJson::BSelected)
		},
		{
			MakeJsonDefinitionInclude(FMounteaInventoryActionSubjectJson::Definition)
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaLootAllActionDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies the inventory to loot and the inventory receiving the items."),
		{
			MakeJsonDefinitionField(FMounteaLootAllActionDefinitionJson::SourceInventory, FMounteaJsonDefinitionPinTypes::Interface, UMounteaAdvancedInventoryInterface::StaticClass()),
			MakeJsonDefinitionField(FMounteaLootAllActionDefinitionJson::DestinationInventory, FMounteaJsonDefinitionPinTypes::Interface, UMounteaAdvancedInventoryInterface::StaticClass())
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaLootActionDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Requests a quantity from one stack in the source inventory."),
		{
			MakeJsonStructDefinitionField(FMounteaLootActionDefinitionJson::ItemGuid, TBaseStructure<FGuid>::Get()),
			MakeJsonIntDefinitionField(FMounteaLootActionDefinitionJson::Quantity)
		},
		{
			MakeJsonDefinitionInclude(FMounteaLootAllActionDefinitionJson::Definition)
		}
	));

	// ModalItemDefinition
	JsonObjectDefinitions.Add(FMounteaModalItemDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Adds the item GUID that a modal refers to."),
		{
			MakeJsonStructDefinitionField(FMounteaModalItemDefinitionJson::ItemGuid, TBaseStructure<FGuid>::Get())
		}
	));

	// ModalSliderDefinition
	JsonObjectDefinitions.Add(FMounteaModalSliderDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Adds the integer range used by a quantity slider modal."),
		{
			MakeJsonStructDefinitionField(FMounteaModalSliderDefinitionJson::SliderRange, TBaseStructure<FIntPoint>::Get())
		}
	));

	// ModalItemQuantityDefinition
	auto quantityActionField = MakeJsonSoftObjectPtrDefinitionField(FMounteaModalItemQuantityDefinitionJson::Action, UMounteaSelectableInventoryItemAction::StaticClass());
	quantityActionField.bRequired = false;
	quantityActionField.bOmitIfUnset = true;

	this->JsonObjectDefinitions.Add(FMounteaModalItemQuantityDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request to choose an item quantity. Optionally links the response to a queued item action."),
		{
			quantityActionField
		},
		{
			MakeJsonDefinitionInclude(FMounteaModalBaseDefinitionJson::Definition),
			MakeJsonDefinitionInclude(FMounteaModalItemDefinitionJson::Definition),
			MakeJsonDefinitionInclude(FMounteaModalSliderDefinitionJson::Definition)
		}
	));

	// ModalResponseBaseDefinition
	JsonObjectDefinitions.Add(FMounteaModalResponseBaseDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Shared base for modal responses: the answering modal type and whether it was confirmed."),
		{
			MakeJsonStringDefinitionField(FMounteaModalResponseBaseDefinitionJson::ModalType),
			MakeJsonBooleanDefinitionField(FMounteaModalResponseBaseDefinitionJson::Confirmed),
			MakeJsonUObjectDefinitionField(FMounteaModalResponseBaseDefinitionJson::ResponseInitiator, UInterface::StaticClass())
		}
	));

	// ModalItemResponseDefinition
	JsonObjectDefinitions.Add(FMounteaModalItemResponseDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Modal response for an item: adds the item GUID to the base response."),
		{
			MakeJsonStructDefinitionField(FMounteaModalItemResponseDefinitionJson::ItemGuid, TBaseStructure<FGuid>::Get())
		},
		{
			MakeJsonDefinitionInclude(FMounteaModalResponseBaseDefinitionJson::Definition)
		}
	));

	// ModalQuantityResponseDefinition
	JsonObjectDefinitions.Add(FMounteaModalQuantityResponseDefinitionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Modal response for an item quantity: adds the chosen quantity."),
		{
			MakeJsonIntDefinitionField(FMounteaModalQuantityResponseDefinitionJson::Quantity)
		},
		{
			MakeJsonDefinitionInclude(FMounteaModalItemResponseDefinitionJson::Definition)
		}
	));

	// CategorySelectedRequest
	JsonObjectDefinitions.Add(FMounteaCategorySelectedRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request sent when a category is selected: the category widget and its ID."),
		{
			MakeJsonUObjectDefinitionField(FMounteaCategorySelectedRequestJson::CategoryWidget, UObject::StaticClass()),
			MakeJsonStringDefinitionField(FMounteaCategorySelectedRequestJson::CategoryId)
		}
	));

	// CategorySelectedResponse
	JsonObjectDefinitions.Add(FMounteaCategorySelectedResponseJson::Definition, MakeJsonObjectDefinition(
		TEXT("Response to a category selection: the selected category ID."),
		{
			MakeJsonStringDefinitionField(FMounteaCategorySelectedResponseJson::CategoryId)
		}
	));

	// CategoriesCreateRequest
	JsonObjectDefinitions.Add(FMounteaCategoriesCreateRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request to create category widgets: the widget class and the registrar object."),
		{
			MakeJsonDefinitionField(FMounteaCategoriesCreateRequestJson::CategoryWidgetClass, FMounteaJsonDefinitionPinTypes::SoftClass, UUserWidget::StaticClass()),
			MakeJsonUObjectDefinitionField(FMounteaCategoriesCreateRequestJson::RegistrarObject)
		}
	));

	// ItemsCreateRequest
	JsonObjectDefinitions.Add(FMounteaItemsCreateRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request to create item widgets for a category: widget class, registrar, category ID and item GUIDs."),
		{
			MakeJsonDefinitionField(FMounteaItemsCreateRequestJson::ItemWidgetClass, FMounteaJsonDefinitionPinTypes::SoftClass, UUserWidget::StaticClass()),
			MakeJsonUObjectDefinitionField(FMounteaItemsCreateRequestJson::RegistrarObject),
			MakeJsonStringDefinitionField(FMounteaItemsCreateRequestJson::CategoryId),
			MakeJsonArrayDefinitionField(FMounteaItemsCreateRequestJson::ItemGuids, FMounteaJsonDefinitionPinTypes::Struct, TBaseStructure<FGuid>::Get())
		}
	));

	// ItemCreateRequest
	JsonObjectDefinitions.Add(FMounteaItemCreateRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request to create a single item widget: registrar, category ID and item GUID."),
		{
			MakeJsonUObjectDefinitionField(FMounteaItemCreateRequestJson::RegistrarObject),
			MakeJsonStringDefinitionField(FMounteaItemCreateRequestJson::CategoryId),
			MakeJsonStructDefinitionField(FMounteaItemCreateRequestJson::ItemGuid, TBaseStructure<FGuid>::Get())
		}
	));

	// ItemSelectedRequest
	JsonObjectDefinitions.Add(FMounteaItemSelectedRequestJson::Definition, MakeJsonObjectDefinition(
		TEXT("Request sent when an item is selected: the item widget, its GUID and parent category."),
		{
			MakeJsonUObjectDefinitionField(FMounteaItemSelectedRequestJson::ItemWidget, UObject::StaticClass()),
			MakeJsonStructDefinitionField(FMounteaItemSelectedRequestJson::ItemId, TBaseStructure<FGuid>::Get()),
			MakeJsonStringDefinitionField(FMounteaItemSelectedRequestJson::ParentCategory)
		}
	));

	// ItemSelectedResponse
	JsonObjectDefinitions.Add(FMounteaItemSelectedResponseJson::Definition, MakeJsonObjectDefinition(
		TEXT("Response to an item selection: the item GUID and parent category."),
		{
			MakeJsonStructDefinitionField(FMounteaItemSelectedResponseJson::ItemId, TBaseStructure<FGuid>::Get()),
			MakeJsonStringDefinitionField(FMounteaItemSelectedResponseJson::ParentCategory)
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaToggleFavoriteStateJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies the inventory entry whose favorite state should be toggled."),
		{
			MakeJsonStructDefinitionField(FMounteaToggleFavoriteStateJson::AffectedEntry, TBaseStructure<FGuid>::Get())
		}
	));

	// InventoryItemChangePayload
	JsonObjectDefinitions.Add(FMounteaInventoryItemChangePayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Payload for an inventory item change: the item GUID."),
		{
			MakeJsonStructDefinitionField(FMounteaInventoryItemChangePayloadJson::ItemGuid, TBaseStructure<FGuid>::Get())
		}
	));

	// InventoryItemQuantityChangePayload
	JsonObjectDefinitions.Add(FMounteaInventoryItemQuantityChangePayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Payload for an inventory item quantity change: adds the new quantity."),
		{
			MakeJsonIntDefinitionField(FMounteaInventoryItemQuantityChangePayloadJson::Quantity)
		},
		{
			MakeJsonDefinitionInclude(FMounteaInventoryItemChangePayloadJson::Definition)
		}
	));

	// CraftingIngredientPayload
	JsonObjectDefinitions.Add(FMounteaCraftingIngredientPayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Crafting ingredient payload: the ingredient template and its required quantities."),
		{
			MakeJsonUObjectDefinitionField(FMounteaCraftingIngredientPayloadJson::IngredientTemplate, UMounteaInventoryItemTemplate::StaticClass()),
			MakeJsonStructDefinitionField(FMounteaCraftingIngredientPayloadJson::Quantities, TBaseStructure<FIntPoint>::Get())
		}
	));

	// CraftingRecipePayload
	JsonObjectDefinitions.Add(FMounteaCraftingRecipePayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Crafting recipe payload: the recipe template and whether the ingredients are sufficient."),
		{
			MakeJsonUObjectDefinitionField(FMounteaCraftingRecipePayloadJson::RecipeTemplate, UMounteaRecipeTemplate::StaticClass()),
			MakeJsonBooleanDefinitionField(FMounteaCraftingRecipePayloadJson::HasEnoughIngredients)
		}
	));

	auto actionContextField = MakeJsonUObjectDefinitionField(FMounteaInventoryJsonFields::ActionContext, UInterface::StaticClass());
	auto subjectField = MakeJsonUObjectDefinitionField(FMounteaInventoryJsonFields::Subject, UMounteaJsonObject::StaticClass());
	auto actionField = MakeJsonUObjectDefinitionField(FMounteaInventoryJsonFields::Action, UMounteaInventoryScriptableAction::StaticClass());
	actionField.bRequired = false;
	actionField.bOmitIfUnset = true;

	this->JsonObjectDefinitions.Add(FMounteaItemActionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies the action context provider and subject. Screen commands include the executing action and the resolved subject."),
		{
			actionContextField,
			subjectField,
			actionField
		}
	));

	this->JsonObjectDefinitions.Add(FMounteaInventoryActionSubjectJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies a selected inventory item by its owning inventory and item GUID."),
		{
			MakeJsonDefinitionField(FMounteaInventoryActionSubjectJson::OwningInventory, FMounteaJsonDefinitionPinTypes::Interface, UMounteaAdvancedInventoryInterface::StaticClass()),
			MakeJsonStructDefinitionField(FMounteaInventoryActionSubjectJson::ItemGuid, TBaseStructure<FGuid>::Get())
		}
	));

	// CraftingActionSubject
	this->JsonObjectDefinitions.Add(FMounteaCraftingActionSubjectJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies the recipe selected for an action context to resolve."),
		{
			MakeJsonStructDefinitionField(FMounteaCraftingActionSubjectJson::RecipeGuid, TBaseStructure<FGuid>::Get())
		}
	));

	// CraftingActionPayload
	this->JsonObjectDefinitions.Add(FMounteaCraftingActionPayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Resolved crafting action payload: the crafting participant, recipe GUID and recipe template."),
		{
			MakeJsonDefinitionField(FMounteaCraftingActionPayloadJson::CraftingParticipant, FMounteaJsonDefinitionPinTypes::Interface, UMounteaAdvancedCraftingParticipantInterface::StaticClass()),
			MakeJsonStructDefinitionField(FMounteaCraftingActionPayloadJson::RecipeGuid, TBaseStructure<FGuid>::Get()),
			MakeJsonUObjectDefinitionField(FMounteaCraftingActionPayloadJson::RecipeTemplate, UMounteaRecipeTemplate::StaticClass())
		}
	));

	actionContextField.bRequired = false;
	actionContextField.bOmitIfUnset = true;
	subjectField.bRequired = false;
	subjectField.bOmitIfUnset = true;

	auto widgetClassField = MakeJsonDefinitionField(FMounteaInventoryJsonFields::ItemActionWidgetClass, FMounteaJsonDefinitionPinTypes::SoftClass, UUserWidget::StaticClass());
	widgetClassField.bRequired = false;
	widgetClassField.bOmitIfUnset = true;

	auto orderField = MakeJsonIntDefinitionField(FMounteaItemSelectedItemActionJson::Order);
	orderField.bRequired = false;
	orderField.bOmitIfUnset = true;
	orderField.DefaultIntValue = INDEX_NONE;

	// ItemSelected_ItemActions
	this->JsonObjectDefinitions.Add(FMounteaItemSelectedItemActionsJson::Definition, MakeJsonObjectDefinition(
		TEXT("Replaces one footer group in array order. Supply actionContext and subject when the actions target a selected subject. Optional itemActionWidgetClass specifies the widget class for the actions in this list. An empty actions array clears the group."),
		{
			MakeJsonStructDefinitionField(FMounteaItemSelectedItemActionsJson::GroupId, FGameplayTag::StaticStruct()),
			MakeJsonArrayDefinitionField(FMounteaItemSelectedItemActionsJson::Actions, FMounteaJsonDefinitionPinTypes::Object, UMounteaInventoryScriptableAction::StaticClass()),
			actionContextField,
			subjectField,
			widgetClassField
		}
	));

	// ItemSelected_ItemAction
	this->JsonObjectDefinitions.Add(FMounteaItemSelectedItemActionJson::Definition, MakeJsonObjectDefinition(
		TEXT("Adds an action to one footer group. Supply actionContext and subject when the action targets a selected subject. Optional itemActionWidgetClass specifies the widget class for this action. Omit order or use INDEX_NONE to append."),
		{
			MakeJsonStructDefinitionField(FMounteaItemSelectedItemActionJson::GroupId, FGameplayTag::StaticStruct()),
			MakeJsonUObjectDefinitionField(FMounteaItemSelectedItemActionJson::Action, UMounteaInventoryScriptableAction::StaticClass()),
			actionContextField,
			subjectField,
			orderField,
			widgetClassField
		}
	));

	// FooterActionRemove
	this->JsonObjectDefinitions.Add(FMounteaFooterActionRemoveJson::Definition, MakeJsonObjectDefinition(
		TEXT("Removes the specified action instance from one footer action group."),
		{
			MakeJsonStructDefinitionField(FMounteaFooterActionRemoveJson::GroupId, FGameplayTag::StaticStruct()),
			MakeJsonUObjectDefinitionField(FMounteaFooterActionRemoveJson::Action, UMounteaInventoryScriptableAction::StaticClass())
		}
	));

	// FooterActionsReset
	this->JsonObjectDefinitions.Add(FMounteaFooterActionsResetJson::Definition, MakeJsonObjectDefinition(
		TEXT("Clears the group identified by groupId. Call Reset Footer Actions without a payload to clear all groups."),
		{
			MakeJsonStructDefinitionField(FMounteaFooterActionsResetJson::GroupId, FGameplayTag::StaticStruct())
		}
	));

	// FooterActionsSnapshot
	this->JsonObjectDefinitions.Add(FMounteaFooterActionsSnapshotJson::Definition, MakeJsonObjectDefinition(
		TEXT("Lists the footer groups in display order. Each element uses the FooterActionsSnapshotGroup definition."),
		{
			MakeJsonArrayDefinitionField(FMounteaFooterActionsSnapshotJson::Groups, FMounteaJsonDefinitionPinTypes::Object, UMounteaJsonObject::StaticClass())
		}
	));

	// FooterActionsSnapshotGroup
	this->JsonObjectDefinitions.Add(FMounteaFooterActionsSnapshotGroupJson::Definition, MakeJsonObjectDefinition(
		TEXT("Lists one group's actions in display order. Each ItemSelected_ItemAction entry identifies its target through actionContext and the nested subject when applicable."),
		{
			MakeJsonStructDefinitionField(FMounteaFooterActionsSnapshotGroupJson::GroupId, FGameplayTag::StaticStruct()),
			MakeJsonArrayDefinitionField(FMounteaFooterActionsSnapshotGroupJson::Entries, FMounteaJsonDefinitionPinTypes::Object, UMounteaJsonObject::StaticClass())
		}
	));
}

void UMounteaAdvancedInventoryGlobalConfig::SetupNotificationDefinitions()
{
	auto makeOptional = [](FMounteaJsonObjectDefinitionField Field)
	{
		Field.bRequired = false;
		Field.bOmitIfUnset = true;
		return Field;
	};

	this->JsonObjectDefinitions.FindOrAdd(FMounteaNotificationBasePayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Identifies the notification type and supplies optional card appearance and dismissal settings."),
		{
			MakeJsonStringDefinitionField(FMounteaNotificationBasePayloadJson::Type),
			makeOptional(MakeJsonIntDefinitionField(FMounteaNotificationBasePayloadJson::Severity)),
			makeOptional(MakeJsonBooleanDefinitionField(FMounteaNotificationBasePayloadJson::ShowProgressBar)),
			makeOptional(MakeJsonBooleanDefinitionField(FMounteaNotificationBasePayloadJson::CanBeClosed)),
			makeOptional(MakeJsonStringDefinitionField(FMounteaNotificationBasePayloadJson::BackgroundColor))
		}));

	this->JsonObjectDefinitions.FindOrAdd(FMounteaNotificationItemContextJson::Definition, MakeJsonObjectDefinition(
		TEXT("Optional item identity, display name and imagery captured when the notification is created."),
		{
			makeOptional(MakeJsonStructDefinitionField(FMounteaNotificationItemContextJson::ItemGuid, TBaseStructure<FGuid>::Get())),
			makeOptional(MakeJsonDefinitionField(FMounteaNotificationItemContextJson::ItemName, FMounteaJsonDefinitionPinTypes::Text)),
			makeOptional(MakeJsonStringDefinitionField(FMounteaNotificationItemContextJson::CategoryId)),
			makeOptional(MakeJsonStringDefinitionField(FMounteaNotificationItemContextJson::SubCategoryId)),
			makeOptional(MakeJsonStringDefinitionField(FMounteaNotificationItemContextJson::Thumbnail))
		}));

	const TArray<FMounteaJsonObjectDefinitionInclude> includes = {
		MakeJsonDefinitionInclude(FMounteaNotificationBasePayloadJson::Definition),
		MakeJsonDefinitionInclude(FMounteaNotificationItemContextJson::Definition)
	};

	this->JsonObjectDefinitions.FindOrAdd(FMounteaInventoryNotificationPayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Captured inventory notification facts and optional card presentation settings. Item fields are optional when no item can be resolved."),
		{
			MakeJsonIntDefinitionField(FMounteaInventoryNotificationPayloadJson::Quantity),
			makeOptional(MakeJsonFloatDefinitionField(FMounteaInventoryNotificationPayloadJson::DurabilityDelta))
		}, includes));

	this->JsonObjectDefinitions.FindOrAdd(FMounteaCraftingNotificationPayloadJson::Definition, MakeJsonObjectDefinition(
		TEXT("Captured recipe notification facts and optional output item presentation. Failures do not require an output item."),
		{
			makeOptional(MakeJsonIntDefinitionField(FMounteaCraftingNotificationPayloadJson::Quantity)),
			makeOptional(MakeJsonStructDefinitionField(FMounteaCraftingNotificationPayloadJson::RecipeGuid, TBaseStructure<FGuid>::Get())),
			makeOptional(MakeJsonDefinitionField(FMounteaCraftingNotificationPayloadJson::RecipeName, FMounteaJsonDefinitionPinTypes::Text)),
			makeOptional(MakeJsonDefinitionField(FMounteaCraftingNotificationPayloadJson::Reason, FMounteaJsonDefinitionPinTypes::Text))
		}, includes));
}

#endif
