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


#include "Statics/MounteaCraftingStatics.h"

#include "Definitions/MounteaInventoryJsonKeys.h"

#include "Algo/Copy.h"
#include "Algo/ForEach.h"
#include "Algo/MaxElement.h"
#include "Algo/MinElement.h"
#include "Algo/Transform.h"
#include "Definitions/MounteaAdvancedInventoryNotification.h"
#include "Definitions/MounteaCraftingBaseDataTypes.h"
#include "Definitions/MounteaCraftingBaseEnums.h"
#include "Definitions/MounteaInventoryBaseDataTypes.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaInventoryItemTemplate_Recipe.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingStationInterface.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Settings/MounteaAdvancedCraftingConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaInventoryNotificationsStatics.h"

FInventoryNotificationData UMounteaCraftingStatics::CreateNotificationData(UMounteaRecipeTemplate* Recipe, const FMounteaCraftingResult& Result)
{
	const FString& type = Result.bCraftingSuccess ? MounteaInventoryNotificationBaseTypes::CraftingSucceeded : MounteaInventoryNotificationBaseTypes::CraftingFailed;
	auto* payload = NewObject<UMounteaJsonObject>();
	FFormatNamedArguments arguments;
	payload->SetStringField(FMounteaCraftingNotificationPayloadJson::Type, type, payload);

	if (!Result.bCraftingSuccess)
		payload->SetIntField(FMounteaCraftingNotificationPayloadJson::Severity, static_cast<int32>(EInventoryNotificationCategory::EINC_Error), payload);

	if (!Result.FailureReason.IsEmpty())
	{
		payload->SetTextField(FMounteaCraftingNotificationPayloadJson::Reason, Result.FailureReason, payload);
		arguments.Add(FMounteaCraftingNotificationPayloadJson::Reason.ToString(), Result.FailureReason);
	}

	if (IsValid(Recipe))
	{
		payload->SetGuidField(FMounteaCraftingNotificationPayloadJson::RecipeGuid, Recipe->RecipeGuid, payload);
		payload->SetStringField(FMounteaCraftingNotificationPayloadJson::RecipeName, Recipe->GetName(), payload);
		payload->SetIntField(FMounteaCraftingNotificationPayloadJson::Quantity, Recipe->QuantityPerCreation, payload);
		const auto* output = Recipe->ResultItem.LoadSynchronous();

		if (IsValid(output))
		{
			payload->SetTextField(FMounteaCraftingNotificationPayloadJson::ItemName, output->DisplayName, payload);
			payload->SetStringField(FMounteaCraftingNotificationPayloadJson::CategoryId, output->ItemCategory, payload);
			payload->SetStringField(FMounteaCraftingNotificationPayloadJson::SubCategoryId, output->ItemSubCategory, payload);
			payload->SetStringField(FMounteaCraftingNotificationPayloadJson::Thumbnail, output->ItemThumbnail.ToSoftObjectPath().ToString(), payload);
			arguments.Add(FMounteaCraftingNotificationPayloadJson::ItemName.ToString(), output->DisplayName);
		}
	}

	return UMounteaInventoryNotificationsStatics::BuildNotificationData(type, payload, arguments);
}


#define MOUNTEA_BIND_CRAFTING_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedCraftingParticipantInterface* nativeInterface = Cast<IMounteaAdvancedCraftingParticipantInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().AddUnique(Binding); \
	return true

#define MOUNTEA_UNBIND_CRAFTING_DELEGATE(Target, Binding, HandleGetter) \
	if (!IsValid(Target) || !(Binding).IsBound()) \
		return false; \
	IMounteaAdvancedCraftingParticipantInterface* nativeInterface = Cast<IMounteaAdvancedCraftingParticipantInterface>(Target); \
	if (!nativeInterface) \
		return false; \
	nativeInterface->HandleGetter().Remove(Binding); \
	return true

