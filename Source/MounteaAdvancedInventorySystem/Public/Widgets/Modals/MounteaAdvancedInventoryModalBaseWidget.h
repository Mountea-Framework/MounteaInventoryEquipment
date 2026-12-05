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

class UPanelWidget;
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
	
	/** Captures the original message and its modalInitiator before Blueprint creation events run.
	 * @param Message Original message supplied by the caller, including non-JSON objects or nullptr.
	 * @param InitiatorFallback Creation context retained when the JSON message has no valid modalInitiator.
	 */
	void InitializeModalRequest(UObject* Message, UObject* InitiatorFallback);

	/** Returns the original message object, without changing its type or identity. */
	UObject* GetModalMessage() const;

	/** Returns the UObject identified by the captured request's modalInitiator field, or nullptr. */
	UObject* GetModalInitiator() const;

	/** Routes a window close button through the same cancellation event as content cancellation. */
	void RequestModalCancellation();

	UPROPERTY(BlueprintReadOnly, Category="Widgets|Modal")
	TObjectPtr<UUserWidget> CurrentModalContentWidget = nullptr;

	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalContentAddedToModalWindow OnModalContentAddedToModalWindow;

	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalConfirmed OnModalConfirmed;

	UPROPERTY(BlueprintAssignable, Category="Events|Modal")
	FOnModalCancelled OnModalCancelled;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Primary Data",
		meta=(NoResetToDefault),
		meta=(Categories="Mountea_Inventory.WidgetState.Modal,State"))
	FGameplayTag WidgetTag;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Primary Data",
		meta=(NoResetToDefault))
	TScriptInterface<UInterface> InitiatorInterface;

protected:

	/** Dispatches one confirmation from the active content through the modal event and delegate.
	 * @param Payload Result supplied by the active content.
	 */
	UFUNCTION()
	void HandleModalContentConfirmed(UObject* Payload);

	/** Dispatches one cancellation from active content through the modal event and delegate. */
	UFUNCTION()
	void HandleModalContentCancelled();

private:
	void FinishResponse(bool Confirmed, UObject* Payload, bool Close);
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

	bool bOriginCaptured = false;
	bool bResponseHandled = false;
	bool bDispatchingResponse = false;
	bool bSuppressClose = false;
};
