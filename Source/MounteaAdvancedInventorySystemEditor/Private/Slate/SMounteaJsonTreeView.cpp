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
//
// Adapted from JsonTreeViewer (https://github.com/rohan-singh1/JsonTreeViewerDemo),
// Copyright (c) 2025 Rohan Singh, released under the MIT License.

#include "SMounteaJsonTreeView.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SMounteaJsonTreeView::Construct(const FArguments& InArgs)
{
	Json = InArgs._Json;

	// Capped height: a details row taller than the panel cannot be scrolled to its end by the panel itself.
	// SScrollBox only consumes the mouse wheel while it can scroll, so the page still scrolls at the ends.
	ChildSlot
	[
		SNew(SBox)
		.MaxDesiredHeight(600.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(Content, SVerticalBox)
			]
		]
	];
}

void SMounteaJsonTreeView::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	const FString newJson = Json.Get(FString());

	if (!bHasCachedJson || !newJson.Equals(CachedJson, ESearchCase::CaseSensitive))
		Rebuild(newJson);
}

void SMounteaJsonTreeView::Rebuild(const FString& NewJson)
{
	CachedJson = NewJson;
	bHasCachedJson = true;
	bInvalidJson = false;
	TArray<TSharedPtr<FNode>> RootNodes;

	if (!NewJson.TrimStartAndEnd().IsEmpty())
	{
		TSharedPtr<FJsonValue> root;
		const TSharedRef<TJsonReader<TCHAR>> reader = TJsonReaderFactory<TCHAR>::Create(NewJson);

		if (FJsonSerializer::Deserialize(reader, root) && root.IsValid())
		{
			const TSharedPtr<FNode> rootNode = BuildNode(FString(), root);

			// A root container is shown as its members; a root primitive as a single row.
			if (rootNode->Children.Num() > 0)
				RootNodes = rootNode->Children;
			else
				RootNodes.Add(rootNode);
		}
		else
		{
			bInvalidJson = true;
		}
	}

	Content->ClearChildren();

	if (RootNodes.IsEmpty())
	{
		Content->AddSlot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Font(FAppStyle::GetFontStyle("PropertyWindow.NormalFont"))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.Text(this->GetMessage())
		];
	}

	for (const TSharedPtr<FNode>& node : RootNodes)
	{
		Content->AddSlot()
		.AutoHeight()
		[
			this->BuildRow(node)
		];
	}
}

TSharedPtr<SMounteaJsonTreeView::FNode> SMounteaJsonTreeView::BuildNode(const FString& Key, const TSharedPtr<FJsonValue>& JsonValue) const
{
	TSharedPtr<FNode> node = MakeShared<FNode>();
	node->Key = Key;
	node->Type = JsonValue->Type;

	switch (JsonValue->Type)
	{
		case EJson::Object:
		{
			const TSharedPtr<FJsonObject> object = JsonValue->AsObject();

			for (const TPair<FString, TSharedPtr<FJsonValue>>& pair : object->Values)
			{
				node->Children.Add(BuildNode(pair.Key, pair.Value));
			}

			node->Value = FString::Printf(TEXT("{%d}"), node->Children.Num());
			break;
		}
		case EJson::Array:
		{
			const TArray<TSharedPtr<FJsonValue>>& array = JsonValue->AsArray();

			for (int32 index = 0; index < array.Num(); ++index)
			{
				node->Children.Add(BuildNode(FString::Printf(TEXT("[%d]"), index), array[index]));
			}

			node->Value = FString::Printf(TEXT("[%d]"), node->Children.Num());
			break;
		}
		case EJson::String:
			node->Value = FString::Printf(TEXT("\"%s\""), *JsonValue->AsString());
			break;
		case EJson::Number:
			node->Value = FString::SanitizeFloat(JsonValue->AsNumber(), 0);
			break;
		case EJson::Boolean:
			node->Value = JsonValue->AsBool() ? TEXT("true") : TEXT("false");
			break;
		default:
			node->Value = TEXT("null");
			break;
	}

	return node;
}

FSlateColor SMounteaJsonTreeView::GetValueColor(EJson Type) const
{
	switch (Type)
	{
		case EJson::String:
			return FLinearColor(0.839f, 0.349f, 0.125f);
		case EJson::Number:
			return FLinearColor(0.843f, 0.591f, 0.073f);
		case EJson::Boolean:
			return FLinearColor(0.839f, 0.252f, 0.583f);
		case EJson::Null:
			return FLinearColor(1.f, 0.3f, 0.3f);
		default:
			return FSlateColor::UseSubduedForeground();
	}
}

TSharedRef<SWidget> SMounteaJsonTreeView::BuildRow(const TSharedPtr<FNode>& Node) const
{
	const FSlateFontInfo font = FAppStyle::GetFontStyle("PropertyWindow.NormalFont");
	const bool bHasChildren = Node->Children.Num() > 0;

	const TSharedRef<SVerticalBox> childBox = SNew(SVerticalBox)
		.Visibility_Lambda([Node]()
		{
			return Node->bExpanded ? EVisibility::Visible : EVisibility::Collapsed;
		});

	for (const TSharedPtr<FNode>& child : Node->Children)
	{
		childBox->AddSlot()
		.AutoHeight()
		.Padding(14.f, 0.f, 0.f, 0.f)
		[
			this->BuildRow(child)
		];
	}

	return SNew(SVerticalBox)
	+ SVerticalBox::Slot()
	.AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Top)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(2.f, 3.f))
			.Visibility(bHasChildren ? EVisibility::Visible : EVisibility::Hidden)
			.OnClicked_Lambda([Node]()
			{
				Node->bExpanded = !Node->bExpanded;
				return FReply::Handled();
			})
			[
				SNew(SImage)
				.Image_Lambda([Node]()
				{
					return FAppStyle::GetBrush(Node->bExpanded ? "TreeArrow_Expanded" : "TreeArrow_Collapsed");
				})
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.f)
		[
			SNew(SEditableText)
			.IsReadOnly(true)
			.Font(font)
			.Text(FText::FromString(Node->Key))
			.ColorAndOpacity(FLinearColor(0.371f, 0.808f, 0.143f))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.f)
		[
			SNew(STextBlock)
			.Font(font)
			.Text(FText::FromString(TEXT(":")))
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.Padding(2.f)
		[
			SNew(STextBlock)
			.Font(font)
			.AutoWrapText(true)
			.Text(FText::FromString(Node->Value))
			.ColorAndOpacity(this->GetValueColor(Node->Type))
		]
	]
	+ SVerticalBox::Slot()
	.AutoHeight()
	[
		childBox
	];
}

FText SMounteaJsonTreeView::GetMessage() const
{
	return bInvalidJson
		? NSLOCTEXT("MounteaJsonTreeView", "InvalidJson", "Invalid JSON")
		: NSLOCTEXT("MounteaJsonTreeView", "NoJson", "No JSON source");
}
