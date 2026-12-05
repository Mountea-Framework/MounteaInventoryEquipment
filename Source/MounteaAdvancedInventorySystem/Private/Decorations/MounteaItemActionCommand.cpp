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

#include "Decorations/MounteaItemActionCommand.h"

#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaItemActionContextStatics.h"

bool UMounteaItemActionCommand::IsAllowed_Implementation(const UMounteaJsonObject* Payload) const
{
	return !this->Command.IsNone() && IsValid(Payload) && Payload->IsJsonObjectValid();
}

bool UMounteaItemActionCommand::InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload)
{
	return IsValid(this->GetInvocationSubject()) && this->IsAllowed(Payload);
}

bool UMounteaItemActionCommand::ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload)
{
	return UMounteaItemActionContextStatics::ExecuteItemActionCommand(this, this->Command);
}
