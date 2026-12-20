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
#include "MounteaAdvancedInventoryModalWidgetInterface.generated.h"

class UUserWidget;
class UMounteaJsonObject;

enum class EMounteaModalLifecycle : uint8
{
	Uninitialized,
	Active,
	Resolving,
	Closed
};

enum class EResolution : uint8
{
	ConfirmAndClose,
	CancelAndClose,
	OwnerRemoval
};

enum class EResponseSource : uint8
{
	Content,
	WindowEvent
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnModalContentAddedToModalWindow, UUserWidget*, ModalContentWidget, UMounteaJsonObject*, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnModalConfirmed, UObject*, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnModalCancelled);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FMounteaModalContentAddedToModalWindowBinding, UUserWidget*, ModalContentWidget, UMounteaJsonObject*, Payload);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaModalConfirmedBinding, UObject*, Payload);
DECLARE_DYNAMIC_DELEGATE(FMounteaModalCancelledBinding);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChildModalWindowChanged, UUserWidget*, ChildModalWindow);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaChildModalWindowBinding, UUserWidget*, ChildModalWindow);

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryModalWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryModalWidgetInterface
{
	GENERATED_BODY()

public:

	/** Creates configured child content and a child window owned by this host.
	 * @param ModalType Configured content type used to create the child.
	 * @param Payload Request supplied to the child window and its content.
	 * @return Attached child window, or nullptr when creation or attachment fails.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Open Child Modal Window")
	UUserWidget* OpenChildModalWindow(const FString& ModalType, UMounteaJsonObject* Payload);
	virtual UUserWidget* OpenChildModalWindow_Implementation(const FString& ModalType, UMounteaJsonObject* Payload) = 0;

	/** Captures a modal request once, retaining its original identity and initiator.
	 * @param Message Original request object, including non-JSON objects or nullptr.
	 * @param InitiatorFallback Initiator to retain when no JSON initiator is supplied.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Initialize Modal Request")
	void InitializeModalRequest(UObject* Message, UObject* InitiatorFallback);
	virtual void InitializeModalRequest_Implementation(UObject* Message, UObject* InitiatorFallback) = 0;

	/** Returns the original request retained by this modal.
	 * @return Original request object, or nullptr when no request exists.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Get Modal Message")
	UObject* GetModalMessage() const;
	virtual UObject* GetModalMessage_Implementation() const = 0;

	/** Returns the initiator retained independently of an optional queued action.
	 * @return Captured request initiator, or nullptr when none exists.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Get Modal Initiator")
	UObject* GetModalInitiator() const;
	virtual UObject* GetModalInitiator_Implementation() const = 0;

	/** Assigns the wrapper responsible for root-modal cleanup.
	 * @param Owner Wrapper that owns this root modal, or nullptr when ownership is cleared.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Set Modal Owner")
	void SetModalOwner(UObject* Owner);
	virtual void SetModalOwner_Implementation(UObject* Owner) = 0;

	/** Returns the wrapper responsible for root-modal cleanup.
	 * @return Owning wrapper, or nullptr for an unmounted or child modal.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Get Modal Owner")
	UObject* GetModalOwner() const;
	virtual UObject* GetModalOwner_Implementation() const = 0;

	/** Cancels this modal once and closes all descendants before closing the window.
	 * @return True when the active modal accepted cancellation.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Cancel Modal Window")
	bool CancelModalWindow();
	virtual bool CancelModalWindow_Implementation() = 0;

	/** Checks whether this modal can accept content input or a new child.
	 * @return True while the initialized modal has not started resolving.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Is Modal Active")
	bool IsModalActive() const;
	virtual bool IsModalActive_Implementation() const = 0;

	/** Updates a child modal ownership link without mounting presentation widgets.
	 * @param ParentModalWindow Parent host owning this child, or nullptr when released.
	 * @return True when the parent link was accepted.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Set Parent Modal Window")
	bool SetParentModalWindow(UUserWidget* ParentModalWindow);
	virtual bool SetParentModalWindow_Implementation(UUserWidget* ParentModalWindow) = 0;

	/** Releases the matching resolved child, restores parent content and emits child removal.
	 * @param ChildModalWindow Child that completed its response and should be released.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Release Child Modal Window")
	void ReleaseChildModalWindow(UUserWidget* ChildModalWindow);
	virtual void ReleaseChildModalWindow_Implementation(UUserWidget* ChildModalWindow) = 0;

	/** Returns this host's direct child window.
	 * @return Direct child modal window, or nullptr when no child is mounted.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Get Child Modal Window")
	UUserWidget* GetChildModalWindow() const;
	virtual UUserWidget* GetChildModalWindow_Implementation() const = 0;

	/** Returns the modal host that owns this child.
	 * @return Parent modal window, or nullptr for a root window.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Get Parent Modal Window")
	UUserWidget* GetParentModalWindow() const;
	virtual UUserWidget* GetParentModalWindow_Implementation() const = 0;

	/** Checks whether this host currently owns a direct child window.
	 * @return True when a direct child modal is mounted.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Has Child Modal Window")
	bool HasChildModalWindow() const;
	virtual bool HasChildModalWindow_Implementation() const = 0;

	/** Mounts one child modal and suspends the parent's content until the child closes.
	 * @param ChildModalWindow Unmounted modal window to attach.
	 * @return True when the child was attached successfully.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Add Child Modal Window")
	bool AddChildModalWindow(UUserWidget* ChildModalWindow);
	virtual bool AddChildModalWindow_Implementation(UUserWidget* ChildModalWindow) = 0;

	/** Cancels and removes this host's direct child and all of its descendants.
	 * @return True when a child was present and its removal was requested.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Remove Child Modal Window")
	bool RemoveChildModalWindow();
	virtual bool RemoveChildModalWindow_Implementation() = 0;

	/**
	 * Sets the active content widget for the modal window so the window can handle its confirmation and cancellation events.
	 *
	 * @param ModalContentWidget Content widget to host in the window.
	 * @param Payload JSON data supplied with this content.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Add Modal Content To Modal Window")
	void AddModalContentToModalWindow(UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload);
	virtual void AddModalContentToModalWindow_Implementation(UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload) = 0;

	/**
	 * Handles confirmation from the active modal content.
	 *
	 * @param Payload Result object supplied by the content widget when it was confirmed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Modal Content Confirmed")
	void ModalContentConfirmed(UObject* Payload);
	virtual void ModalContentConfirmed_Implementation(UObject* Payload) = 0;

	/**
	 * Handles cancellation from the active modal content, including cancellation triggered by expiration.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|UI|Modal",
		DisplayName="Modal Content Cancelled")
	void ModalContentCancelled();
	virtual void ModalContentCancelled_Implementation() = 0;

	virtual FOnModalContentAddedToModalWindow& GetOnModalContentAddedToModalWindowHandle() = 0;
	virtual FOnModalConfirmed& GetOnModalConfirmedHandle() = 0;
	virtual FOnModalCancelled& GetOnModalCancelledHandle() = 0;
	virtual FOnChildModalWindowChanged& GetOnChildModalWindowAddedHandle() = 0;
	virtual FOnChildModalWindowChanged& GetOnChildModalWindowRemovedHandle() = 0;
};