bool UMounteaCraftingStatics::HasInventoryItemForRecipeSourceCached(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	UMounteaInventoryItemTemplate_Recipe* RecipeSource,
	TMap<UMounteaInventoryItemTemplate_Recipe*, bool>& RecipeSourcePresenceCache)
{
	if (!IsValid(RecipeSource))
		return false;

	if (const bool* cachedPresence = RecipeSourcePresenceCache.Find(RecipeSource))
		return *cachedPresence;

	const bool bHasRecipeItem = UMounteaInventoryStatics::FindItems(
		Inventory,
		FInventoryItemSearchParams(RecipeSource)).Num() > 0;

	RecipeSourcePresenceCache.Add(RecipeSource, bHasRecipeItem);
	return bHasRecipeItem;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::ApplyRecipeSourceGrantFilter(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	const TArray<UMounteaRecipeTemplate*>& SourceRecipes)
{
	TMap<UMounteaInventoryItemTemplate_Recipe*, bool> recipeSourcePresenceCache;
	
	TArray<UMounteaRecipeTemplate*> result;
	result.Reserve(SourceRecipes.Num());
	Algo::CopyIf(SourceRecipes, result,
		[&Inventory, &recipeSourcePresenceCache](const UMounteaRecipeTemplate* recipe) -> bool
		{
			if (!IsValid(recipe))
				return false;

			if (recipe->RecipeSource.IsNull())
				return true;

			UMounteaInventoryItemTemplate_Recipe* recipeSource = recipe->RecipeSource.LoadSynchronous();
			if (!IsValid(recipeSource))
			{
				// invalid RecipeSource asset is treated as unavailable source and filtered out.
				return false;
			}

			if (!recipeSource->bTemporaryGrant)
				return true;

			return HasInventoryItemForRecipeSourceCached(Inventory, recipeSource, recipeSourcePresenceCache);
		});

	return result;
}

int32 UMounteaCraftingStatics::GetIngredientQuantityCached(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	UMounteaInventoryItemTemplate* IngredientTemplate,
	TMap<UMounteaInventoryItemTemplate*, int32>& IngredientQuantityCache)
{
	if (!IsValid(IngredientTemplate))
		return 0;

	if (const int32* cachedQuantity = IngredientQuantityCache.Find(IngredientTemplate))
		return *cachedQuantity;

	if (!Inventory)
		return 0;

	const TArray<FMounteaInventoryItem> matchingItems =
		IMounteaAdvancedInventoryInterface::Execute_FindItems(
			Inventory.GetObject(),
			FInventoryItemSearchParams(IngredientTemplate));

	int64 totalQuantity = 0;
	for (const FMounteaInventoryItem& matchingItem : matchingItems)
		totalQuantity += matchingItem.Quantity;

	const int32 availableQuantity = static_cast<int32>(FMath::Clamp<int64>(totalQuantity, 0, MAX_int32));
	IngredientQuantityCache.Add(IngredientTemplate, availableQuantity);
	return availableQuantity;
}

bool UMounteaCraftingStatics::GetRecipeRequiredQuantities(
	const UMounteaRecipeTemplate* Recipe,
	TMap<UMounteaInventoryItemTemplate*, int32>& OutRequiredQuantities)
{
	OutRequiredQuantities.Reset();
	// Empty recipes cannot be crafted: they have no finite ingredient-based limit.
	if (!IsValid(Recipe) || Recipe->RecipeIngredients.IsEmpty())
		return false;

	for (const UMounteaRecipeIngredient* ingredient : Recipe->RecipeIngredients)
	{
		if (!IsValid(ingredient))
		{
			OutRequiredQuantities.Reset();
			return false;
		}
		UMounteaInventoryItemTemplate* ingredientTemplate = ingredient->IngredientSource.LoadSynchronous();
		if (!IsValid(ingredientTemplate) || ingredient->RequiredQuantity <= 0)
		{
			OutRequiredQuantities.Reset();
			return false;
		}

		int32& requiredQuantity = OutRequiredQuantities.FindOrAdd(ingredientTemplate);
		if (requiredQuantity > MAX_int32 - ingredient->RequiredQuantity)
		{
			OutRequiredQuantities.Reset();
			return false;
		}
		requiredQuantity += ingredient->RequiredQuantity;
	}
	return true;
}

int32 UMounteaCraftingStatics::GetRecipeCraftableCreations(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	const UMounteaRecipeTemplate* Recipe,
	TMap<UMounteaInventoryItemTemplate*, int32>& IngredientQuantityCache)
{
	TMap<UMounteaInventoryItemTemplate*, int32> requiredQuantities;
	if (!GetRecipeRequiredQuantities(Recipe, requiredQuantities))
		return 0;

	int32 craftableCreations = MAX_int32;
	for (const TPair<UMounteaInventoryItemTemplate*, int32>& requirement : requiredQuantities)
	{
		const int32 availableQuantity = GetIngredientQuantityCached(Inventory, requirement.Key, IngredientQuantityCache);
		craftableCreations = FMath::Min(craftableCreations, FMath::Max(0, availableQuantity) / requirement.Value);
	}
	return craftableCreations;
}

bool UMounteaCraftingStatics::IsRecipeSatisfiedByIngredients(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	const UMounteaRecipeTemplate* Recipe,
	TMap<UMounteaInventoryItemTemplate*, int32>& IngredientQuantityCache)
{
	return GetRecipeCraftableCreations(Inventory, Recipe, IngredientQuantityCache) > 0;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::ApplyIngredientAvailabilityFilter(
	const TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory,
	const TArray<UMounteaRecipeTemplate*>& SourceRecipes)
{
	TMap<UMounteaInventoryItemTemplate*, int32> ingredientQuantityCache;

	TArray<UMounteaRecipeTemplate*> result;
	result.Reserve(SourceRecipes.Num());
	Algo::CopyIf(SourceRecipes, result,
		[&Inventory, &ingredientQuantityCache](const UMounteaRecipeTemplate* recipe) -> bool
		{
			return IsRecipeSatisfiedByIngredients(Inventory, recipe, ingredientQuantityCache);
		});

	return result;
}

bool UMounteaCraftingStatics::IsRecipeInCategory(
	const UMounteaRecipeTemplate* Recipe,
	const FGameplayTag& CategoryTag)
{
	if (!IsValid(Recipe) || !CategoryTag.IsValid())
		return false;

	const UMounteaInventoryItemTemplate* resultItem = Recipe->ResultItem.LoadSynchronous();
	if (!IsValid(resultItem))
		return false;

	const UMounteaAdvancedInventorySettings* inventorySettings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!IsValid(inventorySettings))
		return false;

	const TMap<FString, FInventoryCategory>& allowedCategories = inventorySettings->GetAllowedCategories();
	const FInventoryCategory* allowedCategory = allowedCategories.Find(resultItem->ItemCategory);
	if (!allowedCategory)
		return false;

	return allowedCategory->CategoryData.CategoryTags.HasTag(CategoryTag);
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::ApplyCategoryFilter(
	const TArray<UMounteaRecipeTemplate*>& SourceRecipes,
	const FGameplayTag& CategoryTag)
{
	if (!CategoryTag.IsValid() || !IsAllowedInventoryCategoryTag(CategoryTag))
		return {};

	TArray<UMounteaRecipeTemplate*> result;
	result.Reserve(SourceRecipes.Num());
	Algo::CopyIf(SourceRecipes, result,
		[&CategoryTag](const UMounteaRecipeTemplate* recipe) -> bool
		{
			return IsRecipeInCategory(recipe, CategoryTag);
		});

	return result;
}

void UMounteaCraftingStatics::GetAllowedInventoryCategoryTags(TArray<FGameplayTag>& OutCategoryTags)
{
	OutCategoryTags.Empty();

	const UMounteaAdvancedInventorySettings* inventorySettings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!IsValid(inventorySettings))
		return;

	const TMap<FString, FInventoryCategory>& allowedCategories = inventorySettings->GetAllowedCategories();
	FGameplayTagContainer allowedCategoryTags;
	Algo::ForEach(allowedCategories,
		[&allowedCategoryTags](const TPair<FString, FInventoryCategory>& allowedCategory)
		{
			allowedCategoryTags.AppendTags(allowedCategory.Value.CategoryData.CategoryTags);
		});

	allowedCategoryTags.GetGameplayTagArray(OutCategoryTags);
	OutCategoryTags.RemoveAll([](const FGameplayTag& categoryTag)
	{
		return !categoryTag.IsValid();
	});

	OutCategoryTags.Sort([](const FGameplayTag& Left, const FGameplayTag& Right)
	{
		return Left.ToString() < Right.ToString();
	});
}

bool UMounteaCraftingStatics::IsAllowedInventoryCategoryTag(const FGameplayTag& CategoryTag)
{
	if (!CategoryTag.IsValid())
		return false;

	TArray<FGameplayTag> allowedCategoryTags;
	GetAllowedInventoryCategoryTags(allowedCategoryTags);

	return allowedCategoryTags.Contains(CategoryTag);
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::ApplyStationTypeFilter(
	const TArray<UMounteaRecipeTemplate*>& SourceRecipes,
	const FGameplayTag& StationType)
{
	TArray<UMounteaRecipeTemplate*> result;
	result.Reserve(SourceRecipes.Num());
	Algo::CopyIf(SourceRecipes, result,
		[&StationType](const UMounteaRecipeTemplate* recipe) -> bool
		{
			return IsValid(recipe)
				&& (!recipe->RequiredCraftingPlace.IsValid() || recipe->RequiredCraftingPlace == StationType);
		});

	return result;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::ApplyRecipeSourceFilter(
	const TArray<UMounteaRecipeTemplate*>& SourceRecipes,
	const UMounteaRecipeTemplate* RecipeSource)
{
	TArray<UMounteaRecipeTemplate*> result;
	result.Reserve(SourceRecipes.Num());
	Algo::CopyIf(SourceRecipes, result,
		[RecipeSource](const UMounteaRecipeTemplate* recipe) -> bool
		{
			return recipe == RecipeSource;
		});

	return result;
}

/**
 * CRAFTING PARTICIPANT
 */

bool UMounteaCraftingStatics::IsValidRecipeHandler(const UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedCraftingParticipantInterface>();
}

bool UMounteaCraftingStatics::BindOnCraftingStationChanged(UObject* Target, const FMounteaCraftingStationChangedBinding& Binding)
{
	auto* participant = IsValid(Target) ? Cast<IMounteaAdvancedCraftingParticipantInterface>(Target) : nullptr;
	auto* event = participant ? participant->GetOnCraftingStationChangedEventHandle() : nullptr;

	if (!event || !Binding.IsBound())
		return false;

	event->AddUnique(Binding);
	return true;
}

bool UMounteaCraftingStatics::UnbindOnCraftingStationChanged(UObject* Target, const FMounteaCraftingStationChangedBinding& Binding)
{
	auto* participant = IsValid(Target) ? Cast<IMounteaAdvancedCraftingParticipantInterface>(Target) : nullptr;
	auto* event = participant ? participant->GetOnCraftingStationChangedEventHandle() : nullptr;

	if (!event || !Binding.IsBound())
		return false;

	event->Remove(Binding);
	return true;
}

bool UMounteaCraftingStatics::BindToOnCraftingFinished(UObject* Target, const FMounteaCraftingFinishedBinding& Binding)
{
	MOUNTEA_BIND_CRAFTING_DELEGATE(Target, Binding, GetOnCraftingFinishedEventHandle);
}

bool UMounteaCraftingStatics::UnbindFromOnCraftingFinished(UObject* Target, const FMounteaCraftingFinishedBinding& Binding)
{
	MOUNTEA_UNBIND_CRAFTING_DELEGATE(Target, Binding, GetOnCraftingFinishedEventHandle);
}

bool UMounteaCraftingStatics::BindToOnRecipeLearned(UObject* Target, const FMounteaRecipeLearnedBinding& Binding)
{
	MOUNTEA_BIND_CRAFTING_DELEGATE(Target, Binding, GetOnRecipeLearnedEventHandle);
}

bool UMounteaCraftingStatics::UnbindFromOnRecipeLearned(UObject* Target, const FMounteaRecipeLearnedBinding& Binding)
{
	MOUNTEA_UNBIND_CRAFTING_DELEGATE(Target, Binding, GetOnRecipeLearnedEventHandle);
}

bool UMounteaCraftingStatics::BindToOnRecipeForgotten(UObject* Target, const FMounteaRecipeForgottenBinding& Binding)
{
	MOUNTEA_BIND_CRAFTING_DELEGATE(Target, Binding, GetOnRecipeForgottenEventHandle);
}

bool UMounteaCraftingStatics::UnbindFromOnRecipeForgotten(UObject* Target, const FMounteaRecipeForgottenBinding& Binding)
{
	MOUNTEA_UNBIND_CRAFTING_DELEGATE(Target, Binding, GetOnRecipeForgottenEventHandle);
}

bool UMounteaCraftingStatics::DoesHaveAnyRecipes(UObject* Target)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetKnownRecipes(Target).Num() > 0 : false;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetFilteredRecipes(UObject* Target, const FMounteaCraftingRecipeSearchFilter& SearchFilter)
{
	if (!IsValidRecipeHandler(Target))
		return {};

	const TArray<UMounteaRecipeTemplate*> knownRecipes = GetRecipes(Target, FGameplayTag::EmptyTag);
	if (knownRecipes.Num() == 0)
		return {};

	const TScriptInterface<IMounteaAdvancedInventoryInterface> parentInventory = GetParentInventory(Target);
	if (!parentInventory)
		return {};

	TArray<UMounteaRecipeTemplate*> filteredRecipes = ApplyRecipeSourceGrantFilter(parentInventory, knownRecipes);

	// Apply stacked filters in this order:
	// 1) ingredients
	// 2) category
	// 3) station type
	// 4) recipe source
	if (SearchFilter.bSearchByAvailableIngredients)
		filteredRecipes = ApplyIngredientAvailabilityFilter(parentInventory, filteredRecipes);

	if (SearchFilter.bSearchByCategory)
	{
		if (!SearchFilter.CategoryTag.IsValid())
			return {};

		filteredRecipes = ApplyCategoryFilter(filteredRecipes, SearchFilter.CategoryTag);
	}

	if (SearchFilter.bSearchByStationType)
	{
		if (!SearchFilter.StationType.IsValid())
			return {};
		
		filteredRecipes = ApplyStationTypeFilter(filteredRecipes, SearchFilter.StationType);
	}

	if (SearchFilter.bSearchByRecipeSource)
	{
		if (!IsValid(SearchFilter.RecipeSource))
			return {};
		
		filteredRecipes = ApplyRecipeSourceFilter(filteredRecipes, SearchFilter.RecipeSource);
	}

	return filteredRecipes;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetFilteredRecipesByCategory(UObject* Target, const FGameplayTag& CategoryTag)
{
	if (!CategoryTag.IsValid())
		return {};

	FMounteaCraftingRecipeSearchFilter searchFilter;
	searchFilter.bSearchByAvailableIngredients = true;
	searchFilter.bSearchByCategory = true;
	searchFilter.CategoryTag = CategoryTag;

	return GetFilteredRecipes(Target, searchFilter);
}

TArray<FInventoryCategory> UMounteaCraftingStatics::GetAllowedCategoriesWithCraftableItems(UObject* Target)
{
	if (!IsValidRecipeHandler(Target))
		return {};

	const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!IsValid(settings))
		return {};

	const TMap<FString, FInventoryCategory> allowedCategories = settings->GetAllowedCategories();
	if (allowedCategories.Num() == 0)
		return {};

	FMounteaCraftingRecipeSearchFilter searchFilter;
	searchFilter.bSearchByAvailableIngredients = true;

	const TArray<UMounteaRecipeTemplate*> craftableRecipes = GetFilteredRecipes(Target, searchFilter);
	if (craftableRecipes.Num() == 0)
		return {};

	TSet<FString> craftableCategoryIds;
	craftableCategoryIds.Reserve(FMath::Min(craftableRecipes.Num(), allowedCategories.Num()));

	for (const UMounteaRecipeTemplate* recipe : craftableRecipes)
	{
		if (!IsValid(recipe))
			continue;

		const UMounteaInventoryItemTemplate* resultItem = recipe->ResultItem.LoadSynchronous();
		if (!IsValid(resultItem))
			continue;

		const FString& itemCategory = resultItem->ItemCategory;
		if (craftableCategoryIds.Contains(itemCategory))
			continue;

		if (!allowedCategories.Contains(itemCategory))
			continue;

		craftableCategoryIds.Add(itemCategory);
		if (craftableCategoryIds.Num() == allowedCategories.Num())
			break;
	}

	if (craftableCategoryIds.IsEmpty())
		return {};

	TArray<FInventoryCategory> returnValue;
	returnValue.Reserve(allowedCategories.Num());

	Algo::TransformIf(
		allowedCategories,
		returnValue,
		[&craftableCategoryIds](const TPair<FString, FInventoryCategory>& category)
		{
			return craftableCategoryIds.Contains(category.Key);
		},
		[](const TPair<FString, FInventoryCategory>& category)
		{
			return category.Value;
		});

	return returnValue;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetKnownRecipes(UObject* Target)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetKnownRecipes(Target) : TArray<UMounteaRecipeTemplate*>();
}

UMounteaRecipeTemplate* UMounteaCraftingStatics::GetRecipe(UObject* Target, const FGuid& RecipeGuid)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetRecipe(Target, RecipeGuid) : nullptr;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetRecipes(UObject* Target, const FGameplayTag& CraftingStationType)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetRecipes(Target, CraftingStationType) : TArray<UMounteaRecipeTemplate*>();
}

bool UMounteaCraftingStatics::IsRecipeKnown(UObject* Target, UMounteaRecipeTemplate* RecipeTemplate)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_IsRecipeKnown(Target, RecipeTemplate) : false;
}

bool UMounteaCraftingStatics::LearnRecipe(UObject* Target, UMounteaRecipeTemplate* RecipeTemplate)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_LearnRecipe(Target, RecipeTemplate) : false;
}

