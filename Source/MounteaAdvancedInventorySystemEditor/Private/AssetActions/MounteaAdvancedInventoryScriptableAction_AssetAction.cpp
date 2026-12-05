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

#include "MounteaAdvancedInventoryScriptableAction_AssetAction.h"

#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Definitions/MounteaAdvancedInventoryEditorBaseTypes.h"

#define LOCTEXT_NAMESPACE "MounteaAdvancedInventoryScriptableAction"

FMounteaAdvancedInventoryScriptableAction_AssetAction::FMounteaAdvancedInventoryScriptableAction_AssetAction()
{
}

FText FMounteaAdvancedInventoryScriptableAction_AssetAction::GetName() const
{
	return LOCTEXT("MounteaAdvancedInventoryScriptableAction_Name", "Mountea Scriptable Action");
}

FColor FMounteaAdvancedInventoryScriptableAction_AssetAction::GetTypeColor() const
{
	return FColor::Purple;
}

UClass* FMounteaAdvancedInventoryScriptableAction_AssetAction::GetSupportedClass() const
{
	return UMounteaInventoryScriptableAction::StaticClass();
}

uint32 FMounteaAdvancedInventoryScriptableAction_AssetAction::GetCategories()
{
	if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
		return FAssetToolsModule::GetModule().Get().FindAdvancedAssetCategory(FName("MounteaAdvancedInventorySystem"));

	return EAssetTypeCategories::Misc;
}

const TArray<FText>& FMounteaAdvancedInventoryScriptableAction_AssetAction::GetSubMenus() const
{
	static const TArray<FText> assetTypeActionSubMenu
	{
		MounteaAdvancedInventoryBaseTypes::AssetActionsMenuEntry
	};
	return assetTypeActionSubMenu;
}

#undef LOCTEXT_NAMESPACE
