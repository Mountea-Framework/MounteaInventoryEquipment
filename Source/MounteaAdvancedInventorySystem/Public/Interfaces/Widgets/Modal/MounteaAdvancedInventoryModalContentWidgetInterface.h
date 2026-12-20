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

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MounteaAdvancedInventoryModalContentWidgetInterface.generated.h"

class UMounteaJsonObject;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnModalContentConfirmed, UObject*, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnModalContentCancelled);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaModalContentConfirmedBinding, UObject*, Payload);
DECLARE_DYNAMIC_DELEGATE(FMounteaModalContentCancelledBinding);

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryModalContentWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 *
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryModalContentWidgetInterface
{
	GENERATED_BODY()

public:

	/** Returns the modal host that currently owns this content.
	 * @return Owning modal window, or nullptr when the content has been released.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal|Content",
		DisplayName="Get Modal Host")
	UUserWidget* GetModalHost() const;
	virtual UUserWidget* GetModalHost_Implementation() const = 0;

	/** Records ownership independently of a mounted or rendered widget tree.
	 * @param Host Modal window owning this content, or nullptr when released.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal|Content",
		DisplayName="Set Modal Host")
	void SetModalHost(UUserWidget* Host);
	virtual void SetModalHost_Implementation(UUserWidget* Host) = 0;

	/**
	 * Initializes the modal content from the data supplied by the caller opening the window.
	 *
	 * @param InPayload JSON object containing the values this content widget expects.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal|Content",
		DisplayName="Construct Modal Content")
	void ConstructModalContent(UMounteaJsonObject* InPayload);
	virtual void ConstructModalContent_Implementation(UMounteaJsonObject* InPayload) = 0;
	
	/**
	 * Starts the modal content's expiration timer. The base widget signals cancellation when the timer elapses.
	 *
	 * @param WidgetLifetime Delay in seconds before the content expires.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Start Expiration")
	void StartExpiration(const float WidgetLifetime);
	virtual void StartExpiration_Implementation(const float WidgetLifetime) = 0;

	virtual FOnModalContentConfirmed& GetOnModalContentConfirmedHandle() = 0;
	virtual FOnModalContentCancelled& GetOnModalContentCancelledHandle() = 0;
};