bool UMounteaCraftingStatics::ForgetRecipe(UObject* Target, UMounteaRecipeTemplate* RecipeTemplate)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_ForgetRecipe(Target, RecipeTemplate) : false;
}

bool UMounteaCraftingStatics::IsCraftingPossible(UObject* Target, UMounteaRecipeTemplate* TemplateToCraft)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_IsCraftingPossible(Target, TemplateToCraft) : false;
}

int32 UMounteaCraftingStatics::GetMaximumCraftableUnits(UObject* CraftingParticipant, UMounteaRecipeTemplate* TemplateToCraft)
{
	if (!IsValidRecipeHandler(CraftingParticipant) || !IsValid(TemplateToCraft) || TemplateToCraft->QuantityPerCreation <= 0)
		return 0;

	const TScriptInterface<IMounteaAdvancedInventoryInterface> parentInventory = GetParentInventory(CraftingParticipant);
	if (!parentInventory)
		return 0;

	TMap<UMounteaInventoryItemTemplate*, int32> ingredientQuantityCache;
	const int32 maxCraftableCreations = GetRecipeCraftableCreations(parentInventory, TemplateToCraft, ingredientQuantityCache);

	return static_cast<int32>(FMath::Min<int64>(MAX_int32, static_cast<int64>(maxCraftableCreations) * TemplateToCraft->QuantityPerCreation));
}

