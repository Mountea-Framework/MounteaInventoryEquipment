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
#include "UObject/Interface.h"
#include "MounteaAdvancedCraftingStationInterface.generated.h"

class IMounteaAdvancedCraftingParticipantInterface;
enum class ECraftingStationState : uint8;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedCraftingStationInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedCraftingStationInterface
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Can Be Used")
	bool CanBeUsed() const;
	virtual bool CanBeUsed_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Start Using")
	bool StartUsing(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant);
	virtual bool StartUsing_Implementation(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant) = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Stop Using")
	bool StopUsing(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant);
	virtual bool StopUsing_Implementation(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant) = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Place Type")
	FGameplayTag GetCraftingPlaceType() const;
	virtual FGameplayTag GetCraftingPlaceType_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Is Crafting Place Occupied")
	bool IsCraftingPlaceOccupied() const;
	virtual bool IsCraftingPlaceOccupied_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Place Capacity")
	int32 GetCraftingPlaceCapacity() const;
	virtual int32 GetCraftingPlaceCapacity_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Station State")
	ECraftingStationState GetCraftingStationState() const;
	virtual ECraftingStationState GetCraftingStationState_Implementation() const = 0;
	
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Set Crafting Station State")
	bool SetCraftingStationState(const ECraftingStationState NewCraftingStationState);
	virtual bool SetCraftingStationState_Implementation(const ECraftingStationState NewCraftingStationState) = 0;
	
	
};
