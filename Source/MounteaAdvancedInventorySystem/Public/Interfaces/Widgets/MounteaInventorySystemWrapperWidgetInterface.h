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
#include "MounteaInventorySystemWrapperWidgetInterface.generated.h"

struct FGameplayTagContainer;
struct FGameplayTag;
class IMounteaAdvancedInventoryInterface;
class IMounteaAdvancedInventorySharedHUDInterface;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaInventorySystemWrapperWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaInventorySystemWrapperWidgetInterface manages main inventory system wrapper widget.
 * System base interfaces handle initialization, visibility management, and inventory source assignment
 * for top-level inventory UI wrappers and container widgets.
 *
 * @see [System Base Widgets](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/UserInterface)
 * @see IMounteaAdvancedInventoryUIManagerInterface
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaInventorySystemWrapperWidgetInterface
{
	GENERATED_BODY()

public:
	
	/**
	 * Initializes the root widget that hosts inventory screens for the shared HUD.
	 *
	 * @param Parent Shared HUD that owns and manages this wrapper.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		DisplayName="Initialize Wrapper Widget")
	void InitializeWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Parent);
	virtual void InitializeWrapperWidget_Implementation(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Parent) = 0;

	/**
	 * Removes the Wrapper UI from the viewport and cleans up resources.
	 * This will destroy all child UI elements inside the Main Wrapper!
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		DisplayName="Remove Wrapper Widget")
	void RemoveWrapperWidget();
	virtual void RemoveWrapperWidget_Implementation() = 0;

	/**
	 * Adds new modal widget to global UI wrapper.
	 * @param ModalWindow Modal window to display.
	 * @return True if modal window is valid and modal can be displayed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		DisplayName="Add Modal Window")
	bool AddModalWindow(UUserWidget* ModalWindow);
	virtual bool AddModalWindow_Implementation(UUserWidget* ModalWindow) = 0;

	/**
	 * Clears currently displayed modal window.
	 * @return False if no window is present to be cleared OR something goes wrong.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		DisplayName="Cleanup Modal Window")
	bool CleanupModalWindow();
	virtual bool CleanupModalWindow_Implementation() = 0;
};
