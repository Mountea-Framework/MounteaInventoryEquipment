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
	void SetBlockingTags(const FGameplayTagContainer& Tags)
	{
		ItemActionBlockingTags = Tags;
	}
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
	TArray<UObject*> Actions;
	TArray<UObject*> Providers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMounteaJsonObject>> Messages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMounteaJsonObject>> Subjects;

	TArray<FGuid> ItemGuids;
	TArray<FGuid> RecipeGuids;
	TArray<UObject*> InventoryOwners;
	TArray<UObject*> CraftingParticipants;
	TArray<UObject*> RecipeTemplates;
	bool AllPayloadsAreJson = true;
	bool AllContextsValid = true;

	void ResetCommands()
	{
		Commands.Reset();
		Actions.Reset();
		Providers.Reset();
		Messages.Reset();
		Subjects.Reset();
		ItemGuids.Reset();
		RecipeGuids.Reset();
		InventoryOwners.Reset();
		CraftingParticipants.Reset();
		RecipeTemplates.Reset();
		AllPayloadsAreJson = true;
		AllContextsValid = true;
	}

	virtual void ProcessInventoryWidgetCommand_Implementation(const FString& Value, UObject* OptionalPayload = nullptr) override
	{
		Commands.Add(Value);
		auto* message = Cast<UMounteaJsonObject>(OptionalPayload);
		UMounteaJsonObject* subject = nullptr;
		UObject* provider = nullptr;
		UObject* action = nullptr;
		const bool isJson = IsValid(message) && message->IsJsonObjectValid();
		const bool hasContext = isJson &&
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(message, TEXT("actionContext"), provider) &&
			IsValid(provider) && message->GetObjectField(TEXT("subject"), subject) &&
			IsValid(subject) && subject->IsJsonObjectValid();

		if (isJson)
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(message, TEXT("action"), action);

		Messages.Add(message);
		Actions.Add(action);
		Providers.Add(provider);
		Subjects.Add(subject);
		AllPayloadsAreJson &= isJson;
		AllContextsValid &= hasContext;
		FGuid itemGuid;
		FGuid recipeGuid;
		UObject* inventory = nullptr;
		UObject* participant = nullptr;
		UObject* recipeTemplate = nullptr;

		if (IsValid(subject))
		{
			subject->GetGuidField(TEXT("itemGuid"), itemGuid);
			subject->GetGuidField(TEXT("recipeGuid"), recipeGuid);
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(subject, TEXT("owningInventory"), inventory);
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(subject, TEXT("craftingParticipant"), participant);
			UMounteaAdvancedInventoryJsonStatics::GetObjectJsonField(subject, TEXT("recipeTemplate"), recipeTemplate);
		}

		ItemGuids.Add(itemGuid);
		RecipeGuids.Add(recipeGuid);
		InventoryOwners.Add(inventory);
		CraftingParticipants.Add(participant);
		RecipeTemplates.Add(recipeTemplate);
	}
};
