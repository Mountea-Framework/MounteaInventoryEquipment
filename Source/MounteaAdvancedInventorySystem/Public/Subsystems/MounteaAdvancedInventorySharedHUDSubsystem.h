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
#include "Interfaces/UserInterface/MounteaAdvancedInventorySharedHUDInterface.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "MounteaAdvancedInventorySharedHUDSubsystem.generated.h"

class UMounteaAdvancedInventoryGlobalUIConfig;

/**
 * 
 */
UCLASS(ClassGroup=(Mountea),
	meta=(DisplayName="Mountea Inventory & Equipment Shared HUD Subsystem"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaAdvancedInventorySharedHUDSubsystem : public ULocalPlayerSubsystem, public IMounteaAdvancedInventorySharedHUDInterface
{
	GENERATED_BODY()
	
public:
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	virtual bool CreateWrapperWidget_Implementation() override;
	virtual UUserWidget* GetWrapperWidget_Implementation() const override
	{
		return SharedUserInterface;
	};
	virtual void RemoveWrapperWidget_Implementation() override;
	
	virtual UWidget* GetWrapperHeaderWidget_Implementation() const override;
	virtual void SetWrapperHeaderWidget_Implementation(UWidget* NewHeaderWidget) override;

	virtual UWidget* GetWrapperFooterWidget_Implementation() const override;
	virtual void SetWrapperFooterWidget_Implementation(UWidget* NewFooterWidget) override;

	virtual UWidget* GetNotificationContainer_Implementation() const override;
	virtual void SetNotificationContainer_Implementation(UWidget* NewNotificationContainer) override;
	virtual void CreateInventoryNotification_Implementation(const FInventoryNotificationData& NotificationData) override;
	virtual void RemoveInventoryNotifications_Implementation() override;
	
	virtual void ExecuteWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload) override;
	
	virtual FGameplayTagContainer GetWidgetStates_Implementation() const override
	{
		return WidgetStatesContainer;
	};
	virtual void SetWidgetStates_Implementation(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTagContainer& NewStates) override;
	virtual bool AddWidgetStateTag_Implementation(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag) override;
	virtual bool RemoveWidgetStateTag_Implementation(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag) override;
	virtual bool HasWidgetStateTag_Implementation(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag, bool bExactMatch) const override;
	virtual void ClearWidgetStateTags_Implementation() override;
	virtual bool AppendWidgetStateTags_Implementation(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTagContainer& TagsToAppend) override;

	virtual bool HasActiveWidgetState() const override
	{
		return this->bHasActiveWidgetState;
	}

	virtual FOnActiveWidgetStateChanged& GetOnActiveWidgetStateChangedHandle() override
	{
		return this->OnActiveWidgetStateChanged;
	}
	
protected:
	
	/**
	 * This container defines what states the Manager has.
	 * Imagine this as a flag container, where each "major" widget adds its flag as long as it exists.
	 * This container defines whether Wrapper is empty or not.
	 */
	UPROPERTY(BlueprintReadOnly, Category="HUD",
		meta=(Categories="Mountea_Inventory.WidgetState,State"))
	FGameplayTagContainer WidgetStatesContainer;

	/**
	 * Widget used as the target container for inventory notification widgets.
	 * Stores the HUD element that receives newly created notifications and manages their presentation through the notification container interface.
	 */
	UPROPERTY(BlueprintReadOnly, Category="HUD")
	TObjectPtr<UWidget> NotificationContainerWidget;

	/**
	 * Shared root user interface widget created and managed by this HUD subsystem.
	 * Stores the active wrapper widget instance used as the central HUD container for inventory and equipment UI elements.
	 * This widget is created from the configured wrapper class, initialized through the wrapper interface, and returned by the subsystem as the current wrapper widget.
	 */
	UPROPERTY(BlueprintReadOnly, Category="HUD")
	TObjectPtr<UUserWidget> SharedUserInterface;
	
	UPROPERTY(BlueprintReadOnly, Category="HUD")
	TObjectPtr<UWidget> FooterWidget;

	UPROPERTY(BlueprintReadOnly, Category="HUD")
	TObjectPtr<UWidget> HeaderWidget;

	/**
	 * Global UI configuration used by the shared HUD subsystem.
	 * Stores the resolved inventory UI configuration that provides the wrapper widget class and related HUD setup data.
	 * Resolved during wrapper creation or when the first widget state is registered.
	 */
	UPROPERTY(BlueprintReadOnly, Category="HUD")
	TObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig> UIConfig;

private:

	/** Re-evaluates the interactive state once after each change to the tracked tags. */
	void OnWidgetStateChanged();

	bool bHasActiveWidgetState = false;

	UPROPERTY(Transient)
	FOnActiveWidgetStateChanged OnActiveWidgetStateChanged;
};
