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
#include "MounteaAdvancedCraftingParticipantInterface.generated.h"

class IMounteaAdvancedCraftingStationInterface;
class IMounteaAdvancedInventoryInterface;
struct FGameplayTag;
struct FMounteaCraftingResult;

class UMounteaRecipeTemplate;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMounteaCraftingStationChanged);
DECLARE_DYNAMIC_DELEGATE(FMounteaCraftingStationChangedBinding);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCraftingFinished, const FMounteaCraftingResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRecipeLearned, const UMounteaRecipeTemplate*, RecipeTemplate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRecipeForgotten, const UMounteaRecipeTemplate*, RecipeTemplate);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaCraftingFinishedBinding, const FMounteaCraftingResult&, Result);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaRecipeLearnedBinding, const UMounteaRecipeTemplate*, RecipeTemplate);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaRecipeForgottenBinding, const UMounteaRecipeTemplate*, RecipeTemplate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMounteaCraftingStarted, const TScriptInterface<IMounteaAdvancedCraftingStationInterface>&, CraftingStation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMounteaCraftingStopped, const TScriptInterface<IMounteaAdvancedCraftingStationInterface>&, CraftingStation);

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedCraftingParticipantInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedCraftingParticipantInterface
{
	GENERATED_BODY()

public:
	
	/**
	 * Returns the recipe templates available through this participant's known-recipe collection.
	 *
	 * @return Resolved recipe templates, or an empty array when none are available.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Known Recipes")
	TArray<UMounteaRecipeTemplate*> GetKnownRecipes() const;
	virtual TArray<UMounteaRecipeTemplate*> GetKnownRecipes_Implementation() const = 0;
	
	/**
	 * Returns available known recipes filtered by crafting station type.
	 *
	 * @param CraftingStationType Required station type to match; an invalid tag disables the station filter.
	 * @return Recipes matching the station filter, or an empty array if none are available.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Recipes")
	TArray<UMounteaRecipeTemplate*> GetRecipes(const FGameplayTag& CraftingStationType) const;
	virtual TArray<UMounteaRecipeTemplate*> GetRecipes_Implementation(const FGameplayTag& CraftingStationType) const = 0;
	
	/**
	 * Finds a known recipe by its unique identifier.
	 *
	 * @param RecipeGuid Identifier of the known recipe to resolve.
	 * @return Matching recipe template, or nullptr if it is unknown or cannot be resolved.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Recipe")
	UMounteaRecipeTemplate* GetRecipe(const FGuid& RecipeGuid) const;
	virtual UMounteaRecipeTemplate* GetRecipe_Implementation(const FGuid& RecipeGuid) const = 0;

	/**
	 * Checks whether this participant knows the supplied recipe.
	 *
	 * @param RecipeTemplate Recipe template to check.
	 * @return True if the recipe is valid and known; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Is Recipe Known")
	bool IsRecipeKnown(UMounteaRecipeTemplate* RecipeTemplate) const;
	virtual bool IsRecipeKnown_Implementation(UMounteaRecipeTemplate* RecipeTemplate) const = 0;
	
	/**
	 * Adds a recipe to this participant's known recipes.
	 *
	 * @param RecipeTemplate Recipe template to learn.
	 * @return True if the recipe was learned or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Learn Recipe")
	bool LearnRecipe(UMounteaRecipeTemplate* RecipeTemplate);
	virtual bool LearnRecipe_Implementation(UMounteaRecipeTemplate* RecipeTemplate) = 0;
	
	/**
	 * Removes a recipe from this participant's known recipes.
	 *
	 * @param RecipeTemplate Recipe template to forget.
	 * @return True if the recipe was forgotten or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Forget Recipe")
	bool ForgetRecipe(UMounteaRecipeTemplate* RecipeTemplate);
	virtual bool ForgetRecipe_Implementation(UMounteaRecipeTemplate* RecipeTemplate) = 0;
	
	/**
	 * Checks recipe validity, knowledge, required station and ingredient availability for this participant.
	 *
	 * @param TemplateToCraft Recipe template to validate for crafting.
	 * @return True if the participant satisfies the recipe's crafting requirements; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Is Crafting Possible")
	bool IsCraftingPossible(UMounteaRecipeTemplate* TemplateToCraft) const;
	virtual bool IsCraftingPossible_Implementation(UMounteaRecipeTemplate* TemplateToCraft) const = 0;
	
	/**
	 * Requests crafting of the supplied recipe using this participant's inventory and crafting station.
	 *
	 * @param TemplateToCraft Recipe template to craft.
	 * @return Crafting result on authority; the default result when the request is forwarded to the server.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Start Crafting")
	FMounteaCraftingResult StartCrafting(UMounteaRecipeTemplate* TemplateToCraft);
	virtual FMounteaCraftingResult StartCrafting_Implementation(UMounteaRecipeTemplate* TemplateToCraft) = 0;
	
	/**
	 * Stops this participant's crafting flow and releases its current crafting station.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Stop Crafting")
	void StopCrafting();
	virtual void StopCrafting_Implementation() = 0;
	
	/**
	 * Returns the inventory used by this participant for ingredients and crafted items.
	 *
	 * @return Associated inventory interface, or an empty interface if none is assigned.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Parent Inventory")
	TScriptInterface<IMounteaAdvancedInventoryInterface> GetParentInventory() const;
	virtual TScriptInterface<IMounteaAdvancedInventoryInterface> GetParentInventory_Implementation() const = 0;
	
	/**
	 * Sets the inventory used by this participant for ingredients and crafted items.
	 *
	 * @param NewParentInventory Inventory interface to associate with this participant.
	 * @return True if the associated inventory changed; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Set Parent Inventory")
	bool SetParentInventory(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory);
	virtual bool SetParentInventory_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory) = 0;
	
	/**
	 * Associates this participant with a crafting station and requests use of it.
	 *
	 * @param Station Crafting station the participant should begin using.
	 * @return True if station use was initiated or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Start Using Crafting Station")
	bool StartUsingCraftingStation(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& Station);
	virtual bool StartUsingCraftingStation_Implementation(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& Station) = 0;
	
	/**
	 * Ends use of the current crafting station and clears the participant's station association.
	 *
	 * @return True if station use ended or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Stop Using Crafting Station")
	bool StopUsingCraftingStation();
	virtual bool StopUsingCraftingStation_Implementation() = 0;
	
	/**
	 * Returns the crafting station currently associated with this participant.
	 *
	 * @return Current crafting station interface, or an empty interface if none is assigned.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Station")
	TScriptInterface<IMounteaAdvancedCraftingStationInterface> GetCraftingStation() const;
	virtual TScriptInterface<IMounteaAdvancedCraftingStationInterface> GetCraftingStation_Implementation() const = 0;
	
public:
	
	/** Custom participants can opt into station notifications independently of recipe events. */
	virtual FMounteaCraftingStationChanged* GetOnCraftingStationChangedEventHandle()
	{
		return nullptr;
	}

	virtual FOnCraftingFinished& GetOnCraftingFinishedEventHandle() = 0;
	virtual FOnRecipeLearned& GetOnRecipeLearnedEventHandle() = 0;
	virtual FOnRecipeForgotten& GetOnRecipeForgottenEventHandle() = 0;
};
