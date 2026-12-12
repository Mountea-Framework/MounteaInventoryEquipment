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

#include "MounteaInventoryHelp_Factory.h"

#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "MounteaAdvancedInventorySystemEditor.h"

#define LOCTEXT_NAMESPACE "MounteaInventoryHelpFactory"

UMounteaInventoryHelp_Factory::UMounteaInventoryHelp_Factory()
{
	// The Add menu requires a class with registered asset actions, even for a shortcut.
	this->SupportedClass = UClass::StaticClass();
	this->ImportPriority = -1;
}

bool UMounteaInventoryHelp_Factory::ShouldShowInNewMenu() const
{
	return true;
}

uint32 UMounteaInventoryHelp_Factory::GetMenuCategories() const
{
	return FAssetToolsModule::GetModule().Get().FindAdvancedAssetCategory(TEXT("MounteaAdvancedInventorySystem"));
}

FText UMounteaInventoryHelp_Factory::GetDisplayName() const
{
	return LOCTEXT("Label", "HELP");
}

FText UMounteaInventoryHelp_Factory::GetToolTip() const
{
	return LOCTEXT("ToolTip", "Open the Mountea Inventory & Equipment documentation in your browser.");
}

FName UMounteaInventoryHelp_Factory::GetNewAssetIconOverride() const
{
	return TEXT("MAISStyleSet.ContentBrowserHelp");
}

FName UMounteaInventoryHelp_Factory::GetNewAssetThumbnailOverride() const
{
	return this->GetNewAssetIconOverride();
}

bool UMounteaInventoryHelp_Factory::ConfigureProperties()
{
	FMounteaAdvancedInventorySystemEditor::OpenDocumentation();
	return false;
}

#undef LOCTEXT_NAMESPACE
