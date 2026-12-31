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

#include "Extensions/UIComponent.h"
#include "GameplayTagContainer.h"
#include "MounteaInventoryWidgetTagsComponent.generated.h"

/**
 * UMounteaInventoryWidgetTagsComponent identifies an individual inventory widget by its gameplay tags.
 * Assign the component to a widget in the UMG Designer to edit its tags. Each Named Slot can
 * carry its own tags so the owning inventory UI can identify the slot's role at runtime.
 *
 * @see UUIComponent
 * @see UNamedSlot
 */
UCLASS(ClassGroup=(Mountea), BlueprintType, Blueprintable,
	AutoExpandCategories=("Mountea", "Mountea|Widget Tags"),
	meta=(DisplayName="Mountea Widget Gameplay Tags"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryWidgetTagsComponent : public UUIComponent
{
	GENERATED_BODY()

public:

	/** Gameplay tags assigned to the widget that owns this component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mountea|Widget Tags",
		meta=(Categories="Mountea_Inventory.UI.ActionGroups,Mountea_Inventory.WidgetState,State"))
	FGameplayTagContainer GameplayTags;
};
