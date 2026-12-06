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

class AActor;
class UPrimitiveComponent;
class UMounteaInventoryDropConfig;

/** Native placement implementation shared by inventory drop execution. */
class FMounteaInventoryDropPlacement
{
public:
	/** Spawns at the preferred local offset or the nearest clear site in a centered horizontal 8 by 8 grid. */
	static AActor* SpawnActor(AActor* InventoryOwner, UClass* ActorClass, const UMounteaInventoryDropConfig* Config);

private:
	static FBox BuildTemplateBounds(UClass* ActorClass, const FQuat& Rotation, const FVector& MinimumExtent,
		TArray<const UPrimitiveComponent*>& PrimitiveTemplates, TArray<FBox>& TemplateBounds);
	static void BuildGridOffsets(double Spacing, TArray<FVector>& GridOffsets);
	static bool IsActorPlacementClear(AActor* Actor, const UMounteaInventoryDropConfig* Config, const FVector& MinimumExtent);
};
