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

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "MounteaInventoryDropConfig.generated.h"

/** Controls placement of the actor specified by an inventory item template when the item is dropped. */
UCLASS(ClassGroup=(Mountea), BlueprintType, DisplayName="Inventory Drop Config")
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryDropConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Offset in centimeters from the inventory owner's origin, in its local coordinate system. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drop|Placement", meta=(Units="cm"))
	FVector SpawnOffset = FVector(100.0, 0.0, 0.0);

	/** Blocking responses on this channel prevent placement, regardless of the spawn collision handling method. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drop|Placement")
	TEnumAsByte<ECollisionChannel> PlacementCollisionChannel = ECC_Visibility;

	/** Minimum half-size of the placement clearance box, including actors without collision or visible bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drop|Placement", meta=(Units="cm", ClampMin="1.0"))
	FVector MinimumClearanceExtent = FVector(10.0);

	/** Minimum spacing of the centered 8 by 8 fallback grid. Larger actor footprints increase this spacing automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drop|Placement", meta=(Units="cm", ClampMin="1.0"))
	float GridSpacing = 25.0f;

	/** Determines engine collision handling after a clear placement is found. The final location must still pass placement validation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drop|Placement")
	ESpawnActorCollisionHandlingMethod SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
};
