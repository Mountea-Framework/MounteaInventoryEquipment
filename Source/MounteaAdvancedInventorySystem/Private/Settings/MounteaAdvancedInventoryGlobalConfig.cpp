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
	return MakeJsonDefinitionField(FieldName, TEXT("int"));
}

static FMounteaJsonObjectDefinitionField MakeJsonFloatDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, TEXT("real"));
}

static FMounteaJsonObjectDefinitionField MakeJsonStringDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, TEXT("string"));
}

static FMounteaJsonObjectDefinitionField MakeJsonBooleanDefinitionField(const FName FieldName)
{
	return MakeJsonDefinitionField(FieldName, TEXT("bool"));
}

static FMounteaJsonObjectDefinitionField MakeJsonStructDefinitionField(const FName FieldName, UScriptStruct* StructType)
{
	return MakeJsonDefinitionField(FieldName, TEXT("struct"), StructType);
}

static FMounteaJsonObjectDefinitionField MakeJsonArrayDefinitionField(const FName FieldName, const FName PinCategory, UObject* SubCategoryObject = nullptr)
{
	FMounteaJsonObjectDefinitionField field = MakeJsonDefinitionField(FieldName, PinCategory, SubCategoryObject);
	field.FieldValueType.ContainerType = EPinContainerType::Array;

	return field;
}

static FMounteaJsonObjectDefinitionField MakeJsonUObjectDefinitionField(const FName FieldName, UClass* ObjectClass = nullptr)
{
	return MakeJsonDefinitionField(FieldName, TEXT("object"), ObjectClass ? ObjectClass : UObject::StaticClass());
}

