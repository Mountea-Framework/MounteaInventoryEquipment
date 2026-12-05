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

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MounteaAdvancedInventoryCategoriesWrapperWidgetInterface.generated.h"

class IMounteaAdvancedInventoryUIManagerInterface;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryCategoriesWrapperWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedInventoryCategoriesWrapperWidgetInterface manages category selection wrapper widgets.
 * Categories wrapper interfaces handle active category tracking and state management
 * for category selection containers within inventory interfaces.
 *
 * @see [Category Widgets](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 * @see IMounteaAdvancedInventoryCategoryWidgetInterface
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryCategoriesWrapperWidgetInterface
{
	GENERATED_BODY()

public:

	/**
	 * Sets the category identifier tracked as active by this wrapper.
	 *
	 * @param ActiveCategoryId Identifier of the category to mark as active.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Categories",
		DisplayName="Set Active Category ID")
	void SetActiveCategoryId(const FString& ActiveCategoryId);
	virtual void SetActiveCategoryId_Implementation(const FString& ActiveCategoryId) = 0;

	/**
	 * Retrieves the category identifier currently tracked as active by this wrapper.
	 *
	 * @return Identifier of the active category.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Categories",
		DisplayName="Get Active Category ID")
	FString GetActiveCategoryId() const;
	virtual FString GetActiveCategoryId_Implementation() const = 0;
};
