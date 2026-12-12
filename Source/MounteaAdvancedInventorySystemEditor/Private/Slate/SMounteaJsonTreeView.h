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

#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonValue.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"

/**
 * Read-only, auto-refreshing, non-scrolling tree view (the owning panel scrolls) of a JSON string.
 * Used by the DisplayAsJson property meta (see MounteaDisplayAsJsonCustomization).
 */
class SMounteaJsonTreeView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMounteaJsonTreeView)
	{}
		/** Polled every tick; the tree is rebuilt whenever the string changes. */
		SLATE_ATTRIBUTE(FString, Json)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	struct FNode
	{
		FString Key;
		FString Value;
		EJson Type = EJson::None;
		TArray<TSharedPtr<FNode>> Children;
		bool bExpanded = true;
	};

	void Rebuild(const FString& NewJson);
	TSharedPtr<FNode> BuildNode(const FString& Key, const TSharedPtr<FJsonValue>& JsonValue) const;
	TSharedRef<SWidget> BuildRow(const TSharedPtr<FNode>& Node) const;
	FSlateColor GetValueColor(EJson Type) const;
	FText GetMessage() const;

	TAttribute<FString> Json;
	FString CachedJson;
	bool bHasCachedJson = false;
	bool bInvalidJson = false;
	TSharedPtr<SVerticalBox> Content;
};
