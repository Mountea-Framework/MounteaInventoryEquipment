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


#include "Definitions/MounteaAdvancedInventoryNotification.h"

FString FInventoryNotificationData::ToString() const
{
	return FString::Printf(
		TEXT("Text: %s\nSubText: %s\nFireAndForget: %s\nExpireDuration: %.2f\nPayload: %s"),
		*this->Text.ToString(),
		*this->SubText.ToString(),
		this->bFireAndForget ? TEXT("true") : TEXT("false"),
		this->ExpireDuration,
		this->Payload ? TEXT("Present") : TEXT("None")
	);
}
