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

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "SGraphPin.h"
#include "Widgets/Input/SComboBox.h"

/**
 * Graph pin widget offering the keys of the Mountea Inventory settings config's Template Configs as a dropdown.
 */
class SPinTypeTemplateConfigSelector : public SGraphPin
{
public:
	SLATE_BEGIN_ARGS(SPinTypeTemplateConfigSelector) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

protected:
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;
	virtual EVisibility GetDefaultValueVisibility() const override;

private:
	void RefreshTemplateConfigOptions();
	void BuildTemplateConfigKeys(TArray<FString>& OutKeys) const;
	bool IsUITemplateFunction() const;
	void OnTemplateConfigSelected(TSharedPtr<FString> Selection, ESelectInfo::Type SelectInfo);
	FText GetSelectedTemplateConfigText() const;
	TSharedRef<SWidget> GenerateTemplateConfigWidget(TSharedPtr<FString> Item);

	TArray<TSharedPtr<FString>> TemplateConfigOptions;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> TemplateConfigComboBox;
};

#endif
