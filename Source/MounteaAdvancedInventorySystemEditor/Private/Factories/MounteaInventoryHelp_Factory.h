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

#include "Factories/Factory.h"
#include "MounteaInventoryHelp_Factory.generated.h"

/** Opens the documentation from the Inventory & Equipment asset menu. */
UCLASS()
class UMounteaInventoryHelp_Factory : public UFactory
{
	GENERATED_BODY()

public:
	UMounteaInventoryHelp_Factory();

	virtual bool ShouldShowInNewMenu() const override;
	virtual uint32 GetMenuCategories() const override;
	virtual FText GetDisplayName() const override;
	virtual FText GetToolTip() const override;
	virtual FName GetNewAssetIconOverride() const override;
	virtual FName GetNewAssetThumbnailOverride() const override;
	virtual bool ConfigureProperties() override;
};
