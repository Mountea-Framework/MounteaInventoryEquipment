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

#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MounteaInventoryTransferStatics.generated.h"

/** Operations involving two distinct inventories. */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryTransferStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Forwards an existing Transfer Item Between Inventories node to the source inventory's transfer operation.
	 * @param Source Inventory that owns the item.
	 * @param Destination Inventory that will receive it.
	 * @param ItemGuid Identifier of the source stack.
	 * @param Quantity Maximum number of units to transfer.
	 * @return Number of units moved on authority. Asynchronous client requests return zero.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Transfer",
		meta=(MounteaSetter),
		meta=(BlueprintInternalUseOnly="true"),
		DisplayName="Transfer Item Between Inventories")
	static int32 TransferItemBetweenInventories(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source,
		const TScriptInterface<IMounteaAdvancedInventoryInterface>& Destination, const FGuid& ItemGuid, int32 Quantity);

};
