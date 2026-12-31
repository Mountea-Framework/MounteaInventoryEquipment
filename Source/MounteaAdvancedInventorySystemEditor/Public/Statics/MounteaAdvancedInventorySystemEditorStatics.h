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
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/SoftObjectPath.h"
#include "MounteaAdvancedInventorySystemEditorStatics.generated.h"

class UWidgetBlueprint;

/**
 * 
 */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEMEDITOR_API
	UMounteaAdvancedInventorySystemEditorStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	/**
	 * Adds a tag to a Designer widget, creating its widget tags component when needed.
	 * @param Blueprint Widget Blueprint to edit. The caller decides when to save it.
	 * @param WidgetName Name of the widget in this Blueprint's Designer tree.
	 * @param Tag Gameplay tag to add while preserving all existing tags.
	 * @return True when the component contains the requested tag.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Editor|Widgets",
		meta=(MounteaSetter),
		DisplayName="Add Designer Widget Tag")
	static bool AddDesignerWidgetTag(UWidgetBlueprint* Blueprint, FName WidgetName, FGameplayTag Tag);

	
	static void OpenSettings(const FString& ContainerName, const FString& CategoryName, const FString& SectionName);
	static void OpenAsset(const FString& AssetPath);
	static void OpenConfig(const FSoftObjectPath& ConfigPath, FText& OutMessage, const FText& ErrorMessage);
};
