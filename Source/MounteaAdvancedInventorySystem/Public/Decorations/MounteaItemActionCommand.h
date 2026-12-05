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

#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "MounteaItemActionCommand.generated.h"

/** A selectable UI action that sends an ItemAction JSON message to its provider's current screen. */
UCLASS(Abstract, Blueprintable, meta=(DisplayName="Item Action Command"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaItemActionCommand : public UMounteaSelectableInventoryItemAction
{
	GENERATED_BODY()

public:
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override;
	virtual bool InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload) override;
	virtual bool ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload) override;

protected:
	/** Widget command sent to the provider's current screen on execution. */
	UPROPERTY(EditDefaultsOnly, Category="Configuration")
	FName Command;
};
