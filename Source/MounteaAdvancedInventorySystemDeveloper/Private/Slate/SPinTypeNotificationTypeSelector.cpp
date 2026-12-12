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

#if WITH_EDITOR

#include "Slate/SPinTypeNotificationTypeSelector.h"

#include "EdGraph/EdGraphPin.h"
#include "EdGraph/EdGraphSchema.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"

void SPinTypeNotificationTypeSelector::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);

	TArray<FString> notificationTypes;
	this->BuildNotificationTypeOptions(notificationTypes);

	this->NotificationTypeOptions.Empty(notificationTypes.Num());

	for (const FString& notificationType : notificationTypes)
	{
		this->NotificationTypeOptions.Add(MakeShared<FString>(notificationType));
	}
}

TSharedRef<SWidget> SPinTypeNotificationTypeSelector::GetDefaultValueWidget()
{
	return SNew(SBox)
		.Visibility(this, &SPinTypeNotificationTypeSelector::GetDefaultValueVisibility)
		[
			SNew(SComboBox<TSharedPtr<FString>>)
			.ContentPadding(FMargin(2.0f, 2.0f))
			.OptionsSource(&this->NotificationTypeOptions)
			.OnGenerateWidget(this, &SPinTypeNotificationTypeSelector::GenerateNotificationTypeWidget)
			.OnSelectionChanged(this, &SPinTypeNotificationTypeSelector::OnNotificationTypeSelected)
			[
				SNew(STextBlock)
				.Text(this, &SPinTypeNotificationTypeSelector::GetSelectedNotificationTypeText)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

EVisibility SPinTypeNotificationTypeSelector::GetDefaultValueVisibility() const
{
	return (this->GraphPinObj && this->GraphPinObj->LinkedTo.Num() > 0) ? EVisibility::Collapsed : EVisibility::Visible;
}

void SPinTypeNotificationTypeSelector::OnNotificationTypeSelected(TSharedPtr<FString> Selection, ESelectInfo::Type SelectInfo)
{
	if (!Selection.IsValid() || !this->GraphPinObj)
		return;

	const FString selectedNotificationType = *Selection;
	const FString currentDefault = this->GraphPinObj->GetDefaultAsString().TrimQuotes();

	if (currentDefault == selectedNotificationType)
		return;

	const FScopedTransaction transaction(NSLOCTEXT("NotificationTypePin", "ChangeNotificationType", "Change Notification Type"));
	this->GraphPinObj->Modify();

	if (const UEdGraphSchema* graphSchema = this->GraphPinObj->GetSchema())
		graphSchema->TrySetDefaultValue(*this->GraphPinObj, selectedNotificationType);
}

FText SPinTypeNotificationTypeSelector::GetSelectedNotificationTypeText() const
{
	if (this->GraphPinObj)
		return FText::FromString(this->GraphPinObj->GetDefaultAsString());

	return FText::GetEmpty();
}

TSharedRef<SWidget> SPinTypeNotificationTypeSelector::GenerateNotificationTypeWidget(TSharedPtr<FString> Item)
{
	return SNew(STextBlock)
		.Text(FText::FromString(*Item))
		.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")));
}

void SPinTypeNotificationTypeSelector::BuildNotificationTypeOptions(TArray<FString>& OutNotificationTypes) const
{
	OutNotificationTypes.Reset();
	OutNotificationTypes.Add(TEXT("none"));

	const UMounteaAdvancedInventoryGlobalUIConfig* globalUIConfig = this->ResolveGlobalUIConfig();

	if (!globalUIConfig)
		return;

	for (const FString& notificationType : globalUIConfig->GetNotificationTypes())
	{
		if (!notificationType.IsEmpty())
			OutNotificationTypes.AddUnique(notificationType);
	}
}

UMounteaAdvancedInventoryGlobalUIConfig* SPinTypeNotificationTypeSelector::ResolveGlobalUIConfig() const
{
	const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();

	if (!settings)
		return nullptr;

	return settings->GlobalUIConfig.LoadSynchronous();
}

#endif
