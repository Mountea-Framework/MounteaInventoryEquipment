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

#include "Statics/MounteaInventoryTransferStatics.h"

#include "Statics/MounteaInventoryStatics.h"

int32 UMounteaInventoryTransferStatics::TransferItemBetweenInventories(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source,
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Destination, const FGuid& ItemGuid, int32 Quantity)
{
	return UMounteaInventoryStatics::TransferItem(Source, Destination, ItemGuid, Quantity);
}