TMap<UMounteaInventoryItemTemplate*, FIntPoint> UMounteaCraftingStatics::GetRecipeIngredientQuantities(UObject* CraftingParticipant, UMounteaRecipeTemplate* TemplateToCraft)
{
	TMap<UMounteaInventoryItemTemplate*, FIntPoint> result;
	TMap<UMounteaInventoryItemTemplate*, int32> requiredQuantities;
	if (!IsValidRecipeHandler(CraftingParticipant) || !GetRecipeRequiredQuantities(TemplateToCraft, requiredQuantities))
		return result;

	const TScriptInterface<IMounteaAdvancedInventoryInterface> parentInventory = GetParentInventory(CraftingParticipant);
	if (!parentInventory)
		return result;

	TMap<UMounteaInventoryItemTemplate*, int32> ingredientQuantityCache;
	for (const TPair<UMounteaInventoryItemTemplate*, int32>& requirement : requiredQuantities)
	{
		const int32 ownedQuantity = GetIngredientQuantityCached(parentInventory, requirement.Key, ingredientQuantityCache);
		result.Add(requirement.Key, FIntPoint(ownedQuantity, requirement.Value));
	}
	return result;
}

FMounteaCraftingResult UMounteaCraftingStatics::StartCrafting(UObject* Target, UMounteaRecipeTemplate* TemplateToCraft)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_StartCrafting(Target, TemplateToCraft) : FMounteaCraftingResult{};
}

