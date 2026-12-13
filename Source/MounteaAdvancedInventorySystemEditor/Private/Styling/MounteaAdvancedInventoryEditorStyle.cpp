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

#include "MounteaAdvancedInventoryEditorStyle.h"

#include "Interfaces/IPluginManager.h"
#include "Styling/SlateStyleRegistry.h"

#define IMAGE_BRUSH( RelativePath, ... ) FSlateImageBrush( StyleSet->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define BOX_BRUSH( RelativePath, ... ) FSlateBoxBrush( StyleSet->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define BORDER_BRUSH( RelativePath, ... ) FSlateBorderBrush( StyleSet->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define SVG_BRUSH( RelativePath, ... ) FSlateVectorImageBrush( StyleSet->RootToContentDir( RelativePath, TEXT(".svg") ), __VA_ARGS__ )
#define SVG_BRUSH_TINT( RelativePath, Size, Tint ) FSlateVectorImageBrush( StyleSet->RootToContentDir( RelativePath, TEXT(".svg") ), Size, Tint )
#define DEFAULT_FONT(...) FCoreStyle::GetDefaultFontStyle(__VA_ARGS__)

TSharedPtr<FSlateStyleSet> FMounteaAdvancedInventoryEditorStyle::StyleSet = nullptr;

void FMounteaAdvancedInventoryEditorStyle::Create()
{
	const FVector2D Icon12x12(12.0f, 12.0f);
	const FVector2D Icon14x14(14.0f, 14.0f);
	const FVector2D Icon16x16(16.0f, 16.0f);
	const FVector2D Icon24x24(24.0f, 24.0f);
	const FVector2D Icon40x40(40.0f, 40.0f);
	(void)Icon14x14;
	(void)Icon24x24;
	
	StyleSet = MakeShareable(new FSlateStyleSet(GetAppStyleSetName()));
	StyleSet->SetContentRoot(IPluginManager::Get().FindPlugin("MounteaAdvancedInventorySystem")->GetBaseDir() / TEXT("Resources"));

	StyleSet->Set("MAISStyleSet.MounteaLogo", new IMAGE_BRUSH(TEXT("Mountea_Logo"), Icon40x40));

	StyleSet->Set("MAISStyleSet.K2Node_ValidateIcon", new SVG_BRUSH_TINT(TEXT("WebIcons/shield-check"), Icon40x40, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.K2Node_SetterIcon", new SVG_BRUSH_TINT(TEXT("WebIcons/sunrise"), Icon40x40, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.K2Node_GetterIcon", new SVG_BRUSH_TINT(TEXT("WebIcons/sunset"), Icon40x40, FLinearColor::White));

	StyleSet->Set("MAISStyleSet.Help", new SVG_BRUSH_TINT(TEXT("WebIcons/message-circle-question-mark"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.ContentBrowserHelp", new SVG_BRUSH(TEXT("Help/ContentBrowserHelp"), Icon16x16));

	StyleSet->Set("MAISStyleSet.Dialoguer", new IMAGE_BRUSH(TEXT("Dialoguer_Icon"), Icon40x40));
	StyleSet->Set("MAISStyleSet.Launcher", new IMAGE_BRUSH(TEXT("MPLIcon"), Icon40x40));
	StyleSet->Set("MAISStyleSet.InventoryManager", new IMAGE_BRUSH(TEXT("MounteaInventoryManager_Icon"), Icon40x40));
	StyleSet->Set("MAISStyleSet.Builder", new IMAGE_BRUSH(TEXT("unreal_builder"), Icon40x40));

	StyleSet->Set("MAISStyleSet.Wiki", new SVG_BRUSH_TINT(TEXT("WebIcons/book-open-text"), Icon40x40, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Youtube", new SVG_BRUSH_TINT(TEXT("WebIcons/brand-youtube"), Icon12x12, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Settings", new SVG_BRUSH_TINT(TEXT("WebIcons/settings"), Icon12x12, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Config", new SVG_BRUSH_TINT(TEXT("WebIcons/settings-2"), Icon12x12, FLinearColor::White));

	StyleSet->Set("MAISStyleSet.Level", new SVG_BRUSH_TINT(TEXT("WebIcons/mountain-snow"), Icon40x40, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Folder", new SVG_BRUSH_TINT(TEXT("WebIcons/folder-open"), Icon40x40, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.FolderOpen", new SVG_BRUSH_TINT(TEXT("WebIcons/folder-open"), Icon16x16, FLinearColor::White));

	StyleSet->Set("MAISStyleSet.Import", new SVG_BRUSH_TINT(TEXT("WebIcons/import"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.ReimportAll", new SVG_BRUSH_TINT(TEXT("WebIcons/refresh-cw"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Dependencies", new SVG_BRUSH_TINT(TEXT("WebIcons/link-2"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Delete", new SVG_BRUSH_TINT(TEXT("WebIcons/trash-2"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Add", new SVG_BRUSH_TINT(TEXT("WebIcons/plus"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Duplicate", new SVG_BRUSH_TINT(TEXT("WebIcons/copy-plus"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Export", new SVG_BRUSH_TINT(TEXT("WebIcons/export"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Close", new SVG_BRUSH_TINT(TEXT("WebIcons/x"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.SaveMultiple", new SVG_BRUSH_TINT(TEXT("WebIcons/save-all"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Save", new SVG_BRUSH_TINT(TEXT("WebIcons/save"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.Tutorial", new SVG_BRUSH_TINT(TEXT("WebIcons/graduation-cap"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.AutoSetup", new SVG_BRUSH_TINT(TEXT("WebIcons/sparkles-2"), Icon40x40, FLinearColor::White));
	
	StyleSet->Set("MAISStyleSet.Success", new SVG_BRUSH_TINT(TEXT("WebIcons/rosette-discount-check"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#90D5FF"))));
	StyleSet->Set("MAISStyleSet.Warning", new SVG_BRUSH_TINT(TEXT("WebIcons/alert-triangle"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#FFB343"))));
	StyleSet->Set("MAISStyleSet.Error", new SVG_BRUSH_TINT(TEXT("WebIcons/exclamation-circle"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#F92C30"))));
	StyleSet->Set("MAISStyleSet.Success.Filled", new SVG_BRUSH_TINT(TEXT("WebIcons/rosette-discount-check_filled"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#90D5FF"))));
	StyleSet->Set("MAISStyleSet.Warning.Filled", new SVG_BRUSH_TINT(TEXT("WebIcons/alert-triangle_filled"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#FFB343"))));
	StyleSet->Set("MAISStyleSet.Error.Filled", new SVG_BRUSH_TINT(TEXT("WebIcons/exclamation-circle_filled"), Icon16x16, FLinearColor::FromSRGBColor(FColor::FromHex("#F92C30"))));
	
	StyleSet->Set("MAISStyleSet.TemplatesEditor",  new SVG_BRUSH_TINT(TEXT("WebIcons/template"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.CraftingRecipesEditor", new SVG_BRUSH_TINT(TEXT("WebIcons/hammer"), Icon16x16, FLinearColor::White));
	StyleSet->Set("MAISStyleSet.LoadoutsEditor", new SVG_BRUSH_TINT(TEXT("WebIcons/backpack"), Icon16x16, FLinearColor::White));

	StyleSet->Set("MAISStyleSet.InventorySystemIcon", new IMAGE_BRUSH(TEXT("InventorySystem_Icon"), Icon16x16));

	const FLinearColor RowBackgroundColor	= FLinearColor(0.1f, 0.1f, 0.1f, 1.0f);
	const FLinearColor RowHoverColor	= FLinearColor(0.25f, 0.25f, 0.25f, 1.0f);
	const FLinearColor ActiveColor	= FLinearColor(0.10f, 0.35f, 0.65f, 1.f);
	const FLinearColor InactiveColor	= FLinearColor(0.10f, 0.1f, 0.1f, 0.2f);
	const FLinearColor DropIndicatorColor = FLinearColor(0.5f, 0.6f, 1.0f, 1.0f);

	constexpr float CornerRadiusMd = 6.0f;
	constexpr float CornerRadiusSm = 4.0f;
	
	FSlateRoundedBoxBrush* RoundedBrush = new FSlateRoundedBoxBrush(
		FLinearColor::Transparent,
		CornerRadiusSm
	);
	{
		RoundedBrush->DrawAs = ESlateBrushDrawType::RoundedBox;
		RoundedBrush->OutlineSettings.Width = 1.0f;
		RoundedBrush->OutlineSettings.Color = FLinearColor(1,1,1,0.3f);
		StyleSet->Set("MAISStyleSet.RoundedBorder", RoundedBrush);
	}

	FTableRowStyle TemplatesRowStyle = FAppStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.Row");
	{
		TemplatesRowStyle.SetEvenRowBackgroundBrush(FSlateRoundedBoxBrush(RowBackgroundColor, CornerRadiusSm));
		TemplatesRowStyle.SetEvenRowBackgroundHoveredBrush(FSlateRoundedBoxBrush(RowHoverColor, CornerRadiusSm));

		TemplatesRowStyle.SetOddRowBackgroundBrush(FSlateRoundedBoxBrush(RowBackgroundColor, CornerRadiusSm));
		TemplatesRowStyle.SetOddRowBackgroundHoveredBrush(FSlateRoundedBoxBrush(RowHoverColor, CornerRadiusSm));

		TemplatesRowStyle.SetSelectorFocusedBrush(FSlateRoundedBoxBrush(RowHoverColor, CornerRadiusSm));
		
		TemplatesRowStyle.SetActiveBrush(FSlateRoundedBoxBrush(ActiveColor, CornerRadiusSm));
		TemplatesRowStyle.SetInactiveBrush(FSlateRoundedBoxBrush(InactiveColor, CornerRadiusSm));
		TemplatesRowStyle.SetActiveHoveredBrush(FSlateRoundedBoxBrush(ActiveColor, CornerRadiusSm));
		TemplatesRowStyle.SetInactiveHoveredBrush(FSlateRoundedBoxBrush(InactiveColor, CornerRadiusSm));
		
		TemplatesRowStyle.SetUseParentRowBrush(false);
		
		TemplatesRowStyle.SetParentRowBackgroundBrush(FSlateRoundedBoxBrush(RowBackgroundColor, CornerRadiusSm));
		TemplatesRowStyle.SetParentRowBackgroundHoveredBrush(FSlateRoundedBoxBrush(RowHoverColor, CornerRadiusSm));
		
		TemplatesRowStyle.SetTextColor(FSlateColor::UseForeground());
		TemplatesRowStyle.SetSelectedTextColor(FSlateColor::UseForeground());
		
		TemplatesRowStyle.SetDropIndicator_Above(FSlateRoundedBoxBrush(DropIndicatorColor, 0.f));
		TemplatesRowStyle.SetDropIndicator_Onto(FSlateRoundedBoxBrush(DropIndicatorColor, 0.f));
		TemplatesRowStyle.SetDropIndicator_Below(FSlateRoundedBoxBrush(DropIndicatorColor, 0.f));
		
		TemplatesRowStyle.SetActiveHighlightedBrush(FSlateRoundedBoxBrush(ActiveColor, CornerRadiusSm));
		TemplatesRowStyle.SetInactiveHighlightedBrush(FSlateRoundedBoxBrush(InactiveColor, CornerRadiusSm));

		StyleSet->Set("MAISStyleSet.TemplateTableRow", TemplatesRowStyle);
	}

	FTableViewStyle TemplatesViewStyle = FAppStyle::Get().GetWidgetStyle<FTableViewStyle>("TableView");
	{
		TemplatesViewStyle.SetBackgroundBrush(FSlateRoundedBoxBrush(RowBackgroundColor, CornerRadiusSm));
	
		StyleSet->Set("MAISStyleSet.TemplateTableView", TemplatesViewStyle);
	}

	const FLinearColor TemplateItemNormal = FLinearColor(FColor::FromHex(TEXT("FFB81200")));
	const FLinearColor TemplateItemHovered = FLinearColor(FColor::FromHex(TEXT("FFB81240")));
	const FLinearColor TemplateItemSelected = FLinearColor(FColor::FromHex(TEXT("FFB81280")));
	const FLinearColor TemplateItemSelectedHovered = FLinearColor(FColor::FromHex(TEXT("FFB812BF")));

	StyleSet->Set("MAISStyleSet.TemplateItem.Normal", 
		new FSlateRoundedBoxBrush(TemplateItemNormal, CornerRadiusSm));

	StyleSet->Set("MAISStyleSet.TemplateItem.Hovered", 
		new FSlateRoundedBoxBrush(TemplateItemHovered, CornerRadiusSm));

	StyleSet->Set("MAISStyleSet.TemplateItem.Selected", 
		new FSlateRoundedBoxBrush(TemplateItemSelected, CornerRadiusSm));

	StyleSet->Set("MAISStyleSet.TemplateItem.SelectedHovered", 
		new FSlateRoundedBoxBrush(TemplateItemSelectedHovered, CornerRadiusSm));
	
	FTableRowStyle CustomTableRowStyle = FTableRowStyle()
		.SetEvenRowBackgroundBrush(FSlateNoResource())
		.SetOddRowBackgroundBrush(FSlateNoResource())
		.SetEvenRowBackgroundHoveredBrush(FSlateNoResource())
		.SetOddRowBackgroundHoveredBrush(FSlateNoResource())
		.SetSelectorFocusedBrush(FSlateNoResource())
		.SetActiveBrush(FSlateNoResource())
		.SetActiveHoveredBrush(FSlateNoResource())
		.SetInactiveBrush(FSlateNoResource())
		.SetInactiveHoveredBrush(FSlateNoResource())
		.SetTextColor(FSlateColor::UseForeground())
		.SetSelectedTextColor(FSlateColor::UseForeground());

	StyleSet->Set("MAISStyleSet.CustomTableRow", CustomTableRowStyle);
}

void FMounteaAdvancedInventoryEditorStyle::Initialize()
{
	if (!StyleSet.IsValid() )
	{
		Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleSet.Get());

		StyleSet->SetParentStyleName(FAppStyle::GetAppStyleSetName());
	}
}

void FMounteaAdvancedInventoryEditorStyle::Shutdown()
{
	if (!StyleSet.IsValid())
		return;

	FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet.Get());
	ensure(StyleSet.IsUnique());
	StyleSet.Reset();
}
