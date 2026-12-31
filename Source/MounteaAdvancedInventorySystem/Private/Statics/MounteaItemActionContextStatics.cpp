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

#include "Statics/MounteaItemActionContextStatics.h"

#include "Definitions/MounteaInventoryJsonKeys.h"
#include "Blueprint/UserWidget.h"
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Dom/JsonObject.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/ItemActions/MounteaItemActionContextInterface.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"

bool UMounteaItemActionContextStatics::ResolveItemFromPayload(const UMounteaJsonObject* Payload,
	TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory, FMounteaInventoryItem& Item)
{
	Inventory = nullptr;
	Item = FMounteaInventoryItem();
	FGuid itemGuid;

	if (!IsValid(Payload) || !Payload->GetGuidField(FMounteaInventoryActionSubjectJson::ItemGuid, itemGuid) || !itemGuid.IsValid())
		return false;

	const FName inventoryField = Payload->HasField(FMounteaInventoryActionSubjectJson::LegacyInventory)
		? FMounteaInventoryActionSubjectJson::LegacyInventory
		: FMounteaInventoryActionSubjectJson::OwningInventory;
	UObject* owner = nullptr;

	if (!UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(const_cast<UMounteaJsonObject*>(Payload), inventoryField, owner) ||
		!IsValid(owner) || !owner->Implements<UMounteaAdvancedInventoryInterface>())
		return false;

	const auto item = IMounteaAdvancedInventoryInterface::Execute_FindItem(owner, FInventoryItemSearchParams(itemGuid));

	if (!item.IsItemValid())
		return false;

	Inventory = owner;
	Item = item;
	return true;
}

bool UMounteaItemActionContextStatics::CanQueryContext(const UObject* Target,
	const UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	return IsValid(Target) && Target->Implements<UMounteaItemActionContextInterface>() &&
		IsValid(ConfiguredAction) && ConfiguredAction->IsConfiguredAction() &&
		!ConfiguredAction->GetClass()->HasAnyClassFlags(CLASS_Abstract) && IsValid(Subject) && Subject->IsJsonObjectValid();
}

bool UMounteaItemActionContextStatics::IsItemActionValid(UObject* Target,
	UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	return CanQueryContext(Target, ConfiguredAction, Subject) &&
		IMounteaItemActionContextInterface::Execute_IsItemActionValid(Target, ConfiguredAction, Subject);
}

bool UMounteaItemActionContextStatics::IsItemActionEnabled(UObject* Target,
	UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject)
{
	return IsItemActionValid(Target, ConfiguredAction, Subject) &&
		IMounteaItemActionContextInterface::Execute_IsItemActionEnabled(Target, ConfiguredAction, Subject);
}

bool UMounteaItemActionContextStatics::ExecuteItemActionCommand(UMounteaInventoryScriptableAction* Action, FName Command)
{
	if (!IsValid(Action) || !Action->IsExecutingInvocation() || Command.IsNone())
		return false;

	auto* provider = static_cast<UObject*>(Action->GetImplementingOuterObject(UMounteaItemActionContextInterface::StaticClass()));

	if (!IsValid(provider))
		return false;

	auto* screen = IMounteaItemActionContextInterface::Execute_GetItemActionScreen(provider);

	if (!IsValid(screen) || !screen->Implements<UMounteaInventoryGenericWidgetInterface>())
		return false;

	const auto* context = Action->GetContextPayload();

	if (!IsValid(context) || !context->IsJsonObjectValid())
		return false;

	auto* message = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(provider, FMounteaItemActionJson::Definition);

	if (!IsValid(message))
		return false;

	const auto subject = MakeShared<FJsonObject>();
	FJsonObject::Duplicate(context->GetSharedJsonObject(), subject);
	UMounteaJsonObject* result = nullptr;

	if (!message->SetObjectFieldRaw(FMounteaItemActionJson::Subject, subject) ||
		!UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(message, FMounteaItemActionJson::ActionContext, provider, result) ||
		!UMounteaAdvancedInventoryJsonStatics::SetObjectJsonField(message, FMounteaItemActionJson::Action, Action, result))
		return false;

	IMounteaInventoryGenericWidgetInterface::Execute_ProcessInventoryWidgetCommand(screen, Command.ToString(), message);
	return true;
}
