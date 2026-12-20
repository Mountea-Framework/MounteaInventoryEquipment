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

#include "Widgets/Modals/MounteaAdvancedInventoryModalContentBaseWidget.h"

UUserWidget* UMounteaAdvancedInventoryModalContentBaseWidget::GetModalHost_Implementation() const
{
	return this->ModalHost.Get();
}

void UMounteaAdvancedInventoryModalContentBaseWidget::SetModalHost_Implementation(UUserWidget* Host)
{
	this->ModalHost = Host;

	if (!IsValid(Host) && this->GetWorld())
		this->GetWorld()->GetTimerManager().ClearTimer(this->ModalContentExpiryTimerHandle);
}

void UMounteaAdvancedInventoryModalContentBaseWidget::OnModalExpired()
{
	ModalContentExpiryTimerHandle.Invalidate();
	OnModalContentCancelled.Broadcast();
}

void UMounteaAdvancedInventoryModalContentBaseWidget::ConstructModalContent_Implementation(UMounteaJsonObject* InPayload)
{
	IncomingPayload = InPayload;
}

void UMounteaAdvancedInventoryModalContentBaseWidget::StartExpiration_Implementation(const float WidgetLifetime)
{
	if (!GetWorld())
		return;
	
	GetWorld()->GetTimerManager().SetTimer(ModalContentExpiryTimerHandle, this, &UMounteaAdvancedInventoryModalContentBaseWidget::OnModalExpired, WidgetLifetime);
}
