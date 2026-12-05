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

#include "Kismet/BlueprintFunctionLibrary.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "MounteaItemActionContextStatics.generated.h"

class UMounteaInventoryScriptableAction;
class UMounteaJsonObject;

/** Blueprint queries for action bindings owned by inventory, crafting and other context providers. */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaItemActionContextStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/**
	 * Looks up the live inventory item identified by the payload's inventory and item GUID.
	 * @param Payload Inventory subject with owningInventory or a selected-item payload with inventory.
	 * @param Inventory Inventory containing the item, cleared if the lookup fails.
	 * @param Item Current item, cleared if the lookup fails.
	 * @return True when the specified inventory still contains the item.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Actions|Context",
		meta=(MounteaGetter),
		DisplayName="Resolve Item From Payload")
	static bool ResolveItemFromPayload(const UMounteaJsonObject* Payload,
		TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory, FMounteaInventoryItem& Item);

	/**
	 * Checks whether the captured subject still resolves for the configured action.
	 *
	 * @param Target Object providing the item action context.
	 * @param ConfiguredAction Configured action displayed by the caller.
	 * @param Subject Selection captured for this action binding.
	 * @return True when the provider recognizes a valid target for this action.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Actions|Context",
		meta=(MounteaValidate),
		DisplayName="Is Item Action Valid")
	static bool IsItemActionValid(
		UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaItemActionContextInterface")) UObject* Target,
		UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject);

	/**
	 * Checks whether the action can currently be activated for the captured subject.
	 *
	 * @param Target Object providing the item action context.
	 * @param ConfiguredAction Configured action displayed by the caller.
	 * @param Subject Selection captured for this action binding.
	 * @return True when the target resolves and the provider permits activation.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Actions|Context",
		meta=(MounteaValidate),
		DisplayName="Is Item Action Enabled")
	static bool IsItemActionEnabled(
		UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaItemActionContextInterface")) UObject* Target,
		UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject);

	/**
	 * Sends an ItemAction JSON message to the provider's current screen. The message includes
	 * the provider, the executing action and a copy of the resolved subject.
	 *
	 * @param Action Executing invocation carrying the captured subject and resolved context.
	 * @param Command Name delivered to the screen's Process Widget Command event.
	 * @return True if the provider's current screen received the command.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Actions|Context",
		meta=(MounteaSetter),
		DisplayName="Execute Item Action Command")
	static bool ExecuteItemActionCommand(UMounteaInventoryScriptableAction* Action, FName Command);

private:

	static bool CanQueryContext(const UObject* Target, const UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject);
};
