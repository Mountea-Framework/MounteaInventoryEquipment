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

#include "MounteaDisplayAsJsonCustomization.h"

#include "DetailWidgetRow.h"
#include "PropertyHandle.h"
#include "Slate/SMounteaJsonTreeView.h"
#include "UObject/UnrealType.h"

const FName FMounteaDisplayAsJsonIdentifier::MetadataKey(TEXT("DisplayAsJson"));

bool FMounteaDisplayAsJsonIdentifier::IsPropertyTypeCustomized(const IPropertyHandle& PropertyHandle) const
{
	const FProperty* property = PropertyHandle.GetProperty();

	return property && (property->IsA<FStrProperty>() || property->IsA<FTextProperty>()) &&
		PropertyHandle.HasMetaData(MetadataKey);
}

TSharedRef<IPropertyTypeCustomization> FMounteaDisplayAsJsonCustomization::MakeInstance()
{
	return MakeShared<FMounteaDisplayAsJsonCustomization>();
}

void FMounteaDisplayAsJsonCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle,
	FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	const bool bIsText = PropertyHandle->GetProperty()->IsA<FTextProperty>();

	HeaderRow.NameContent()
	[
		PropertyHandle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.MinDesiredWidth(400.f)
	.MaxDesiredWidth(2000.f)
	[
		SNew(SMounteaJsonTreeView)
		.Json_Lambda([PropertyHandle, bIsText]()
		{
			if (bIsText)
			{
				FText text;
				PropertyHandle->GetValue(text);
				return text.ToString();
			}

			FString string;
			PropertyHandle->GetValue(string);
			return string;
		})
	];
}

void FMounteaDisplayAsJsonCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle,
	IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
}
