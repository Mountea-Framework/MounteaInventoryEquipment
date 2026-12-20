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

#include "Slate/SPinTypeTemplateConfigSelector.h"

#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraph/EdGraphSchema.h"
#include "ScopedTransaction.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/MounteaAdvancedInventoryUIConfig.h"
#include "Statics/MounteaInventoryUIStatics.h"
#include "K2Node_CallFunction.h"
#include "Styling/AppStyle.h"
#include "Widgets/Text/STextBlock.h"

void SPinTypeTemplateConfigSelector::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);

	RefreshTemplateConfigOptions();

	if (TemplateConfigOptions.Num() > 0 && GraphPinObj && GraphPinObj->GetDefaultAsString().IsEmpty() && GraphPinObj->LinkedTo.Num() == 0)
		GraphPinObj->GetSchema()->TrySetDefaultValue(*GraphPinObj, *TemplateConfigOptions[0]);
}

TSharedRef<SWidget> SPinTypeTemplateConfigSelector::GetDefaultValueWidget()
{
	return SNew(SBox)
		.Visibility(this, &SPinTypeTemplateConfigSelector::GetDefaultValueVisibility)
		[
			SAssignNew(TemplateConfigComboBox, SComboBox<TSharedPtr<FString>>)
			.ContentPadding(FMargin(2.0f, 2.0f))
			.OptionsSource(&TemplateConfigOptions)
			.OnComboBoxOpening(this, &SPinTypeTemplateConfigSelector::RefreshTemplateConfigOptions)
			.OnGenerateWidget(this, &SPinTypeTemplateConfigSelector::GenerateTemplateConfigWidget)
			.OnSelectionChanged(this, &SPinTypeTemplateConfigSelector::OnTemplateConfigSelected)
			[
				SNew(STextBlock)
				.Text(this, &SPinTypeTemplateConfigSelector::GetSelectedTemplateConfigText)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

EVisibility SPinTypeTemplateConfigSelector::GetDefaultValueVisibility() const
{
	return (GraphPinObj && GraphPinObj->LinkedTo.Num() > 0) ? EVisibility::Collapsed : EVisibility::Visible;
}

void SPinTypeTemplateConfigSelector::RefreshTemplateConfigOptions()
{
	TArray<FString> templateKeys;
	BuildTemplateConfigKeys(templateKeys);

	TemplateConfigOptions.Empty(templateKeys.Num());
	for (const FString& key : templateKeys)
	{
		TemplateConfigOptions.Add(MakeShared<FString>(key));
	}

	if (TemplateConfigComboBox.IsValid())
		TemplateConfigComboBox->RefreshOptions();
}

void SPinTypeTemplateConfigSelector::BuildTemplateConfigKeys(TArray<FString>& OutKeys) const
{
	OutKeys.Reset();

	const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
	if (!settings)
		return;

	if (IsUITemplateFunction())
	{
		const UMounteaAdvancedInventoryUIConfig* uiConfig = settings->AdvancedInventoryUISettingsConfig.LoadSynchronous();
		if (uiConfig)
			uiConfig->TemplatesConfig.GetKeys(OutKeys);
	}
	else
	{
		const UMounteaAdvancedInventorySettingsConfig* config = settings->AdvancedInventorySettingsConfig.LoadSynchronous();
		if (config)
			config->TemplatesConfig.GetKeys(OutKeys);
	}

	OutKeys.Sort();
}

bool SPinTypeTemplateConfigSelector::IsUITemplateFunction() const
{
	const UK2Node_CallFunction* callFunctionNode = GraphPinObj ? Cast<UK2Node_CallFunction>(GraphPinObj->GetOwningNode()) : nullptr;
	const UFunction* targetFunction = callFunctionNode ? callFunctionNode->GetTargetFunction() : nullptr;

	return targetFunction && targetFunction->GetOwnerClass() == UMounteaInventoryUIStatics::StaticClass();
}

void SPinTypeTemplateConfigSelector::OnTemplateConfigSelected(TSharedPtr<FString> Selection, ESelectInfo::Type SelectInfo)
{
	if (!Selection.IsValid() || !GraphPinObj)
		return;

	const FString selectedKey = *Selection;
	const FString currentDefault = GraphPinObj->GetDefaultAsString().TrimQuotes();
	if (currentDefault == selectedKey)
		return;

	const FScopedTransaction transaction(NSLOCTEXT("TemplateConfigPin", "ChangeTemplateConfig", "Change Template Config"));
	GraphPinObj->Modify();

	const UEdGraphSchema* graphSchema = GraphPinObj->GetSchema();
	if (!graphSchema)
		return;

	graphSchema->TrySetDefaultValue(*GraphPinObj, selectedKey);
}

FText SPinTypeTemplateConfigSelector::GetSelectedTemplateConfigText() const
{
	if (!GraphPinObj)
		return FText::GetEmpty();

	const FString currentDefault = GraphPinObj->GetDefaultAsString().TrimQuotes();
	return currentDefault.IsEmpty() ? FText::FromString(TEXT("none")) : FText::FromString(currentDefault);
}

TSharedRef<SWidget> SPinTypeTemplateConfigSelector::GenerateTemplateConfigWidget(TSharedPtr<FString> Item)
{
	return SNew(STextBlock)
		.Text(Item.IsValid() ? FText::FromString(*Item) : FText::GetEmpty())
		.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")));
}

#endif
