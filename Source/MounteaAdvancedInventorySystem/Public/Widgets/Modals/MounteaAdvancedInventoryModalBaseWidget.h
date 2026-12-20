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
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/Widgets/MounteaInventoryGenericWidgetInterface.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalWidgetInterface.h"
#include "MounteaAdvancedInventoryModalBaseWidget.generated.h"

class UMounteaJsonObject;
class UMounteaSelectableInventoryItemAction;

/**
 * Base modal window that captures its request and initiator, routes content input and responses,
 * and completes an optional queued action. Blueprint overrides retain control of presentation.
 */
UCLASS(Blueprintable, BlueprintType)
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaAdvancedInventoryModalBaseWidget : public UUserWidget,
	public IMounteaAdvancedInventoryModalWidgetInterface, public IMounteaInventoryGenericWidgetInterface
{
	GENERATED_BODY()

public:
	
	virtual UUserWidget* OpenChildModalWindow_Implementation(const FString& ModalType, UMounteaJsonObject* Payload) override;
	virtual UUserWidget* GetChildModalWindow_Implementation() const override;
	virtual UUserWidget* GetParentModalWindow_Implementation() const override;
	virtual bool HasChildModalWindow_Implementation() const override;
	virtual bool AddChildModalWindow_Implementation(UUserWidget* ChildModalWindow) override;
	virtual bool RemoveChildModalWindow_Implementation() override;
	virtual FOnChildModalWindowChanged& GetOnChildModalWindowAddedHandle() override
	{
		return this->OnChildModalWindowAdded;
	}
	virtual FOnChildModalWindowChanged& GetOnChildModalWindowRemovedHandle() override
	{
		return this->OnChildModalWindowRemoved;
	}

	virtual void AddModalContentToModalWindow_Implementation(UUserWidget* ModalContentWidget, UMounteaJsonObject* Payload) override;
	virtual void ModalContentConfirmed_Implementation(UObject* Payload) override;
	virtual void ModalContentCancelled_Implementation() override;
	virtual FOnModalContentAddedToModalWindow& GetOnModalContentAddedToModalWindowHandle() override
	{
		return OnModalContentAddedToModalWindow;
	};
	virtual FOnModalConfirmed& GetOnModalConfirmedHandle() override
	{
		return OnModalConfirmed;
	};
	virtual FOnModalCancelled& GetOnModalCancelledHandle() override
	{
		return OnModalCancelled;
	};

	virtual void ProcessInventoryWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload = nullptr) override;
	virtual void ApplyTheme_Implementation() override {};
	virtual void RefreshWidget_Implementation() override {};
	virtual void ConsumeUIInput_Implementation(const FGameplayTag& InputTag, const FMounteaWidgetInputPayload& Payload, float DeltaTime) override;

	virtual FGameplayTag GetWidgetTag_Implementation() const override
	{
		return WidgetTag;
	};
	virtual void SetWidgetTag_Implementation(const FGameplayTag& NewWidgetTag) override
	{
		if (WidgetTag != NewWidgetTag)
			WidgetTag = NewWidgetTag;
	};
	
	virtual void InitializeModalRequest_Implementation(UObject* Message, UObject* InitiatorFallback) override;
	virtual UObject* GetModalMessage_Implementation() const override;
	virtual UObject* GetModalInitiator_Implementation() const override;
	virtual void SetModalOwner_Implementation(UObject* Owner) override;
	virtual UObject* GetModalOwner_Implementation() const override;
	virtual bool CancelModalWindow_Implementation() override;
	virtual bool IsModalActive_Implementation() const override;
	virtual bool SetParentModalWindow_Implementation(UUserWidget* ParentModalWindow) override;
	virtual void ReleaseChildModalWindow_Implementation(UUserWidget* ChildModalWindow) override;

	/**
	 * Widget instance currently hosted as the modal's active content.
	 * Used to route modal interactions and result handling for the visible request content.
	 */
	UPROPERTY(BlueprintReadOnly, Category="Widgets|Modal")
	TObjectPtr<UUserWidget> CurrentModalContentWidget = nullptr;

	/**
	 * Event broadcast when modal content is successfully added to the modal window.
	 * Supplies the added content widget and the payload associated with the modal request.
	 */
	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalContentAddedToModalWindow OnModalContentAddedToModalWindow;

	/**
	 * Event broadcast when the modal is confirmed.
	 * Supplies the confirmation payload produced by the active modal content, when available.
	 */
	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalConfirmed OnModalConfirmed;

	/**
	 * Event broadcast when the modal resolution completes without confirmation.
	 * Notifies listeners that the active modal request was cancelled and no response payload is supplied.
	 */
	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalCancelled OnModalCancelled;

	/**
	 * Event broadcast after a valid child modal window is attached to this modal.
	 * Supplies the added child modal widget to listeners.
	 */
	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnChildModalWindowChanged OnChildModalWindowAdded;

	/**
	 * Event broadcast after the active child modal window is removed from this modal.
	 * Supplies the removed child modal widget to listeners.
	 */
	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnChildModalWindowChanged OnChildModalWindowRemoved;

	/**
	 * Gameplay tag identifying this modal widget within UI state handling.
	 * Used to classify the widget as a modal/state-related UI element for selection,
	 * filtering, or registration through gameplay tag based systems.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Primary Data",
		meta=(NoResetToDefault),
		meta=(Categories="Mountea_Inventory.WidgetState.Modal,State"))
	FGameplayTag WidgetTag;

	/**
	 * Interface reference to the object that initiated the modal request.
	 * Used to preserve the caller context for modal processing and response routing.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Primary Data",
		meta=(NoResetToDefault))
	TScriptInterface<UInterface> InitiatorInterface;

protected:
	virtual void NativeDestruct() override;

	/** Dispatches one confirmation from the active content through the modal event and delegate.
	 * @param Payload Result supplied by the active content.
	 */
	UFUNCTION()
	void HandleModalContentConfirmed(UObject* Payload);

	/** Dispatches one cancellation from active content through the modal event and delegate. */
	UFUNCTION()
	void HandleModalContentCancelled();

private:

	void CaptureModalMessage(UObject* Message);
	void ResolveResponse(EResolution Outcome, UObject* Payload = nullptr, EResponseSource Source = EResponseSource::Content);
	void CompleteResolution();
	void ReleaseModalContent();
	void SuspendParentContent();
	void RestoreParentContent();
	void CloseWindow();

	/** Original message supplied by the caller, retained even when it is not JSON or has no action. */
	UPROPERTY(Transient)
	TObjectPtr<UObject> ModalMessage;

	/** Initiator retained independently of an optional action and of later request mutation. */
	UPROPERTY(Transient)
	TObjectPtr<UObject> ModalInitiator;

	/** Invocation selected by this modal's original request, never by the current highlight. */
	UPROPERTY(Transient)
	TObjectPtr<UMounteaSelectableInventoryItemAction> CapturedAction;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentChildModalWindow;

	UPROPERTY(Transient)
	TWeakObjectPtr<UUserWidget> OwningParentModalWindow;

	UPROPERTY(Transient)
	TWeakObjectPtr<UObject> ModalOwner;

	UPROPERTY(Transient)
	TObjectPtr<UObject> PendingResponsePayload;

	TOptional<bool> SuspendedContentEnabled;
	EResolution Resolution = EResolution::OwnerRemoval;
	EResponseSource ResponseSource = EResponseSource::Content;
	EMounteaModalLifecycle Lifecycle = EMounteaModalLifecycle::Uninitialized;
};
