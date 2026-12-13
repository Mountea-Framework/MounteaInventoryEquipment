// Copyright (C) 2025 Dominik (Pavlicek) Morse. All rights reserved.
//
// Developed for the Mountea Framework as a free tool. This solution is provided
// for use and sharing without charge. Redistribution is allowed under the following conditions:
//
// - You may use this solution in commercial products, provided the product is not
//   this solution itself (or unless significant modifications have been made to the solution).
// - You may not resell or redistribute the original, unmodified solution.
//
// For more information, visit: https://mountea.tools

#include "Editor/MounteaInventoryEditorLayout.h"
#include "Styling/AppStyle.h"
#include "Styling/MounteaAdvancedInventoryEditorStyle.h"
#include "Settings/EditorStyleSettings.h"
#include "Settings/MounteaAdvancedInventorySettingsEditor.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MounteaInventoryEditorLayout"

TSharedRef<SWidget> MounteaInventoryEditorLayout::MakeToolbar(const FMounteaInventoryEditorToolbarActions& Actions, TSharedRef<SWidget> Search,
	EMounteaInventoryEditorToolbarContext Context)
{
	FText newLabel;
	FText newTooltip;
	FText saveLabel;
	FText saveTooltip;
	FText saveAllLabel;
	FText saveAllTooltip;
	FText importLabel;
	FText importTooltip;
	FText reimportTooltip;
	FText exportLabel;
	FText exportTooltip;
	FText closeLabel;
	FText closeTooltip;

	switch (Context)
	{
	case EMounteaInventoryEditorToolbarContext::Item:
		newLabel = LOCTEXT("New", "New Template");
		newTooltip = LOCTEXT("NewTip", "Create new empty template");
		saveLabel = LOCTEXT("Save", "Save Template");
		saveTooltip = LOCTEXT("SaveTip", "Save the current template");
		saveAllLabel = LOCTEXT("SaveAll", "Save All Templates");
		saveAllTooltip = LOCTEXT("SaveAllTip", "Save all unsaved templates.");
		importLabel = LOCTEXT("Import", "Import Template");
		importTooltip = LOCTEXT("ImportTip", "Import single or multiple templates from source files.");
		reimportTooltip = LOCTEXT("ReimportAllTip", "Update all existing templates from their recorded source files, including templates hidden by search or filters.");
		exportLabel = LOCTEXT("Export", "Export Item");
		exportTooltip = LOCTEXT("ExportTip", "Export all selected templates to new source files.");
		closeLabel = LOCTEXT("Close", "Close Template");
		closeTooltip = LOCTEXT("CloseTip", "Close current template and return to blank canvas.");
		break;

	case EMounteaInventoryEditorToolbarContext::Recipe:
		newLabel = LOCTEXT("NewRecipe", "New Recipe");
		newTooltip = LOCTEXT("NewRecipeTip", "Create a new empty recipe.");
		saveLabel = LOCTEXT("SaveRecipe", "Save Recipe");
		saveTooltip = LOCTEXT("SaveRecipeTip", "Save the current recipe.");
		saveAllLabel = LOCTEXT("SaveAllRecipes", "Save All Recipes");
		saveAllTooltip = LOCTEXT("SaveAllRecipesTip", "Save all unsaved recipes.");
		importLabel = LOCTEXT("ImportRecipe", "Import Recipe");
		importTooltip = LOCTEXT("ImportRecipeTip", "Import recipes from a single recipe file or bundle.");
		reimportTooltip = LOCTEXT("ReimportAllRecipesTip", "Update all existing recipes from their recorded source files, including recipes hidden by search or filters.");
		exportLabel = LOCTEXT("ExportRecipe", "Export Recipe");
		exportTooltip = LOCTEXT("ExportRecipeTip", "Export the selected recipes to a single recipe file or bundle.");
		closeLabel = LOCTEXT("CloseRecipe", "Close Recipe");
		closeTooltip = LOCTEXT("CloseRecipeTip", "Close the selected recipe and return to the draft.");
		break;

	case EMounteaInventoryEditorToolbarContext::Loadout:
		newLabel = LOCTEXT("NewLoadout", "New Loadout");
		newTooltip = LOCTEXT("NewLoadoutTip", "Create a new loadout asset.");
		saveLabel = LOCTEXT("SaveLoadout", "Save Loadout");
		saveTooltip = LOCTEXT("SaveLoadoutTip", "Save the selected loadouts.");
		saveAllLabel = LOCTEXT("SaveAllLoadouts", "Save All Loadouts");
		saveAllTooltip = LOCTEXT("SaveAllLoadoutsTip", "Save all unsaved loadouts.");
		importLabel = LOCTEXT("ImportLoadout", "Import Loadout");
		importTooltip = LOCTEXT("ImportLoadoutTip", "Import loadouts from a single loadout file or bundle.");
		reimportTooltip = LOCTEXT("ReimportAllLoadoutsTip", "Update all existing loadouts from their recorded source files, including loadouts hidden by search or filters.");
		exportLabel = LOCTEXT("ExportLoadout", "Export Loadout");
		exportTooltip = LOCTEXT("ExportLoadoutTip", "Export the selected loadouts to a single loadout file or bundle.");
		closeLabel = LOCTEXT("CloseLoadout", "Close Loadout");
		closeTooltip = LOCTEXT("CloseLoadoutTip", "Clear the loadout selection and the Details panel.");
		break;
	}

	TSharedRef<SHorizontalBox> bar = SNew(SHorizontalBox);
	auto addButton = [&bar](const FText& Label, const FText& Tooltip, const FSlateBrush* Icon, FOnClicked Click, TAttribute<bool> Enabled)
	{
		bar->AddSlot()
		.AutoWidth()
		.Padding(2.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ForegroundColor(FSlateColor::UseForeground())
			.ToolTipText(Tooltip)
			.OnClicked(Click)
			.IsEnabled(Enabled)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(4, 0)
				[
					SNew(SImage)
					.Image(Icon)
					.ColorAndOpacity(FSlateColor::UseForeground())
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0, 0, 4, 0)
				[
					SNew(STextBlock)
					.Text(Label)
					.ColorAndOpacity(FSlateColor::UseForeground())
					.Visibility_Lambda([]()
					{
						return GetDefault<UMounteaAdvancedInventorySettingsEditor>()->bDisplayEditorButtonText
							&& !GetDefault<UEditorStyleSettings>()->bUseSmallToolBarIcons ? EVisibility::Visible : EVisibility::Collapsed;
					})
				]
			]
		];
	};
	auto separator = [&bar]()
	{
		bar->AddSlot()
		.AutoWidth()
		.Padding(8.f, 4.f)
		[
			SNew(SSeparator)
			.SeparatorImage(FAppStyle::GetBrush("Separator"))
			.Thickness(1.f)
			.Orientation(Orient_Vertical)
		];
	};
	addButton(newLabel, newTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Add"), Actions.Create, true);
	addButton(saveLabel, saveTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Save"), Actions.Save, Actions.CanSave);
	addButton(saveAllLabel, saveAllTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.SaveMultiple"), Actions.SaveAll, Actions.CanSaveAll);
	separator();
	addButton(importLabel, importTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Import"), Actions.Import, true);
	addButton(LOCTEXT("ReimportAll", "Reimport All"), reimportTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.ReimportAll"), Actions.ReimportAll, true);
	addButton(exportLabel, exportTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Export"), Actions.Export, true);
	separator();
	addButton(closeLabel, closeTooltip, FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Close"), Actions.Close, true);
	separator();
	addButton(LOCTEXT("Help", "Show Tutorial"), LOCTEXT("HelpTip", "Show a quick tutorial explaining how to work with this editor."), FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Tutorial"), Actions.Help, true);
	separator();
	bar->AddSlot()
	.FillWidth(1.f)
	[
		SNullWidget::NullWidget
	];
	bar->AddSlot()
	.AutoWidth()
	.Padding(5.f)
	[
		SNew(SBox)
		.WidthOverride(300.f)
		[
			Search
		]
	];
	return SNew(SBorder)
		.VAlign(VAlign_Center)
		.BorderImage(FAppStyle::GetBrush("AssetEditorToolbar.Background"))
		.Padding(4.f, 4.f, 0.f, 4.f)
		[
			bar
		];
}

TSharedRef<SWidget> MounteaInventoryEditorLayout::MakeBrowserDetails(TSharedRef<SWidget> Browser, TSharedRef<SWidget> Details,
	TAttribute<float> BrowserMinimum, TAttribute<float> DetailsMinimum)
{
	return SNew(SSplitter)
		.Orientation(Orient_Horizontal)
		.PhysicalSplitterHandleSize(1.f)
		+ SSplitter::Slot()
		.Value(0.3f)
		.MinSize(BrowserMinimum)
		[
			SNew(SBorder)
			.Padding(4.f)
			.BorderImage(FAppStyle::GetBrush("Brushes.Background"))
			[
				Browser
			]
		]
		+ SSplitter::Slot()
		.Value(0.7f)
		.MinSize(DetailsMinimum)
		[
			Details
		];
}

TSharedRef<SWidget> MounteaInventoryEditorLayout::MakeLayout(TSharedRef<SWidget> Toolbar, TSharedRef<SWidget> Content)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.MinHeight(36.f)
		[
			Toolbar
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			Content
		];
}

TSharedRef<SWidget> MounteaInventoryEditorLayout::MakeHelpModal(TWeakPtr<SWidget> Owner, TSharedRef<SWidget> Help, FOnClicked OnClose)
{
	auto ownerSize = [Owner]()
	{
		const TSharedPtr<SWidget> pinned = Owner.Pin();
		return pinned.IsValid() ? pinned->GetCachedGeometry().GetLocalSize() * 0.8f : FVector2D::ZeroVector;
	};

	return SNew(SBox)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f))
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride_Lambda([ownerSize]()
				{
					return ownerSize().X;
				})
				.HeightOverride_Lambda([ownerSize]()
				{
					return ownerSize().Y;
				})
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("ToolPanel.DarkGroupBorder"))
					.BorderBackgroundColor(FAppStyle::GetSlateColor("DefaultForeground"))
					.Padding(0)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							Help
						]
						+ SOverlay::Slot()
						.HAlign(HAlign_Right)
						.VAlign(VAlign_Top)
						.Padding(0)
						[
							SNew(SButton)
							.ButtonStyle(FAppStyle::Get(), "SimpleButton")
							.ContentPadding(FMargin(2))
							.RenderTransformPivot(FVector2f(1.f, 1.f))
							.RenderTransform(FSlateRenderTransform(FVector2f(25.f, 0.f)))
							.OnClicked(OnClose)
							[
								SNew(SImage)
								.Image(FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.Close"))
								.ColorAndOpacity(FSlateColor::UseForeground())
								.DesiredSizeOverride(FVector2D(16, 16))
							]
						]
					]
				]
			]
		];
}

