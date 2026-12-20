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
#include "MounteaLootingWidgetConfig.generated.h"

class UMounteaInventoryScriptableAction;
class UUserWidget;

/** Configures the loot panel for the active inventory UI's LootModal template. */
UCLASS(ClassGroup=(Mountea), BlueprintType, DisplayName="Looting Widget Config")
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaLootingWidgetConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Modal content widget that presents the lootable inventory inside the shared modal host. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Looting",
		meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryModalContentWidgetInterface"),
		meta=(ForceShowPluginContent))
	TSoftClassPtr<UUserWidget> LootingWidgetClass;

	/** Row used to display a stack from the source inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Looting",
		meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaInventoryGenericWidgetInterface"),
		meta=(ForceShowPluginContent))
	TSoftClassPtr<UUserWidget> LootRowWidgetClass;

	/** Whether the loot panel offers Take All in addition to taking individual stacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Looting")
	bool bAllowLootAll = true;

	/** Action invoked with LootActionDefinition after the player selects a quantity. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Looting")
	TObjectPtr<UMounteaInventoryScriptableAction> LootAction;

	/** Action invoked with LootAllActionDefinition when the player chooses Take all. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Looting",
		meta=(EditCondition="bAllowLootAll"))
	TObjectPtr<UMounteaInventoryScriptableAction> LootAllAction;
};
