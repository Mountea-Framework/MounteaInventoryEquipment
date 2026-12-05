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

#include "Decorations/MounteaCraftingAction.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"

bool UMounteaCraftingAction::InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload)
{
	TArray<FString> errors;
	return UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(
		const_cast<UMounteaJsonObject*>(Payload), TEXT("CraftingActionPayload"), errors);
}

bool UMounteaCraftingAction::IsAllowed_Implementation(const UMounteaJsonObject* Payload) const
{
	TArray<FString> errors;
	return UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(
		const_cast<UMounteaJsonObject*>(Payload), TEXT("CraftingActionPayload"), errors);
}
