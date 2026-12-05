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
#include "MounteaAdvancedQuickUseItemInterface.generated.h"

class USkeletalMesh;
class UStaticMesh;

UINTERFACE(MinimalAPI, Blueprintable, BlueprintType)
class UMounteaAdvancedQuickUseItemInterface : public UInterface
{
	GENERATED_BODY()
};

class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedQuickUseItemInterface
{
	GENERATED_BODY()

public:

	/**
	 * Assigns the static mesh displayed by this quick-use item when supported.
	 *
	 * @param NewStaticMesh Static mesh to assign.
	 * @return True if the mesh was assigned successfully; otherwise false, including when unsupported.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Quick Use",
		DisplayName="Set Static Mesh")
	bool SetStaticMesh(UStaticMesh* NewStaticMesh);
	virtual bool SetStaticMesh_Implementation(UStaticMesh* NewStaticMesh)
	{
		(void)NewStaticMesh;
		return false;
	}

	/**
	 * Assigns the skeletal mesh displayed by this quick-use item when supported.
	 *
	 * @param NewSkeletalMesh Skeletal mesh to assign.
	 * @return True if the mesh was assigned successfully; otherwise false, including when unsupported.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Quick Use",
		DisplayName="Set Skeletal Mesh")
	bool SetSkeletalMesh(USkeletalMesh* NewSkeletalMesh);
	virtual bool SetSkeletalMesh_Implementation(USkeletalMesh* NewSkeletalMesh)
	{
		(void)NewSkeletalMesh;
		return false;
	}
};