bool MounteaInventoryEditorLayout::PickImportFolder(const FText& Title, TSharedRef<SWidget> Owner, FString& OutFolder)
{
	FString folder = TEXT("/Game");
	bool accepted = false;
	TSharedRef<SWindow> window = SNew(SWindow)
		.Title(Title)
		.ClientSize(FVector2D(500, 450))
		.SupportsMinimize(false)
		.SupportsMaximize(false);
	TWeakPtr<SWindow> weakWindow = window;
	FPathPickerConfig config;
	config.DefaultPath = folder;
	config.bAllowReadOnlyFolders = false;
	config.OnPathSelected = FOnPathSelected::CreateLambda([&folder](const FString& Path)
	{
		folder = Path;
	});
	window->SetContent(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser").Get().CreatePathPicker(config)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Right)
		.Padding(8.f)
		[
			SNew(SButton)
			.Text(LOCTEXT("ImportHere", "Import Here"))
			.OnClicked_Lambda([&accepted, weakWindow]()
			{
				accepted = true;

				if (auto pinned = weakWindow.Pin())
					pinned->RequestDestroyWindow();

				return FReply::Handled();
			})
		]
	);
	FSlateApplication::Get().AddModalWindow(window, FSlateApplication::Get().FindWidgetWindow(Owner));

	if (accepted)
		OutFolder = folder;

	return accepted;
}
#undef LOCTEXT_NAMESPACE