TScriptInterface<IMounteaAdvancedInventoryInterface> UMounteaCraftingStatics::GetParentInventory(UObject* Target)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetParentInventory(Target) : TScriptInterface<IMounteaAdvancedInventoryInterface>();
}

bool UMounteaCraftingStatics::SetParentInventory(UObject* Target, const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_SetParentInventory(Target, NewParentInventory) : false;
}

bool UMounteaCraftingStatics::StartUsingCraftingStation(UObject* Target, const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& Station)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_StartUsingCraftingStation(Target, Station) : false;
}

bool UMounteaCraftingStatics::StopUsingCraftingStation(UObject* Target)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_StopUsingCraftingStation(Target) : false;
}

bool UMounteaCraftingStatics::IsUsingCraftingStation(UObject* Target)
{
	return IsValid(GetCraftingStation(Target).GetObject());
}

TScriptInterface<IMounteaAdvancedCraftingStationInterface> UMounteaCraftingStatics::GetCraftingStation(UObject* Target)
{
	return IsValidRecipeHandler(Target) ? IMounteaAdvancedCraftingParticipantInterface::Execute_GetCraftingStation(Target) : TScriptInterface<IMounteaAdvancedCraftingStationInterface>();
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetAllRecipeTemplates()
{
	const auto settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!IsValid(settings))
		return TArray<UMounteaRecipeTemplate*>();
	const auto craftingConfig = settings->AdvancedCraftingSettingsConfig.LoadSynchronous();
	if (!IsValid(craftingConfig))
		return TArray<UMounteaRecipeTemplate*>();
	const auto& allowedRecipes = craftingConfig->AllowedRecipes;

	TArray<UMounteaRecipeTemplate*> returnValue;
	returnValue.Reserve(allowedRecipes.Num());

	for(const auto& recipe : allowedRecipes)
	{
		returnValue.Add(recipe.LoadSynchronous());
	}

	return returnValue;
}

