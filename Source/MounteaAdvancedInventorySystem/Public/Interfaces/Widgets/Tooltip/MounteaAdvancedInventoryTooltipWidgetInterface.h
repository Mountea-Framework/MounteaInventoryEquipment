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
#include "MounteaAdvancedInventoryTooltipWidgetInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryTooltipWidgetInterface : public UInterface
{
	GENERATED_BODY()
};


class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryTooltipWidgetInterface
{
	GENERATED_BODY()
public:
	/**
	 * Updates the tooltip to describe the item in the supplied inventory slot.
	 *
	 * @param SlotId Slot data for the item being shown.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Tooltip",
		DisplayName="Set Tooltip Item")
	void SetTooltipItem(const FInventorySlot& SlotId);
	virtual void SetTooltipItem_Implementation(const FInventorySlot& SlotId) = 0;
	
	/**
	 * Updates the heading displayed above the tooltip body.
	 *
	 * @param HeaderText Text to display as the heading.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Tooltip",
		DisplayName="Set Tooltip Header")
	void SetTooltipHeader(const FText& HeaderText);
	virtual void SetTooltipHeader_Implementation(const FText& HeaderText) = 0;
	
	/**
	 * Updates the descriptive text below the tooltip heading.
	 *
	 * @param BodyText Text to display in the body.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Inventory|Tooltip",
		DisplayName="Set Tooltip Body")
	void SetTooltipBody(const FText& BodyText);
	virtual void SetTooltipBody_Implementation(const FText& BodyText) = 0;
};
