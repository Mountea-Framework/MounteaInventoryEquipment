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

#include "Components/MounteaCraftingParticipantComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Decorations/MounteaCraftingAction.h"
#include "Decorations/MounteaInventoryItemAction.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "MounteaActionContextTestTypes.generated.h"

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextInventoryProbe : public UMounteaInventoryComponent
{
	GENERATED_BODY()

public:
	FGameplayTagContainer ItemTags;

	virtual FMounteaInventoryItem FindItem_Implementation(const FInventoryItemSearchParams& SearchParams) const override
	{
		auto item = Super::FindItem_Implementation(SearchParams);
		item.SetCustomData(ItemTags);
		return item;
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextParticipantProbe : public UMounteaCraftingParticipantComponent
{
	GENERATED_BODY()

public:
	UMounteaRecipeTemplate* KnownRecipe = nullptr;
	bool CraftingPossible = true;

	virtual bool IsCraftingPossible_Implementation(UMounteaRecipeTemplate* TemplateToCraft) const override
	{
		return CraftingPossible && TemplateToCraft == KnownRecipe;
	}

	virtual UMounteaRecipeTemplate* GetRecipe_Implementation(const FGuid& RecipeGuid) const override
	{
		return KnownRecipe && KnownRecipe->RecipeGuid == RecipeGuid ? KnownRecipe : nullptr;
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextItemProbe : public UMounteaInventoryItemAction
{
	GENERATED_BODY()

public:
	const UMounteaJsonObject* GetPayload() const { return ContextPayload; }
	bool AllowAction = true;
	void SetBlockingTags(const FGameplayTagContainer& Tags) { ItemActionBlockingTags = Tags; }
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override
	{
		return AllowAction && Super::IsAllowed_Implementation(Payload);
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextRecipeProbe : public UMounteaCraftingAction
{
	GENERATED_BODY()

public:
	const UMounteaJsonObject* GetPayload() const { return ContextPayload; }
	bool AllowAction = true;
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override
	{
		return AllowAction && Super::IsAllowed_Implementation(Payload);
	}
};
