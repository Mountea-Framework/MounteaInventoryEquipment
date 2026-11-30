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
	
	/**
	 * Checks whether this station is active and has capacity for another participant.
	 *
	 * @return True if the station can accept a participant; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Can Be Used")
	bool CanBeUsed() const;
	virtual bool CanBeUsed_Implementation() const = 0;
	
	/**
	 * Registers a participant as using this crafting station when the station can accept it.
	 *
	 * @param Participant Crafting participant requesting use of the station.
	 * @return True if the participant was registered or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Start Using")
	bool StartUsing(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant);
	virtual bool StartUsing_Implementation(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant) = 0;
	
	/**
	 * Removes a participant from this crafting station's current users.
	 *
	 * @param Participant Crafting participant that should stop using the station.
	 * @return True if the participant was removed or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Stop Using")
	bool StopUsing(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant);
	virtual bool StopUsing_Implementation(const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>& Participant) = 0;
	
	/**
	 * Returns the station type used to match recipe crafting-place requirements.
	 *
	 * @return Gameplay tag identifying this crafting station's type.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Place Type")
	FGameplayTag GetCraftingPlaceType() const;
	virtual FGameplayTag GetCraftingPlaceType_Implementation() const = 0;
	
	/**
	 * Checks whether the station is in its occupied state.
	 *
	 * @return True if the station state is occupied; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Is Crafting Place Occupied")
	bool IsCraftingPlaceOccupied() const;
	virtual bool IsCraftingPlaceOccupied_Implementation() const = 0;
	
	/**
	 * Returns the maximum number of participants that can use this station concurrently.
	 *
	 * @return Configured participant capacity.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Place Capacity")
	int32 GetCraftingPlaceCapacity() const;
	virtual int32 GetCraftingPlaceCapacity_Implementation() const = 0;
	
	/**
	 * Returns the station's current runtime availability state.
	 *
	 * @return Current crafting station state.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Get Crafting Station State")
	ECraftingStationState GetCraftingStationState() const;
	virtual ECraftingStationState GetCraftingStationState_Implementation() const = 0;
	
	/**
	 * Requests a runtime state change subject to the station's transition rules.
	 *
	 * @param NewCraftingStationState State to apply to the crafting station.
	 * @return True if the state changed or a server request was submitted; otherwise false.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Crafting",
		DisplayName="Set Crafting Station State")
	bool SetCraftingStationState(const ECraftingStationState NewCraftingStationState);
	virtual bool SetCraftingStationState_Implementation(const ECraftingStationState NewCraftingStationState) = 0;
	
	
};