FMounteaCraftingResult UMounteaCraftingStatics::CraftItem(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Target, UMounteaRecipeTemplate* TemplateToCraft)
{
	FMounteaCraftingResult result;
	auto failure = [&result](const FText& Reason)
	{
		result.FailureReason = Reason;
		return result;
	};

	if (!Target || !IsValid(TemplateToCraft) || TemplateToCraft->QuantityPerCreation <= 0)
		return failure(NSLOCTEXT("MounteaCrafting", "InvalidRecipe", "The recipe or participant is unavailable."));
	if (!IMounteaAdvancedCraftingParticipantInterface::Execute_IsRecipeKnown(Target.GetObject(), TemplateToCraft))
		return failure(NSLOCTEXT("MounteaCrafting", "UnknownRecipe", "The recipe has not been learned."));

	const auto craftingStation = IMounteaAdvancedCraftingParticipantInterface::Execute_GetCraftingStation(Target.GetObject());
	if (TemplateToCraft->RequiredCraftingPlace.IsValid()
		&& (!IsValidCraftingPlace(craftingStation.GetObject())
			|| TemplateToCraft->RequiredCraftingPlace != GetCraftingPlaceType(craftingStation.GetObject())))
		return failure(NSLOCTEXT("MounteaCrafting", "WrongStation", "This recipe requires a different crafting station."));

	const TScriptInterface<IMounteaAdvancedInventoryInterface> inventory = GetParentInventory(Target.GetObject());
	if (!inventory)
		return failure(NSLOCTEXT("MounteaCrafting", "MissingInventory", "The crafting inventory is unavailable."));

	UMounteaInventoryItemTemplate* resultTemplate = TemplateToCraft->ResultItem.LoadSynchronous();
	TMap<UMounteaInventoryItemTemplate*, int32> requiredQuantities;
	if (!IsValid(resultTemplate) || !GetRecipeRequiredQuantities(TemplateToCraft, requiredQuantities))
		return failure(NSLOCTEXT("MounteaCrafting", "InvalidIngredients", "The recipe has an invalid output or ingredient."));

	TMap<UMounteaInventoryItemTemplate*, int32> ingredientQuantityCache;
	TMap<FGuid, int32> quantitiesToConsume;
	for (const TPair<UMounteaInventoryItemTemplate*, int32>& requirement : requiredQuantities)
	{
		if (GetIngredientQuantityCached(inventory, requirement.Key, ingredientQuantityCache) < requirement.Value)
			return failure(NSLOCTEXT("MounteaCrafting", "MissingIngredients", "There are too few ingredients."));

		// Plan the complete requirement across stacks before changing the inventory.
		int32 remainingQuantity = requirement.Value;
		const TArray<FMounteaInventoryItem> matchingItems = IMounteaAdvancedInventoryInterface::Execute_FindItems(
			inventory.GetObject(), FInventoryItemSearchParams(requirement.Key));
		for (const FMounteaInventoryItem& item : matchingItems)
		{
			const int32 quantityToConsume = FMath::Min(remainingQuantity, FMath::Max(0, item.Quantity));
			if (quantityToConsume > 0)
				quantitiesToConsume.Add(item.GetGuid(), quantityToConsume);
			remainingQuantity -= quantityToConsume;
			if (remainingQuantity == 0)
				break;
		}
		if (remainingQuantity > 0)
			return failure(NSLOCTEXT("MounteaCrafting", "MissingIngredients", "There are too few ingredients."));
	}

	if (!IMounteaAdvancedInventoryInterface::Execute_CanAddItemFromTemplate(inventory.GetObject(), resultTemplate, TemplateToCraft->QuantityPerCreation))
		return failure(NSLOCTEXT("MounteaCrafting", "OutputCapacity", "The inventory cannot accept the crafted item."));

	for (const TPair<FGuid, int32>& consumption : quantitiesToConsume)
	{
		if (!IMounteaAdvancedInventoryInterface::Execute_DecreaseItemQuantity(inventory.GetObject(), consumption.Key, consumption.Value))
			return failure(NSLOCTEXT("MounteaCrafting", "ConsumeFailure", "An ingredient could not be consumed."));
	}

	if (!IMounteaAdvancedInventoryInterface::Execute_AddItemFromTemplate(inventory.GetObject(), resultTemplate, TemplateToCraft->QuantityPerCreation, 1))
		return failure(NSLOCTEXT("MounteaCrafting", "OutputFailure", "The crafted item could not be added."));

	result.bCraftingSuccess = true;
	return result;
}

