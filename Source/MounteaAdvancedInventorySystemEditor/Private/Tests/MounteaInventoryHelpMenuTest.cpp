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

#include "AssetToolsModule.h"
#include "Factories/MounteaInventoryHelp_Factory.h"
#include "HAL/PlatformProcess.h"
#include "IAssetTools.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateIconFinder.h"
#include "Templates/UnrealTemplate.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaInventoryHelpMenuTest,
	"Mountea.InventorySystemEditor.Menus.ContentBrowserHelp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaInventoryHelpMenuTest::RunTest(const FString& Parameters)
{
	const IAssetTools& assetTools = FAssetToolsModule::GetModule().Get();
	const auto* menuFactory = GetDefault<UMounteaInventoryHelp_Factory>();
	const auto inventoryCategory = assetTools.FindAdvancedAssetCategory(TEXT("MounteaAdvancedInventorySystem"));

	TestTrue(TEXT("Content Browser includes the shortcut"), assetTools.GetNewAssetFactories().Contains(menuFactory));
	TestTrue(TEXT("Shortcut belongs only to Inventory & Equipment"), inventoryCategory != EAssetTypeCategories::Misc && menuFactory->GetMenuCategories() == inventoryCategory);
	TestTrue(TEXT("Shortcut is at the category root"), menuFactory->GetMenuCategorySubMenus().IsEmpty());
	TestFalse(TEXT("Shortcut cannot create assets"), menuFactory->CanCreateNew());

	const FName icon = menuFactory->GetNewAssetIconOverride();
	TestEqual(TEXT("Shortcut uses its dedicated icon"), icon, FName(TEXT("MAISStyleSet.ContentBrowserHelp")));
	const FSlateBrush* brush = FSlateIconFinder::FindIcon(icon).GetOptionalIcon();

	if (TestNotNull(TEXT("Help brush resolves in the editor"), brush))
	{
		const FString path = brush->GetResourceName().ToString();
		TestEqual(TEXT("Help uses vector artwork"), brush->GetImageType(), ESlateBrushImageType::Vector);
		TestEqual(TEXT("Help uses the field guide artwork"), FPaths::GetCleanFilename(path), FString(TEXT("ContentBrowserHelp.svg")));
		TestTrue(TEXT("Field guide SVG is installed"), FPaths::FileExists(path));
	}

	TestEqual(TEXT("Both Content Browser styles use the Help icon"), menuFactory->GetNewAssetThumbnailOverride(), icon);

	TArray<FString> requestedUrls;
	const auto captureUrl = decltype(FCoreDelegates::ShouldLaunchUrl)::CreateLambda([&requestedUrls](const TCHAR* Url)
	{
		requestedUrls.Emplace(Url);
		return false;
	});
	TGuardValue captureUrlGuard(FCoreDelegates::ShouldLaunchUrl, captureUrl);
#if PLATFORM_WINDOWS
	// Windows can intercept launches before ShouldLaunchUrl is consulted.
	TGuardValue platformOverrideGuard(FPlatformProcess::LaunchURLOverrideDelegate, FLaunchURLOverride());
#endif
	auto* factory = NewObject<UMounteaInventoryHelp_Factory>();
	TestFalse(TEXT("Selecting HELP ends the creation flow before naming a package"), factory->ConfigureProperties());

	if (TestEqual(TEXT("Selecting HELP requests one URL"), requestedUrls.Num(), 1))
		TestEqual(TEXT("HELP opens the Inventory & Equipment overview"), requestedUrls[0], FString(TEXT("https://mountea.tools/docs/advancedinventoryequipmentsystem/overview/")));

	return true;
}

#endif