static FMounteaJsonObjectDefinitionField MakeJsonSoftObjectPtrDefinitionField(const FName FieldName, UClass* ObjectClass = nullptr)
{
	return MakeJsonDefinitionField(FieldName, TEXT("softobject"), ObjectClass ? ObjectClass : UObject::StaticClass());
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

	this->JsonObjectDefinitions.Add(TEXT("ScreenPresentation"), MakeJsonObjectDefinition(
		TEXT("Presentation context for a screen opened independently of tab navigation."),
		{
			MakeJsonBooleanDefinitionField(TEXT("standalone"))
		}
	));

	// ModalBaseDefinition
	JsonObjectDefinitions.Add(TEXT("ModalBaseDefinition"), MakeJsonObjectDefinition(
		TEXT("Shared base for modal requests: the modal data and the modal type."),
		{
			MakeJsonStructDefinitionField(TEXT("modalData"), TBaseStructure<FMounteaModalsConfig>::Get()),
			MakeJsonStringDefinitionField(TEXT("modalType")),
			MakeJsonUObjectDefinitionField(TEXT("modalInitiator"), UInterface::StaticClass())
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("ModalLootDefinition"), MakeJsonObjectDefinition(
		TEXT("Opens a loot panel for the source inventory. The modal initiator is the inventory that receives the items."),
		{
			MakeJsonDefinitionField(TEXT("sourceInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass())
		},
		{
			MakeJsonDefinitionInclude(TEXT("ModalBaseDefinition"))
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("LootRowCreateRequest"), MakeJsonObjectDefinition(
		TEXT("Creates a loot row for one inventory stack. The registrar receives the row's selection command."),
		{
			MakeJsonDefinitionField(TEXT("registrarObject"), TEXT("interface"), UMounteaInventoryGenericWidgetInterface::StaticClass()),
			MakeJsonBooleanDefinitionField(TEXT("bSelected"))
		},
		{
			MakeJsonDefinitionInclude(TEXT("InventoryActionSubject"))
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("LootAllActionDefinition"), MakeJsonObjectDefinition(
		TEXT("Identifies the inventory to loot and the inventory receiving the items."),
		{
			MakeJsonDefinitionField(TEXT("sourceInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass()),
			MakeJsonDefinitionField(TEXT("destinationInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass())
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("LootActionDefinition"), MakeJsonObjectDefinition(
		TEXT("Requests a quantity from one stack in the source inventory."),
		{
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get()),
			MakeJsonIntDefinitionField(TEXT("quantity"))
		},
		{
			MakeJsonDefinitionInclude(TEXT("LootAllActionDefinition"))
		}
	));

	// ModalItemDefinition
	JsonObjectDefinitions.Add(TEXT("ModalItemDefinition"), MakeJsonObjectDefinition(
		TEXT("Adds the item GUID that a modal refers to."),
		{
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())
		}
	));

	// ModalSliderDefinition
	JsonObjectDefinitions.Add(TEXT("ModalSliderDefinition"), MakeJsonObjectDefinition(
		TEXT("Adds the integer range used by a quantity slider modal."),
		{
			MakeJsonStructDefinitionField(TEXT("sliderRange"), TBaseStructure<FIntPoint>::Get())
		}
	));

	// ModalItemQuantityDefinition
	auto quantityActionField = MakeJsonSoftObjectPtrDefinitionField(TEXT("action"), UMounteaSelectableInventoryItemAction::StaticClass());
	quantityActionField.bRequired = false;
	quantityActionField.bOmitIfUnset = true;

	this->JsonObjectDefinitions.Add(TEXT("ModalItemQuantityDefinition"), MakeJsonObjectDefinition(
		TEXT("Request to choose an item quantity. Optionally links the response to a queued item action."),
		{
			quantityActionField
		},
		{
			MakeJsonDefinitionInclude(TEXT("ModalBaseDefinition")),
			MakeJsonDefinitionInclude(TEXT("ModalItemDefinition")),
			MakeJsonDefinitionInclude(TEXT("ModalSliderDefinition"))
		}
	));

	// ModalResponseBaseDefinition
	JsonObjectDefinitions.Add(TEXT("ModalResponseBaseDefinition"), MakeJsonObjectDefinition(
		TEXT("Shared base for modal responses: the answering modal type and whether it was confirmed."),
		{
			MakeJsonStringDefinitionField(TEXT("modalType")),
			MakeJsonBooleanDefinitionField(TEXT("confirmed")),
			MakeJsonUObjectDefinitionField(TEXT("responseInitiator"), UInterface::StaticClass())
		}
	));

	// ModalItemResponseDefinition
	JsonObjectDefinitions.Add(TEXT("ModalItemResponseDefinition"), MakeJsonObjectDefinition(
		TEXT("Modal response for an item: adds the item GUID to the base response."),
		{
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())
		},
		{
			MakeJsonDefinitionInclude(TEXT("ModalResponseBaseDefinition"))
		}
	));

	// ModalQuantityResponseDefinition
	JsonObjectDefinitions.Add(TEXT("ModalQuantityResponseDefinition"), MakeJsonObjectDefinition(
		TEXT("Modal response for an item quantity: adds the chosen quantity."),
		{
			MakeJsonIntDefinitionField(TEXT("quantity"))
		},
		{
			MakeJsonDefinitionInclude(TEXT("ModalItemResponseDefinition"))
		}
	));

	// CategorySelectedRequest
	JsonObjectDefinitions.Add(TEXT("CategorySelectedRequest"), MakeJsonObjectDefinition(
		TEXT("Request sent when a category is selected: the category widget and its ID."),
		{
			MakeJsonUObjectDefinitionField(TEXT("CategoryWidget"), UObject::StaticClass()),
			MakeJsonStringDefinitionField(TEXT("CategoryId"))
		}
	));

	// CategorySelectedResponse
	JsonObjectDefinitions.Add(TEXT("CategorySelectedResponse"), MakeJsonObjectDefinition(
		TEXT("Response to a category selection: the selected category ID."),
		{
			MakeJsonStringDefinitionField(TEXT("CategoryId"))
		}
	));

	// CategoriesCreateRequest
	JsonObjectDefinitions.Add(TEXT("CategoriesCreateRequest"), MakeJsonObjectDefinition(
		TEXT("Request to create category widgets: the widget class and the registrar object."),
		{
			MakeJsonDefinitionField(TEXT("CategoryWidgetClass"), TEXT("softclass"), UUserWidget::StaticClass()),
			MakeJsonUObjectDefinitionField(TEXT("RegistrarObject"))
		}
	));

	// ItemsCreateRequest
	JsonObjectDefinitions.Add(TEXT("ItemsCreateRequest"), MakeJsonObjectDefinition(
		TEXT("Request to create item widgets for a category: widget class, registrar, category ID and item GUIDs."),
		{
			MakeJsonDefinitionField(TEXT("ItemWidgetClass"), TEXT("softclass"), UUserWidget::StaticClass()),
			MakeJsonUObjectDefinitionField(TEXT("RegistrarObject")),
			MakeJsonStringDefinitionField(TEXT("categoryId")),
			MakeJsonArrayDefinitionField(TEXT("itemGuids"), TEXT("struct"), TBaseStructure<FGuid>::Get())
		}
	));

	// ItemCreateRequest
	JsonObjectDefinitions.Add(TEXT("ItemCreateRequest"), MakeJsonObjectDefinition(
		TEXT("Request to create a single item widget: registrar, category ID and item GUID."),
		{
			MakeJsonUObjectDefinitionField(TEXT("RegistrarObject")),
			MakeJsonStringDefinitionField(TEXT("categoryId")),
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())
		}
	));

	// ItemSelectedRequest
	JsonObjectDefinitions.Add(TEXT("ItemSelectedRequest"), MakeJsonObjectDefinition(
		TEXT("Request sent when an item is selected: the item widget, its GUID and parent category."),
		{
			MakeJsonUObjectDefinitionField(TEXT("ItemWidget"), UObject::StaticClass()),
			MakeJsonStructDefinitionField(TEXT("ItemId"), TBaseStructure<FGuid>::Get()),
			MakeJsonStringDefinitionField(TEXT("ParentCategory"))
		}
	));

	// ItemSelectedResponse
	JsonObjectDefinitions.Add(TEXT("ItemSelectedResponse"), MakeJsonObjectDefinition(
		TEXT("Response to an item selection: the item GUID and parent category."),
		{
			MakeJsonStructDefinitionField(TEXT("ItemId"), TBaseStructure<FGuid>::Get()),
			MakeJsonStringDefinitionField(TEXT("ParentCategory"))
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("ToggleFavoriteState"), MakeJsonObjectDefinition(
		TEXT("Identifies the inventory entry whose favorite state should be toggled."),
		{
			MakeJsonStructDefinitionField(TEXT("AffectedEntry"), TBaseStructure<FGuid>::Get())
		}
	));

	// InventoryItemChangePayload
	JsonObjectDefinitions.Add(TEXT("InventoryItemChangePayload"), MakeJsonObjectDefinition(
		TEXT("Payload for an inventory item change: the item GUID."),
		{
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())
		}
	));

	// InventoryItemQuantityChangePayload
	JsonObjectDefinitions.Add(TEXT("InventoryItemQuantityChangePayload"), MakeJsonObjectDefinition(
		TEXT("Payload for an inventory item quantity change: adds the new quantity."),
		{
			MakeJsonIntDefinitionField(TEXT("quantity"))
		},
		{
			MakeJsonDefinitionInclude(TEXT("InventoryItemChangePayload"))
		}
	));

	// CraftingIngredientPayload
	JsonObjectDefinitions.Add(TEXT("CraftingIngredientPayload"), MakeJsonObjectDefinition(
		TEXT("Crafting ingredient payload: the ingredient template and its required quantities."),
		{
			MakeJsonUObjectDefinitionField(TEXT("ingredientTemplate"), UMounteaInventoryItemTemplate::StaticClass()),
			MakeJsonStructDefinitionField(TEXT("quantities"), TBaseStructure<FIntPoint>::Get())
		}
	));

	// CraftingRecipePayload
	JsonObjectDefinitions.Add(TEXT("CraftingRecipePayload"), MakeJsonObjectDefinition(
		TEXT("Crafting recipe payload: the recipe template and whether the ingredients are sufficient."),
		{
			MakeJsonUObjectDefinitionField(TEXT("recipeTemplate"), UMounteaRecipeTemplate::StaticClass()),
			MakeJsonBooleanDefinitionField(TEXT("hasEnoughIngredients"))
		}
	));

	auto actionContextField = MakeJsonUObjectDefinitionField(TEXT("actionContext"), UInterface::StaticClass());
	auto subjectField = MakeJsonUObjectDefinitionField(TEXT("subject"), UMounteaJsonObject::StaticClass());
	auto actionField = MakeJsonUObjectDefinitionField(TEXT("action"), UMounteaInventoryScriptableAction::StaticClass());
	actionField.bRequired = false;
	actionField.bOmitIfUnset = true;

	this->JsonObjectDefinitions.Add(TEXT("ItemAction"), MakeJsonObjectDefinition(
		TEXT("Identifies the action context provider and subject. Screen commands include the executing action and the resolved subject."),
		{
			actionContextField,
			subjectField,
			actionField
		}
	));

	this->JsonObjectDefinitions.Add(TEXT("InventoryActionSubject"), MakeJsonObjectDefinition(
		TEXT("Identifies a selected inventory item by its owning inventory and item GUID."),
		{
			MakeJsonDefinitionField(TEXT("owningInventory"), TEXT("interface"), UMounteaAdvancedInventoryInterface::StaticClass()),
			MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())
		}
	));

	// CraftingActionSubject
	this->JsonObjectDefinitions.Add(TEXT("CraftingActionSubject"), MakeJsonObjectDefinition(
		TEXT("Identifies the recipe selected for an action context to resolve."),
		{
			MakeJsonStructDefinitionField(TEXT("recipeGuid"), TBaseStructure<FGuid>::Get())
		}
	));

	// CraftingActionPayload
	this->JsonObjectDefinitions.Add(TEXT("CraftingActionPayload"), MakeJsonObjectDefinition(
		TEXT("Resolved crafting action payload: the crafting participant, recipe GUID and recipe template."),
		{
			MakeJsonDefinitionField(TEXT("craftingParticipant"), TEXT("interface"), UMounteaAdvancedCraftingParticipantInterface::StaticClass()),
			MakeJsonStructDefinitionField(TEXT("recipeGuid"), TBaseStructure<FGuid>::Get()),
			MakeJsonUObjectDefinitionField(TEXT("recipeTemplate"), UMounteaRecipeTemplate::StaticClass())
		}
	));

	actionContextField.bRequired = false;
	actionContextField.bOmitIfUnset = true;
	subjectField.bRequired = false;
	subjectField.bOmitIfUnset = true;

	auto widgetClassField = MakeJsonDefinitionField(TEXT("itemActionWidgetClass"), TEXT("softclass"), UUserWidget::StaticClass());
	widgetClassField.bRequired = false;
	widgetClassField.bOmitIfUnset = true;

	auto orderField = MakeJsonIntDefinitionField(TEXT("order"));
	orderField.bRequired = false;
	orderField.bOmitIfUnset = true;
	orderField.DefaultIntValue = INDEX_NONE;

	// ItemSelected_ItemActions
	this->JsonObjectDefinitions.Add(TEXT("ItemSelected_ItemActions"), MakeJsonObjectDefinition(
		TEXT("Replaces one footer group in array order. Supply actionContext and subject when the actions target a selected subject. Optional itemActionWidgetClass specifies the widget class for the actions in this list. An empty actions array clears the group."),
		{
			MakeJsonStructDefinitionField(TEXT("groupId"), FGameplayTag::StaticStruct()),
			MakeJsonArrayDefinitionField(TEXT("actions"), TEXT("object"), UMounteaInventoryScriptableAction::StaticClass()),
			actionContextField,
			subjectField,
			widgetClassField
		}
	));

	// ItemSelected_ItemAction
	this->JsonObjectDefinitions.Add(TEXT("ItemSelected_ItemAction"), MakeJsonObjectDefinition(
		TEXT("Adds an action to one footer group. Supply actionContext and subject when the action targets a selected subject. Optional itemActionWidgetClass specifies the widget class for this action. Omit order or use INDEX_NONE to append."),
		{
			MakeJsonStructDefinitionField(TEXT("groupId"), FGameplayTag::StaticStruct()),
			MakeJsonUObjectDefinitionField(TEXT("action"), UMounteaInventoryScriptableAction::StaticClass()),
			actionContextField,
			subjectField,
			orderField,
			widgetClassField
		}
	));

	// FooterActionRemove
	this->JsonObjectDefinitions.Add(TEXT("FooterActionRemove"), MakeJsonObjectDefinition(
		TEXT("Removes the specified action instance from one footer action group."),
		{
			MakeJsonStructDefinitionField(TEXT("groupId"), FGameplayTag::StaticStruct()),
			MakeJsonUObjectDefinitionField(TEXT("action"), UMounteaInventoryScriptableAction::StaticClass())
		}
	));

	// FooterActionsReset
	this->JsonObjectDefinitions.Add(TEXT("FooterActionsReset"), MakeJsonObjectDefinition(
		TEXT("Clears the group identified by groupId. Call Reset Footer Actions without a payload to clear all groups."),
		{
			MakeJsonStructDefinitionField(TEXT("groupId"), FGameplayTag::StaticStruct())
		}
	));

	// FooterActionsSnapshot
	this->JsonObjectDefinitions.Add(TEXT("FooterActionsSnapshot"), MakeJsonObjectDefinition(
		TEXT("Lists the footer groups in display order. Each element uses the FooterActionsSnapshotGroup definition."),
		{
			MakeJsonArrayDefinitionField(TEXT("groups"), TEXT("object"), UMounteaJsonObject::StaticClass())
		}
	));

	// FooterActionsSnapshotGroup
	this->JsonObjectDefinitions.Add(TEXT("FooterActionsSnapshotGroup"), MakeJsonObjectDefinition(
		TEXT("Lists one group's actions in display order. Each ItemSelected_ItemAction entry identifies its target through actionContext and the nested subject when applicable."),
		{
			MakeJsonStructDefinitionField(TEXT("groupId"), FGameplayTag::StaticStruct()),
			MakeJsonArrayDefinitionField(TEXT("entries"), TEXT("object"), UMounteaJsonObject::StaticClass())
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

	const FString baseKey = TEXT("NotificationBasePayload");
	const FString itemContextKey = TEXT("NotificationItemContext");
	const FString inventoryKey = TEXT("InventoryNotificationPayload");
	const FString craftingKey = TEXT("CraftingNotificationPayload");

	this->JsonObjectDefinitions.FindOrAdd(baseKey, MakeJsonObjectDefinition(
		TEXT("Identifies the notification type and supplies optional card appearance and dismissal settings."),
		{
			MakeJsonStringDefinitionField(TEXT("type")),
			makeOptional(MakeJsonIntDefinitionField(TEXT("severity"))),
			makeOptional(MakeJsonBooleanDefinitionField(TEXT("showProgressBar"))),
			makeOptional(MakeJsonBooleanDefinitionField(TEXT("canBeClosed"))),
			makeOptional(MakeJsonStringDefinitionField(TEXT("backgroundColor")))
		}));

	this->JsonObjectDefinitions.FindOrAdd(itemContextKey, MakeJsonObjectDefinition(
		TEXT("Optional item identity, display name and imagery captured when the notification is created."),
		{
			makeOptional(MakeJsonStructDefinitionField(TEXT("itemGuid"), TBaseStructure<FGuid>::Get())),
			makeOptional(MakeJsonDefinitionField(TEXT("itemName"), TEXT("text"))),
			makeOptional(MakeJsonStringDefinitionField(TEXT("categoryId"))),
			makeOptional(MakeJsonStringDefinitionField(TEXT("subCategoryId"))),
			makeOptional(MakeJsonStringDefinitionField(TEXT("thumbnail")))
		}));

	const TArray<FMounteaJsonObjectDefinitionInclude> includes = { MakeJsonDefinitionInclude(baseKey), MakeJsonDefinitionInclude(itemContextKey) };
	this->JsonObjectDefinitions.FindOrAdd(inventoryKey, MakeJsonObjectDefinition(
		TEXT("Captured inventory notification facts and optional card presentation settings. Item fields are optional when no item can be resolved."),
		{
			MakeJsonIntDefinitionField(TEXT("quantity")),
			makeOptional(MakeJsonFloatDefinitionField(TEXT("durabilityDelta")))
		}, includes));

	this->JsonObjectDefinitions.FindOrAdd(craftingKey, MakeJsonObjectDefinition(
		TEXT("Captured recipe notification facts and optional output item presentation. Failures do not require an output item."),
		{
			makeOptional(MakeJsonIntDefinitionField(TEXT("quantity"))),
			makeOptional(MakeJsonStructDefinitionField(TEXT("recipeGuid"), TBaseStructure<FGuid>::Get())),
			makeOptional(MakeJsonDefinitionField(TEXT("recipeName"), TEXT("text"))),
			makeOptional(MakeJsonDefinitionField(TEXT("reason"), TEXT("text")))
		}, includes));
}

#endif
