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

#include "Editor/SMounteaLoadoutsEditor.h"
#include "Editor/MounteaItemTemplatesEditorHelp.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutConfig.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutItem.h"
#include "Settings/MounteaAdvancedInventorySettingsEditor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "IDetailsView.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SOverlay.h"

namespace MounteaLoadoutsEditorTest
{
	/** In-memory loadout asset visible to the asset registry; never written to disk. */
	struct FLoadoutAsset
	{
		UMounteaAdvancedInventoryLoadoutConfig* Loadout = nullptr;

		FLoadoutAsset()
		{
			const FString packageName = TEXT("/Game/MounteaInventoryTests/Loadouts/") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT("/LoadoutEditorTest");
			UPackage* package = CreatePackage(*packageName);
			Loadout = NewObject<UMounteaAdvancedInventoryLoadoutConfig>(package, TEXT("LoadoutEditorTest"), RF_Public | RF_Standalone | RF_Transactional);
			auto* item = NewObject<UMounteaAdvancedInventoryLoadoutItem>(Loadout, NAME_None, RF_Transactional);
			item->Guid = FGuid::NewGuid();
			item->BaseQuantity = 3;
			Loadout->Items.Add(item);
			FAssetRegistryModule::AssetCreated(Loadout);
			package->SetDirtyFlag(false);
		}

		~FLoadoutAsset()
		{
			if (!IsValid(Loadout)) return;
			FAssetRegistryModule::AssetDeleted(Loadout);
			Loadout->GetPackage()->SetDirtyFlag(false);
			Loadout->ClearFlags(RF_Public | RF_Standalone);
			Loadout->MarkAsGarbage();
		}
	};

	TSharedPtr<FMounteaLoadoutTreeItem> FindRoot(const TArray<TSharedPtr<FMounteaLoadoutTreeItem>>& Roots, const UMounteaAdvancedInventoryLoadoutConfig* Loadout)
	{
		for (const auto& root : Roots)
			if (root->Loadout.Get() == Loadout) return root;
		return nullptr;
	}

