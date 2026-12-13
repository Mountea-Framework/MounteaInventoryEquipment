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

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SButton.h"

/** Shared actions for the item, recipe and loadout editors. */
struct FMounteaInventoryEditorToolbarActions
{
	FOnClicked Create, Save, SaveAll, Import, ReimportAll, Export, Close, Help;
	TAttribute<bool> CanSave = false;
	TAttribute<bool> CanSaveAll = false;
};

enum class EMounteaInventoryEditorToolbarContext : uint8
{
	Item,
	Recipe,
	Loadout
};

namespace MounteaInventoryEditorLayout
{
	TSharedRef<SWidget> MakeToolbar(const FMounteaInventoryEditorToolbarActions& Actions, TSharedRef<SWidget> Search,
		EMounteaInventoryEditorToolbarContext Context);
	TSharedRef<SWidget> MakeBrowserDetails(TSharedRef<SWidget> Browser, TSharedRef<SWidget> Details,
		TAttribute<float> BrowserMinimum, TAttribute<float> DetailsMinimum);
	TSharedRef<SWidget> MakeLayout(TSharedRef<SWidget> Toolbar, TSharedRef<SWidget> Content);

	/** Full-editor dimmed overlay hosting a tutorial widget at 80% of the owner's size, with a close button. */
	TSharedRef<SWidget> MakeHelpModal(TWeakPtr<SWidget> Owner, TSharedRef<SWidget> Help, FOnClicked OnClose);

	/** Modal Content Browser folder picker. Returns false when the user dismisses it without choosing. */
	bool PickImportFolder(const FText& Title, TSharedRef<SWidget> Owner, FString& OutFolder);
}
