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


#include "Slate/MounteaAdvancedInventoryAnimatedSwitcher.h"


UMounteaAdvancedInventoryAnimatedSwitcher::UMounteaAdvancedInventoryAnimatedSwitcher(
	const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	this->OnActiveWidgetIndexChanged.AddUObject(this, &UMounteaAdvancedInventoryAnimatedSwitcher::ProcessIndexChanged);
	this->OnTransitioningChanged.AddUObject(this, &UMounteaAdvancedInventoryAnimatedSwitcher::ProcessTransitionChanged);
}

void UMounteaAdvancedInventoryAnimatedSwitcher::ProcessIndexChanged(UWidget* Widget, int32 Index) const
{
	// Instant switches have no transition callbacks. Animated switches change index midway.
	if (!this->bTransitionInProgress)
		this->OnAnimationFinished.Broadcast(Widget, Index);
}

void UMounteaAdvancedInventoryAnimatedSwitcher::ProcessTransitionChanged(bool bTransitioning)
{
	this->bTransitionInProgress = bTransitioning;

	if (!bTransitioning)
		this->OnAnimationFinished.Broadcast(this->GetActiveWidget(), this->GetActiveWidgetIndex());
}

#if WITH_EDITOR

const FText UMounteaAdvancedInventoryAnimatedSwitcher::GetPaletteCategory()
{
	return NSLOCTEXT("MounteaAdvancedInventory", "WidgetPaletteCategory", "Mountea Advanced Inventory & Equipment");
}

#endif
