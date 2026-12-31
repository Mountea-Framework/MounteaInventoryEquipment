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
#include "Components/ActorComponent.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"
#include "MounteaCraftingParticipantComponent.generated.h"

class IMounteaAdvancedCraftingStationInterface;
struct FMounteaCraftingResult;
class IMounteaAdvancedInventoryInterface;

/**
 * UMounteaCraftingParticipantComponent represents an actor capable of interacting with crafting stations.
 * It manages known recipes, crafting actions, and the currently-used station reference,
 * replicated with server authority and client notification RPCs.
 *
 * @see IMounteaAdvancedCraftingParticipantInterface
 * @see UMounteaCraftingStationComponent
 */
UCLASS(ClassGroup=(Mountea), Blueprintable,
	AutoExpandCategories=("Mountea","Crafting","Mountea|Crafting"),
	AutoCollapseCategories=("Variable,Sockets,Tags,Component Tick,Component Replication,Activation,Events,Replication,Asset User Data,Navigation"),
	HideCategories=("Cooking","Collision"),
	meta=(BlueprintSpawnableComponent, DisplayName="Mountea Crafting Participant Component"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaCraftingParticipantComponent : public UActorComponent, public IMounteaAdvancedCraftingParticipantInterface
{
	GENERATED_BODY()

public:
	UMounteaCraftingParticipantComponent();

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnComponentDestroyed(bool DestroyingHierarchy) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
protected:
	void InitializeInventoryAndEquipment();

	UFUNCTION()
	void OnRep_KnownRecipes();

	/** Applies a replicated station reference through the shared station change path. */
	UFUNCTION()
	void OnRep_CraftingStation();

	void NotifyCraftingStationChanged();

	/** Clears the station session when its owning actor is destroyed.
	 * @param DestroyedActor Actor owning the currently tracked station.
	 */
	UFUNCTION()
	void OnCraftingStationDestroyed(AActor* DestroyedActor);

	TWeakObjectPtr<UObject> LastNotifiedCraftingStation;
	TWeakObjectPtr<AActor> TrackedCraftingStationOwner;

public:

	virtual TArray<UMounteaRecipeTemplate*> GetKnownRecipes_Implementation() const override;
	virtual TArray<UMounteaRecipeTemplate*> GetRecipes_Implementation(const FGameplayTag& CraftingStationType) const override;
	virtual UMounteaRecipeTemplate* GetRecipe_Implementation(const FGuid& RecipeGuid) const override;
	virtual bool IsRecipeKnown_Implementation(UMounteaRecipeTemplate* RecipeTemplate) const override;
	virtual bool LearnRecipe_Implementation(UMounteaRecipeTemplate* RecipeTemplate) override;
	virtual bool ForgetRecipe_Implementation(UMounteaRecipeTemplate* RecipeTemplate) override;
	virtual bool IsCraftingPossible_Implementation(UMounteaRecipeTemplate* TemplateToCraft) const override;
	virtual FMounteaCraftingResult StartCrafting_Implementation(UMounteaRecipeTemplate* TemplateToCraft) override;
	virtual void StopCrafting_Implementation() override;
	virtual TScriptInterface<IMounteaAdvancedInventoryInterface> GetParentInventory_Implementation() const override
	{
		return RelatedInventory;
	}
	virtual bool SetParentInventory_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& NewParentInventory) override;

	virtual FMounteaCraftingStationChanged* GetOnCraftingStationChangedEventHandle() override
	{
		return &OnCraftingStationChanged;
	}

	virtual FOnCraftingFinished& GetOnCraftingFinishedEventHandle() override
	{
		return OnCraftingFinished;
	}
	virtual FOnRecipeLearned& GetOnRecipeLearnedEventHandle() override
	{
		return OnRecipeLearned;
	}
	virtual FOnRecipeForgotten& GetOnRecipeForgottenEventHandle() override
	{
		return OnRecipeForgotten;
	}
	virtual bool StartUsingCraftingStation_Implementation(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& Station) override;
	virtual bool StopUsingCraftingStation_Implementation() override;
	virtual TScriptInterface<IMounteaAdvancedCraftingStationInterface> GetCraftingStation_Implementation() const override
	{
		return CraftingStation;
	}

protected:
	static TArray<UMounteaRecipeTemplate*> ResolveKnownRecipeTemplates(const TArray<FGuid>& KnownRecipeGuids);

public:

	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FMounteaCraftingStationChanged OnCraftingStationChanged;

	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FOnCraftingFinished OnCraftingFinished;

	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FOnRecipeLearned OnRecipeLearned;

	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FOnRecipeForgotten OnRecipeForgotten;
	
	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FMounteaCraftingStarted OnCraftingStarted;
	
	UPROPERTY(BlueprintAssignable, Category="Crafting")
	FMounteaCraftingStopped OnCraftingStopped;

	UPROPERTY(SaveGame, ReplicatedUsing=OnRep_KnownRecipes, VisibleAnywhere, BlueprintReadOnly, Category="Crafting",
		meta=(NoResetToDefault))
	TArray<FGuid> KnownRecipes;

	/**
	 * Cached inventory interface found on the owning actor.
	 *
	 * This is initialized during BeginPlay and used as the target inventory when loading
	 * items from the configured loadout.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Configuration",
		meta=(NoResetToDefault),
		meta=(DisplayThumbnail=false))
	TScriptInterface<IMounteaAdvancedInventoryInterface> RelatedInventory;

	UPROPERTY(ReplicatedUsing=OnRep_CraftingStation, VisibleAnywhere, BlueprintReadOnly, Category="Configuration",
		meta=(NoResetToDefault),
		meta=(DisplayThumbnail=false))
	TScriptInterface<IMounteaAdvancedCraftingStationInterface> CraftingStation;

protected:

	UFUNCTION(Server, Reliable)
	void Server_LearnRecipe(UMounteaRecipeTemplate* RecipeTemplate);

	UFUNCTION(Server, Reliable)
	void Server_ForgetRecipe(UMounteaRecipeTemplate* RecipeTemplate);

	UFUNCTION(Server, Reliable)
	void Server_StartCrafting(UMounteaRecipeTemplate* TemplateToCraft);
	
	UFUNCTION(Server, Reliable)
	void Server_StopCrafting();

	UFUNCTION(Server, Reliable)
	void Server_StartUsingCraftingStation(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& Station);

	UFUNCTION(Server, Reliable)
	void Server_StopUsingCraftingStation();

	UFUNCTION(Client, Unreliable)
	void PostRecipeLearned_Client(UMounteaRecipeTemplate* RecipeTemplate);

	UFUNCTION(Client, Unreliable)
	void PostRecipeForgotten_Client(UMounteaRecipeTemplate* RecipeTemplate);

	/**
	 * Delivers the finished crafting result and its notification to the owning player.
	 * @param Result Authoritative crafting outcome.
	 * @param Recipe Recipe associated with the attempt, if available.
	 */
	UFUNCTION(Client, Unreliable)
	void PostCraftingFinished_Client(const FMounteaCraftingResult& Result, UMounteaRecipeTemplate* Recipe);
	
	UFUNCTION(Client, Unreliable)
	void PostCraftingStarted_Client(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& OptionalCraftingStation);
	
	UFUNCTION(Client, Unreliable)
	void PostCraftingStopped_Client(const TScriptInterface<IMounteaAdvancedCraftingStationInterface>& OptionalCraftingStation);
};
