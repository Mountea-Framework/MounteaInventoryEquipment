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
#include "MounteaSharedHUDStateTestListener.generated.h"

UCLASS(Transient)
class UMounteaSharedHUDStateTestListener : public UObject
{
	GENERATED_BODY()

public:
	TArray<bool> Received;

	/**
	 * Records each transition delivered to the player in broadcast order.
	 *
	 * @param bIsActive Whether the shared HUD has an interactive state after the change.
	 */
	UFUNCTION()
	void Record(bool bIsActive)
	{
		this->Received.Add(bIsActive);
	}
};
