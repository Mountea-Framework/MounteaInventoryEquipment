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

#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Helpers/MounteaJsonObject.h"
#include "Interfaces/ItemActions/MounteaItemActionContextInterface.h"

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
