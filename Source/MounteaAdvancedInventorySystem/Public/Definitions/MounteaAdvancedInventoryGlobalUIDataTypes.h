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
#include "GameplayTagContainer.h"
#include "MounteaAdvancedInventoryGlobalUIDataTypes.generated.h"

class UUserWidget;
class UMounteaInventoryScriptableAction;

/** Defines the content widget used by one modal type. */
USTRUCT(BlueprintType)
struct FMounteaModalDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault),
		meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryModalContentWidgetInterface"),
		meta=(ForceShowPluginContent),
		meta=(ForceShowEngineContent))
	TSoftClassPtr<UUserWidget> WidgetClass;
};

/**
 * A structure that represents the configuration for modal dialogs.
 *
 * This structure is derived from FTableRowBase and is intended to be used in
 * conjunction with data tables for managing modal dialog configurations.
 *
 * The configuration includes properties for specifying the title and body
 * content of the modal dialog.
 */
USTRUCT(BlueprintType)
struct FMounteaModalsConfig : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault))
	FText Title;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault),
		meta=(Multiline=true))
	FText Body;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault))
	TSoftObjectPtr<UTexture2D> Icon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault))
	uint8 bAutoClose : 1;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Modals",
		meta=(NoResetToDefault),
		meta=(EditCondition="bAutoClose", EditConditionHides),
		meta=(Units="s"),
		meta=(UIMin=0,ClampMin=0))
	int32 ModalDuration = INDEX_NONE;
};

/** Groups related action elements under a gameplay tag identifier for use in inventory UI workflows. */
USTRUCT(BlueprintType)
struct FMounteaActionsGroup
{
	GENERATED_BODY()

	/** Identifies the actions group by its gameplay tag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defaults",
		meta=(NoResetToDefault),
		meta=(Categories="Mountea_Inventory.UI.ActionGroups"))
	FGameplayTag GroupId;

	/** Stores child objects associated with this actions group. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defaults",
		meta=(NoResetToDefault))
	TArray<TObjectPtr<UMounteaInventoryScriptableAction>> ChildElements;
};
