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
#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Statics/MounteaItemActionContextStatics.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Helpers/MounteaJsonObject.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Decorations/MounteaItemActionCommand.h"
#include "Widgets/MounteaAdvancedInventoryBaseWidget.h"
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
class UMounteaActionContextItemProbe : public UMounteaInventoryScriptableAction
{
	GENERATED_BODY()

public:
	const UMounteaJsonObject* GetPayload() const { return ContextPayload; }
	bool AllowAction = true;
	void SetBlockingTags(const FGameplayTagContainer& Tags) { ItemActionBlockingTags = Tags; }
	virtual bool InitializeInventoryAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		return this->IsAllowed(Payload);
	}
	virtual bool ExecuteInventoryAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		return this->IsAllowed(Payload);
	}
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override
	{
		TScriptInterface<IMounteaAdvancedInventoryInterface> inventory;
		FMounteaInventoryItem item;
		return AllowAction && Super::IsAllowed_Implementation(Payload) &&
			UMounteaItemActionContextStatics::ResolveItemFromPayload(Payload, inventory, item);
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextRecipeProbe : public UMounteaInventoryScriptableAction
{
	GENERATED_BODY()

public:
	const UMounteaJsonObject* GetPayload() const { return ContextPayload; }
	bool AllowAction = true;
	virtual bool IsAllowed_Implementation(const UMounteaJsonObject* Payload) const override
	{
		UObject* participant = nullptr;
		UObject* recipeObject = nullptr;

		if (!AllowAction || !Super::IsAllowed_Implementation(Payload) ||
			!UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(const_cast<UMounteaJsonObject*>(Payload), TEXT("craftingParticipant"), participant) ||
			!UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(const_cast<UMounteaJsonObject*>(Payload), TEXT("recipeTemplate"), recipeObject))
			return false;

		auto* recipe = Cast<UMounteaRecipeTemplate>(recipeObject);
		return IsValid(participant) && participant->Implements<UMounteaAdvancedCraftingParticipantInterface>() &&
			IsValid(recipe) && IMounteaAdvancedCraftingParticipantInterface::Execute_IsCraftingPossible(participant, recipe);
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextCommandProbe : public UMounteaItemActionCommand
{
	GENERATED_BODY()

public:
	UMounteaActionContextCommandProbe() { Command = FName(TEXT("CustomPresentation")); }
	void SetCommand(FName Value) { Command = Value; }
};

UCLASS(Transient, NotBlueprintable)
class UMounteaActionContextWidgetProbe : public UMounteaAdvancedInventoryBaseWidget
{
	GENERATED_BODY()

public:
	TArray<FString> Commands;
	TArray<UMounteaInventoryScriptableAction*> Actions;
	TArray<UObject*> Providers;
	TArray<const UMounteaJsonObject*> Subjects;
	TArray<FGuid> ItemGuids;
	TArray<FGuid> RecipeGuids;
	TArray<UObject*> InventoryOwners;
	bool AllInvocationsExecuting = true;

	void ResetCommands()
	{
		Commands.Reset();
		Actions.Reset();
		Providers.Reset();
		Subjects.Reset();
		ItemGuids.Reset();
		RecipeGuids.Reset();
		InventoryOwners.Reset();
		AllInvocationsExecuting = true;
	}

	virtual void ProcessInventoryWidgetCommand_Implementation(const FString& Value, UObject* OptionalPayload = nullptr) override
	{
		Commands.Add(Value);
		auto* action = Cast<UMounteaInventoryScriptableAction>(OptionalPayload);
		Actions.Add(action);
		Providers.Add(IsValid(action) ? action->GetOuter() : nullptr);
		const auto* subject = IsValid(action) ? action->GetInvocationSubject() : nullptr;
		Subjects.Add(subject);
		AllInvocationsExecuting &= IsValid(action) && action->IsExecutingInvocation();
		FGuid itemGuid;
		FGuid recipeGuid;
		UObject* inventory = nullptr;

		if (IsValid(subject))
		{
			subject->GetGuidField(TEXT("itemGuid"), itemGuid);
			subject->GetGuidField(TEXT("recipeGuid"), recipeGuid);
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(const_cast<UMounteaJsonObject*>(subject), TEXT("owningInventory"), inventory);
		}

		ItemGuids.Add(itemGuid);
		RecipeGuids.Add(recipeGuid);
		InventoryOwners.Add(inventory);
	}
};