	bool DetailsShow(const TSharedPtr<IDetailsView>& Details, const UObject* Object)
	{
		const auto selected = Details->GetSelectedObjects();
		return selected.Num() == 1 && selected[0].Get() == Object;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaLoadoutsEditorLifecycleTest,
	"Mountea.InventorySystemEditor.Loadouts.EditorLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMounteaLoadoutsEditorLifecycleTest::RunTest(const FString& Parameters)
{
	if (!GEditor || !FSlateApplication::IsInitialized()) { AddError(TEXT("An initialized editor and Slate are required.")); return false; }
	using namespace MounteaLoadoutsEditorTest;
	FLoadoutAsset fixture;
	UMounteaAdvancedInventoryLoadoutConfig* loadout = fixture.Loadout;
	{
		const auto editor = SNew(SMounteaLoadoutsEditor);
		auto root = FindRoot(editor->Roots, loadout);
		if (!TestTrue(TEXT("Loadout asset is a browser group"), root.IsValid())) return false;
		TestEqual(TEXT("Loadout items are the group's children"), root->Children.Num(), 1);
		TestEqual(TEXT("Editor opens with empty details"), editor->Details->GetSelectedObjects().Num(), 0);

		editor->Tree->SetSelection(root, ESelectInfo::Direct);
		TestTrue(TEXT("Selecting a group shows its loadout"), DetailsShow(editor->Details, loadout));

		editor->AddLoadoutItem(loadout);
		if (!TestEqual(TEXT("Add puts an item into its loadout"), loadout->Items.Num(), 2)) return false;
		UMounteaAdvancedInventoryLoadoutItem* added = loadout->Items[1];
		TestTrue(TEXT("New item is owned by its loadout"), added->GetOuter() == loadout);
		TestTrue(TEXT("New item has an identity"), added->Guid.IsValid());
		TestTrue(TEXT("New item supports undo"), added->HasAnyFlags(RF_Transactional));
		TestTrue(TEXT("New item is shown in details"), DetailsShow(editor->Details, added));
		TestTrue(TEXT("Adding an item dirties the loadout"), loadout->GetPackage()->IsDirty());
		root = FindRoot(editor->Roots, loadout);
		TestEqual(TEXT("Browser lists the new item"), root->Children.Num(), 2);

		added->BaseQuantity = 5;
		editor->DuplicateLoadoutItem(added);
		if (!TestEqual(TEXT("Duplicate adds an item"), loadout->Items.Num(), 3)) return false;
		UMounteaAdvancedInventoryLoadoutItem* copy = loadout->Items[2];
		TestTrue(TEXT("Duplicate is placed after its source"), copy != added && loadout->Items[1] == added);
		TestTrue(TEXT("Duplicate receives a distinct GUID"), copy->Guid.IsValid() && copy->Guid != added->Guid);
		TestEqual(TEXT("Duplicate keeps item data"), copy->BaseQuantity, 5);
		TestTrue(TEXT("Duplicate is owned by the loadout"), copy->GetOuter() == loadout);
		TestTrue(TEXT("Duplicate is shown in details"), DetailsShow(editor->Details, copy));

		editor->DeleteLoadoutItem(copy);
		TestEqual(TEXT("Delete removes the item"), loadout->Items.Num(), 2);
		TestFalse(TEXT("Deleted item is gone from its loadout"), loadout->Items.Contains(copy));
		TestTrue(TEXT("Delete shows the owning loadout"), DetailsShow(editor->Details, loadout));
		TestTrue(TEXT("Delete can be undone"), GEditor->UndoTransaction());
		TestTrue(TEXT("Undo restores the deleted item"), loadout->Items.Contains(copy));
		TestEqual(TEXT("Undo refreshes the browser"), FindRoot(editor->Roots, loadout)->Children.Num(), 3);

		editor->SearchText = TEXT("Qty 3");
		editor->RefreshLoadouts();
		root = FindRoot(editor->Roots, loadout);
		if (TestTrue(TEXT("Item search keeps the owning group"), root.IsValid()))
			TestEqual(TEXT("Item search lists only matching items"), root->Children.Num(), 1);
		editor->SearchText = TEXT("LoadoutEditorTest");
		editor->RefreshLoadouts();
		root = FindRoot(editor->Roots, loadout);
		if (TestTrue(TEXT("Loadout search finds the group"), root.IsValid()))
			TestEqual(TEXT("Loadout search keeps all items"), root->Children.Num(), 3);
		TestEqual(TEXT("Unnamed loadout is labelled by its asset name"), SMounteaLoadoutsEditor::LoadoutLabel(loadout).ToString(), FString(TEXT("LoadoutEditorTest")));
		loadout->LoadoutName = FText::FromString(TEXT("Wanderer Kit"));
		TestEqual(TEXT("Named loadout is labelled by its name"), SMounteaLoadoutsEditor::LoadoutLabel(loadout).ToString(), FString(TEXT("Wanderer Kit")));
		editor->SearchText = TEXT("Wanderer");
		editor->RefreshLoadouts();
		TestTrue(TEXT("Search matches the loadout name"), FindRoot(editor->Roots, loadout).IsValid());
		editor->SearchText = FGuid::NewGuid().ToString();
		editor->RefreshLoadouts();
		TestFalse(TEXT("Unmatched search hides the group"), FindRoot(editor->Roots, loadout).IsValid());
		editor->SearchText.Reset();
		editor->RefreshLoadouts();

		editor->SelectObject(added);
		editor->RefreshLoadouts();
		TestTrue(TEXT("Refresh keeps the selected item"), DetailsShow(editor->Details, added));
		TestEqual(TEXT("Selected item marks one loadout for save"), editor->SelectedLoadouts().Num(), 1);
		TestTrue(TEXT("Modified loadout is listed for Save All"), editor->DirtyLoadouts().Contains(loadout));

		editor->CloseSelection();
		TestEqual(TEXT("Close clears the browser selection"), editor->Tree->GetSelectedItems().Num(), 0);
		TestEqual(TEXT("Close clears details"), editor->Details->GetSelectedObjects().Num(), 0);
	}

	loadout->SetSourceFilePath(TEXT("C:/Exports/Wanderer.mntealoadout"));
	auto* duplicate = DuplicateObject<UMounteaAdvancedInventoryLoadoutConfig>(loadout, GetTransientPackage());
	TestTrue(TEXT("Duplicated loadout gets a new GUID"), duplicate->Guid != loadout->Guid);
	TestTrue(TEXT("Duplicated loadout is not marked as imported"), duplicate->GetSourceFilePath().IsEmpty());

	if (TestEqual(TEXT("Duplicated loadout keeps its items"), duplicate->Items.Num(), loadout->Items.Num()))
	{
		for (int32 index = 0; index < duplicate->Items.Num(); ++index)
		{
			TestTrue(TEXT("Duplicated item belongs to the copy"), duplicate->Items[index]->GetOuter() == duplicate);
			TestTrue(TEXT("Duplicated item gets a new GUID"), duplicate->Items[index]->Guid != loadout->Items[index]->Guid);
		}
	}

	duplicate->MarkAsGarbage();
	GEditor->ResetTransaction(NSLOCTEXT("MounteaLoadoutsEditorTest", "Reset", "Loadouts editor test cleanup"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaLoadoutsHelpTest,
	"Mountea.InventorySystemEditor.Loadouts.HtmlTutorial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMounteaLoadoutsHelpTest::RunTest(const FString& Parameters)
{
	if (!GEditor || !FSlateApplication::IsInitialized()) return false;
	const auto* settings = GetDefault<UMounteaAdvancedInventorySettingsEditor>();
	TestEqual(TEXT("Three loadout tutorial defaults"), settings->EditorLoadoutPages.Num(), 3);
	for (int32 pageId = 0; pageId < 3; ++pageId)
	{
		const auto* page = settings->EditorLoadoutPages.Find(pageId);
		if (!TestNotNull(TEXT("Loadout page is configured"), page)) return false;
		TestTrue(TEXT("Default loadout page exists"), FPaths::FileExists(page->PageFile.FilePath));
	}
	const auto editor = SNew(SMounteaLoadoutsEditor);
	for (int32 cycle = 0; cycle < 2; ++cycle)
	{
		TestTrue(TEXT("Help opens"), editor->ShowHelp().IsEventHandled());
		if (!TestTrue(TEXT("Uses shared HTML tutorial widget"), editor->HelpWidget.IsValid())) return false;
		TestEqual(TEXT("Overlay adds one modal"), editor->RootOverlay->GetNumWidgets(), 2);
		TestEqual(TEXT("Loadout navigation has only loadout pages"), editor->HelpWidget->Pages.Num(), 3);
		TestEqual(TEXT("Loadout-specific HTML path"), editor->HelpWidget->GetHtmlPath(0), settings->EditorLoadoutPages[0].PageFile.FilePath);
		const auto help = editor->HelpWidget;
		editor->ShowHelp();
		TestTrue(TEXT("Repeated open retains current tutorial"), editor->HelpWidget == help);
		TestEqual(TEXT("Repeated open adds no second modal"), editor->RootOverlay->GetNumWidgets(), 2);
		editor->OnCloseHelp();
		TestFalse(TEXT("Close releases browser widget"), editor->HelpWidget.IsValid());
		TestFalse(TEXT("Close releases modal container"), editor->HelpModalContent.IsValid());
		TestEqual(TEXT("Close restores editor overlay"), editor->RootOverlay->GetNumWidgets(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaLoadoutsRegisteredTabTest,
	"Mountea.InventorySystemEditor.Loadouts.RegisteredTab",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMounteaLoadoutsRegisteredTabTest::RunTest(const FString& Parameters)
{
	if (!GEditor || !FSlateApplication::IsInitialized()) { AddError(TEXT("An initialized editor and Slate are required.")); return false; }
	const auto tab = FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("MounteaLoadoutsEditor")));
	if (!TestTrue(TEXT("The module's registered loadouts tab opens"), tab.IsValid())) return false;
	TestEqual(TEXT("Registered tab hosts the native loadouts editor"), tab->GetContent()->GetType(), FName(TEXT("SMounteaLoadoutsEditor")));
	if (tab->GetContent()->GetType() == FName(TEXT("SMounteaLoadoutsEditor")))
		TestTrue(TEXT("A clean loadouts editor allows closing"), StaticCastSharedRef<SMounteaLoadoutsEditor>(tab->GetContent())->CanCloseEditor());
	// Closing the last tab of a floating window crashes under -nullrhi (GetRestoredDimensions); only close with a real RHI.
	if (FApp::CanEverRender())
		TestTrue(TEXT("A clean loadouts tab closes through its registered close handler"), tab->RequestCloseTab());
	return true;
}

#endif
