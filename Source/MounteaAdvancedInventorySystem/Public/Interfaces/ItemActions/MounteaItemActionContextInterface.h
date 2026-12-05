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

#include "UObject/Interface.h"
#include "MounteaItemActionContextInterface.generated.h"

class UMounteaInventoryScriptableAction;
class UMounteaJsonObject;
class UUserWidget;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaItemActionContextInterface : public UInterface
{
	GENERATED_BODY()
};

class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaItemActionContextInterface
{
	GENERATED_BODY()

public:

	/**
	 * Checks whether the captured subject still resolves for the configured action.
	 *
	 * @param ConfiguredAction Configured action displayed by the caller.
	 * @param Subject Selection captured for this action binding.
	 * @return True when the provider recognizes a valid target for this action.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Actions|Context",
		DisplayName="Is Item Action Valid")
	bool IsItemActionValid(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const;

	/**
	 * Checks whether the action can currently be activated for the captured subject.
	 *
	 * @param ConfiguredAction Configured action displayed by the caller.
	 * @param Subject Selection captured for this action binding.
	 * @return True when the target resolves and the provider permits activation.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Actions|Context",
		DisplayName="Is Item Action Enabled")
	bool IsItemActionEnabled(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject) const;

	/**
	 * Resolves this provider's current screen when delivering an action command.
	 *
	 * @return The current screen, or nullptr if the provider has none.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Actions|Context",
		DisplayName="Get Item Action Screen")
	UUserWidget* GetItemActionScreen() const;

	/**
	 * Resolves the captured selection into execution data for a new action instance.
	 * @param ConfiguredAction Action whose execution context is requested.
	 * @param Subject Selection captured by the caller when binding the action.
	 * @return Payload to copy into the new instance, or nullptr if the selection is unavailable.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		DisplayName="Build Item Action Payload")
	UMounteaJsonObject* BuildItemActionPayload(UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject);
};
