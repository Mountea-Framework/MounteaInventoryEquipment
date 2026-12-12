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

#include "MounteaInventoryDropConfig_AssetAction.h"

#include "AssetToolsModule.h"
#include "Definitions/MounteaAdvancedInventoryEditorBaseTypes.h"
#include "Modules/ModuleManager.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"

#define LOCTEXT_NAMESPACE "MounteaInventoryDropConfig_AssetAction"

FMounteaInventoryDropConfig_AssetAction::FMounteaInventoryDropConfig_AssetAction()
{
}

FText FMounteaInventoryDropConfig_AssetAction::GetName() const
{
	return LOCTEXT("MounteaInventoryDropConfig_AssetAction", "Mountea Inventory Drop Config");
}

FColor FMounteaInventoryDropConfig_AssetAction::GetTypeColor() const
{
	return FColor::Orange;
}

UClass* FMounteaInventoryDropConfig_AssetAction::GetSupportedClass() const
{
	return UMounteaInventoryDropConfig::StaticClass();
}

uint32 FMounteaInventoryDropConfig_AssetAction::GetCategories()
{
	if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
		return FAssetToolsModule::GetModule().Get().FindAdvancedAssetCategory(FName("MounteaAdvancedInventorySystem"));

	return EAssetTypeCategories::Misc;
}

const TArray<FText>& FMounteaInventoryDropConfig_AssetAction::GetSubMenus() const
{
	static const TArray<FText> assetTypeActionSubMenu
	{
		MounteaAdvancedInventoryBaseTypes::ConfigurationMenuEntry
	};

	return assetTypeActionSubMenu;
}

#undef LOCTEXT_NAMESPACE
