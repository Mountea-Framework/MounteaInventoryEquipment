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

#include "Widgets/Modals/MounteaAdvancedInventoryModalBaseWidget.h"
#include "Widgets/Modals/MounteaAdvancedInventoryModalContentBaseWidget.h"
#include "Definitions/MounteaInventoryBaseCommands.h"
#include "Statics/MounteaInventoryModalStatics.h"
#include "MounteaModalLifecycleTestProbe.generated.h"

UCLASS(Transient, NotBlueprintable)
class UMounteaModalLifecycleTestContent : public UMounteaAdvancedInventoryModalContentBaseWidget
{
	GENERATED_BODY()

public:
	int32 InputCount = 0;
	int32 RemoveCount = 0;
	bool HadHostDuringRemoval = false;

	virtual void ConsumeUIInput_Implementation(const FGameplayTag& InputTag, const FMounteaWidgetInputPayload& Payload, float DeltaTime) override
	{
		++InputCount;
	}

	virtual void ProcessInventoryWidgetCommand_Implementation(const FString& Command, UObject* OptionalPayload) override
	{
		if (Command == InventoryUICommands::General::Remove)
		{
			++RemoveCount;
			HadHostDuringRemoval = IsValid(IMounteaAdvancedInventoryModalContentWidgetInterface::Execute_GetModalHost(this));
		}
	}
};

UCLASS(Transient, NotBlueprintable)
class UMounteaModalLifecycleTestHost : public UMounteaAdvancedInventoryModalBaseWidget
{
	GENERATED_BODY()

public:
	int32 AddedCount = 0;
	int32 RemovedCount = 0;
	int32 ConfirmedCount = 0;
	int32 CancelledCount = 0;
	int32 ConfirmationEventCount = 0;
	bool CancelParentDuringConfirmation = false;

	virtual void ModalContentConfirmed_Implementation(UObject* Payload) override
	{
		++ConfirmationEventCount;

		if (CancelParentDuringConfirmation)
			UMounteaInventoryModalStatics::CancelModalWindow(IMounteaAdvancedInventoryModalWidgetInterface::Execute_GetParentModalWindow(this));

		Super::ModalContentConfirmed_Implementation(Payload);
	}

	/** Counts child attachments. @param ChildModalWindow Child being attached. */
	UFUNCTION()
	void RecordAdded(UUserWidget* ChildModalWindow)
	{
		++AddedCount;
	}

	/** Counts child removals. @param ChildModalWindow Child being released. */
	UFUNCTION()
	void RecordRemoved(UUserWidget* ChildModalWindow)
	{
		++RemovedCount;
	}

	/** Counts final confirmations. @param Payload Confirmed result object. */
	UFUNCTION()
	void RecordConfirmed(UObject* Payload)
	{
		++ConfirmedCount;
		UMounteaInventoryModalStatics::CancelModalWindow(this);
	}

	/** Counts final cancellations. */
	UFUNCTION()
	void RecordCancelled()
	{
		++CancelledCount;
		UMounteaInventoryModalStatics::CancelModalWindow(this);
	}
};