/**
 * CRAFTING PLACE
 */

bool UMounteaCraftingStatics::IsValidCraftingPlace(const UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaAdvancedCraftingStationInterface>();
}

FGameplayTag UMounteaCraftingStatics::GetCraftingPlaceType(UObject* Target)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_GetCraftingPlaceType(Target) : FGameplayTag();
}

bool UMounteaCraftingStatics::IsCraftingPlaceOccupied(UObject* Target)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_IsCraftingPlaceOccupied(Target) : false;
}

int32 UMounteaCraftingStatics::GetCraftingPlaceCapacity(UObject* Target)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_GetCraftingPlaceCapacity(Target) : INDEX_NONE;
}

bool UMounteaCraftingStatics::CanBeUsed(UObject* Target)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(Target) : false;
}

ECraftingStationState UMounteaCraftingStatics::GetCraftingStationState(UObject* Target)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_GetCraftingStationState(Target) : ECraftingStationState::EASS_Inactive;
}

bool UMounteaCraftingStatics::SetCraftingStationState(UObject* Target, const ECraftingStationState NewState)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_SetCraftingStationState(Target, NewState) : false;
}

bool UMounteaCraftingStatics::StartUsing(UObject* Target, const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_StartUsing(Target, Participant) : false;
}

bool UMounteaCraftingStatics::StopUsing(UObject* Target, const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant)
{
	return IsValidCraftingPlace(Target) ? IMounteaAdvancedCraftingStationInterface::Execute_StopUsing(Target, Participant) : false;
}

TArray<UMounteaRecipeTemplate*> UMounteaCraftingStatics::GetRecipesByCategory(UObject* Target, const FGameplayTag& CategoryTag)
{
	return GetFilteredRecipesByCategory(Target, CategoryTag);
}

TArray<FGuid> UMounteaCraftingStatics::GetRecipeGuids(const TArray<UMounteaRecipeTemplate*>& Recipes)
{
	TArray<FGuid> returnValue;
	returnValue.Reserve(Recipes.Num());

	Algo::TransformIf(
		Recipes,
		returnValue,
		[](const UMounteaRecipeTemplate* Recipe)
		{
			return IsValid(Recipe);
		},
		[](const UMounteaRecipeTemplate* Recipe)
		{
			return Recipe->RecipeGuid;
		});

	return returnValue;
}
