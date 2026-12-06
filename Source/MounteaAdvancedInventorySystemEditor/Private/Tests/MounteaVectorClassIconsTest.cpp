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

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "ClassIconFinder.h"
#include "Engine/Blueprint.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Styling/ISlateStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateIconFinder.h"
#include "Styling/SlateStyleRegistry.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaVectorClassIconsTest,
	"Mountea.InventorySystemEditor.Style.VectorClassIcons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaVectorClassIconsTest::RunTest(const FString& Parameters)
{
	const ISlateStyle* style = FSlateStyleRegistry::FindSlateStyle(TEXT("MounteaAdvancedInventorySet"));
	const TSharedPtr<IPlugin> plugin = IPluginManager::Get().FindPlugin(TEXT("MounteaAdvancedInventorySystem"));

	if (!TestNotNull(TEXT("Editor class style is registered"), style) ||
		!TestTrue(TEXT("Inventory plugin is available"), plugin.IsValid()))
		return false;

	const FString iconDirectory = plugin->GetBaseDir() / TEXT("Resources/ClassIcons");
	TArray<FString> files;
	IFileManager::Get().FindFiles(files, *(iconDirectory / TEXT("*.svg")), true, false);
	TestEqual(TEXT("All approved SVGs are installed"), files.Num(), 38);

	const TMap<FString, FString> structTypes =
	{
		{ TEXT("InventoryCategoryIcon"), TEXT("InventoryCategory") },
		{ TEXT("InventoryRarityIcon"), TEXT("InventoryRarity") },
		{ TEXT("ItemDataIcon"), TEXT("InventoryItemData") },
		{ TEXT("PayloadConfigIcon"), TEXT("MounteaJsonObjectDefinition") },
		{ TEXT("ThemeConfigIcon"), TEXT("MounteaThemeCategoryIcons") }
	};

	for (const FString& filename : files)
	{
		const FString resourceStem = FPaths::GetBaseFilename(filename);
		const FString* structType = structTypes.Find(resourceStem);
		const FString& typeName = structType ? *structType : resourceStem;
		const FString typePath = TEXT("/Script/MounteaAdvancedInventorySystem.") + typeName;
		const UStruct* reflectedType = FindObject<UStruct>(nullptr, *typePath);

		if (!TestNotNull(*typePath, reflectedType))
			continue;

		const FString expectedPath = FPaths::ConvertRelativePathToFull(iconDirectory / filename);

		for (const TCHAR* prefix : { TEXT("ClassIcon"), TEXT("ClassThumbnail") })
		{
			const FString key = FString::Printf(TEXT("%s.%s"), prefix, *typeName);
			const FSlateBrush* brush = style->GetOptionalBrush(*key, nullptr, nullptr);

			if (!TestNotNull(*FString::Printf(TEXT("%s is registered"), *key), brush))
				continue;

			TestEqual(*FString::Printf(TEXT("%s uses vector artwork"), *key), brush->GetImageType(), ESlateBrushImageType::Vector);
			const double expectedSize = FCString::Strcmp(prefix, TEXT("ClassIcon")) == 0 ? 16.0 : 128.0;
			TestEqual(*FString::Printf(TEXT("%s width"), *key), static_cast<double>(brush->GetImageSize().X), expectedSize);
			TestEqual(*FString::Printf(TEXT("%s height"), *key), static_cast<double>(brush->GetImageSize().Y), expectedSize);
			TestTrue(*FString::Printf(TEXT("%s uses its approved resource path"), *key), FPaths::IsSamePath(FPaths::ConvertRelativePathToFull(brush->GetResourceName().ToString()), expectedPath));

			const FSlateBrush* resolvedBrush = FSlateIconFinder::FindCustomIconForClass(reflectedType, prefix).GetOptionalIcon();
			TestTrue(*FString::Printf(TEXT("%s resolves through reflected lookup"), *key), resolvedBrush == brush);
		}
	}

	const TMap<FString, FString> blueprintParents =
	{
		{ TEXT("BP_ItemAction_Drop"), TEXT("MounteaSelectableInventoryItemAction") },
		{ TEXT("BP_ItemAction_ProcessDrop"), TEXT("MounteaCallbackInventoryItemAction") }
	};

	for (const auto& entry : blueprintParents)
	{
		const FString assetPath = TEXT("/MounteaAdvancedInventorySystem/Data/ItemActions/Drop/") + entry.Key + TEXT(".") + entry.Key;
		UBlueprint* blueprint = LoadObject<UBlueprint>(nullptr, *assetPath);

		if (!TestNotNull(*assetPath, blueprint))
			continue;

		const UClass* iconClass = FClassIconFinder::GetIconClassForBlueprint(blueprint);

		for (const TCHAR* prefix : { TEXT("ClassIcon"), TEXT("ClassThumbnail") })
		{
			const FString key = FString::Printf(TEXT("%s.%s"), prefix, *entry.Value);
			const FSlateBrush* parentBrush = style->GetOptionalBrush(*key, nullptr, nullptr);
			const FSlateBrush* childBrush = FSlateIconFinder::FindCustomIconForClass(iconClass, prefix).GetOptionalIcon();
			TestTrue(*FString::Printf(TEXT("%s inherits %s"), *entry.Key, *key), parentBrush && parentBrush == childBrush);
		}
	}

	return true;
}

#endif
