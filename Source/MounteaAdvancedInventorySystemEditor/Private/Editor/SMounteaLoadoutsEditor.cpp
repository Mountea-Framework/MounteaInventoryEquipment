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

#include "Editor/SMounteaLoadoutsEditor.h"
#include "Editor/MounteaInventoryEditorLayout.h"
#include "Editor/MounteaItemTemplatesEditorHelp.h"
#include "Editor/STemplateTreeItemRow.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutConfig.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutItem.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Helpers/MounteaEditorNotificationHelpers.h"
#include "Helpers/MounteaInventoryReimportHelpers.h"
#include "Settings/MounteaAdvancedInventorySettingsEditor.h"
#include "Statics/MounteaAdvancedInventoryLoadoutEditorStatics.h"
#include "Factories/MounteaAdvancedInventoryLoadoutConfig_Factory.h"
#include "AssetToolsModule.h"
#include "ObjectTools.h"
#include "Misc/PackageName.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "ScopedTransaction.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "SMounteaLoadoutsEditor"

FText SMounteaLoadoutsEditor::LoadoutLabel(const UMounteaAdvancedInventoryLoadoutConfig* Loadout)
{
	if (!Loadout)
		return LOCTEXT("InvalidLoadout", "Invalid loadout");

	// Matches export: the asset name stands in for an empty loadout name.
	return Loadout->LoadoutName.IsEmpty() ? FText::FromString(Loadout->GetName()) : Loadout->LoadoutName;
}

FText SMounteaLoadoutsEditor::ItemLabel(const UMounteaAdvancedInventoryLoadoutItem* Item)
{
	if (!Item)
		return LOCTEXT("InvalidItem", "Invalid item");

	if (!Item->ItemTemplate)
		return LOCTEXT("EmptyItem", "Empty item");

	if (Item->ItemTemplate->DisplayName.IsEmpty())
		return FText::FromString(Item->ItemTemplate->GetName());

	return Item->ItemTemplate->DisplayName;
}

FString SMounteaLoadoutsEditor::ItemSummary(const UMounteaAdvancedInventoryLoadoutItem* Item)
{
	if (!Item)
		return FString();

	FString summary = Item->bUseRandomQuantity
		? FString::Printf(TEXT("Qty %d-%d"), Item->RandomRange.X, Item->RandomRange.Y)
		: FString::Printf(TEXT("Qty %d"), Item->BaseQuantity);

	if (!Item->EquipmentSlot.IsNone())
		summary += FString::Printf(TEXT(" | Slot %s"), *Item->EquipmentSlot.ToString());

	if (Item->bAutomaticallyEquip)
		summary += TEXT(" | Auto-equip");

	return summary;
}

UObject* SMounteaLoadoutsEditor::RowObject(const FTreeItem& Row)
{
	if (!Row.IsValid())
		return nullptr;

	if (Row->Item.IsValid())
		return Row->Item.Get();

	return Row->Loadout.Get();
}

void SMounteaLoadoutsEditor::Construct(const FArguments& InArgs)
{
	FDetailsViewArgs args;
	args.bUpdatesFromSelection = false;
	args.bLockable = false;
	args.bAllowSearch = true;
	args.bShowOptions = false;
	args.bShowPropertyMatrixButton = false;
	args.bHideSelectionTip = true;
	args.NotifyHook = this;
	Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(args);

	TSharedRef<SWidget> browser = SAssignNew(Tree, STreeView<FTreeItem>)
		.TreeItemsSource(&Roots)
		.SelectionMode(ESelectionMode::Multi)
		.OnGenerateRow(this, &SMounteaLoadoutsEditor::GenerateRow)
		.OnGetChildren(this, &SMounteaLoadoutsEditor::GetLoadoutChildren)
		.OnSelectionChanged(this, &SMounteaLoadoutsEditor::SelectionChanged)
		.OnExpansionChanged_Lambda([this](FTreeItem Item, bool Expanded)
		{
			if (bRefreshing || !Item.IsValid() || Item->Item.IsValid() || !Item->Loadout.IsValid())
				return;

			if (Expanded)
				CollapsedLoadouts.Remove(Item->Loadout->GetPathName());
			else
				CollapsedLoadouts.Add(Item->Loadout->GetPathName());
		});

	TSharedRef<SWidget> editorLayout = MounteaInventoryEditorLayout::MakeLayout(this->CreateToolbar(),
		MounteaInventoryEditorLayout::MakeBrowserDetails(browser, this->Details.ToSharedRef(),
			TAttribute<float>::CreateLambda([this]()
			{
				return this->GetCachedGeometry().GetLocalSize().X * 0.20f;
			}),
			TAttribute<float>::CreateLambda([this]()
			{
				return this->GetCachedGeometry().GetLocalSize().X * 0.50f;
			})));

	ChildSlot
	[
		SAssignNew(this->RootOverlay, SOverlay)
		+ SOverlay::Slot()
		[
			editorLayout
		]
	];

	auto& registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	AddedHandle = registry.OnAssetAdded().AddSP(this, &SMounteaLoadoutsEditor::OnAssetChanged);
	RemovedHandle = registry.OnAssetRemoved().AddSP(this, &SMounteaLoadoutsEditor::OnAssetChanged);
	UpdatedHandle = registry.OnAssetUpdated().AddSP(this, &SMounteaLoadoutsEditor::OnAssetChanged);
	RenamedHandle = registry.OnAssetRenamed().AddSP(this, &SMounteaLoadoutsEditor::OnAssetRenamed);
	ChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &SMounteaLoadoutsEditor::OnObjectChanged);
	GEditor->RegisterForUndo(this);
	this->RefreshLoadouts();
}

SMounteaLoadoutsEditor::~SMounteaLoadoutsEditor()
{
	if (auto* module = FModuleManager::GetModulePtr<FAssetRegistryModule>("AssetRegistry"))
	{
		auto& registry = module->Get();
		registry.OnAssetAdded().Remove(AddedHandle);
		registry.OnAssetRemoved().Remove(RemovedHandle);
		registry.OnAssetUpdated().Remove(UpdatedHandle);
		registry.OnAssetRenamed().Remove(RenamedHandle);
	}

	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ChangedHandle);

	if (GEditor)
		GEditor->UnregisterForUndo(this);

	if (Details)
		Details->SetObject(nullptr);
}

void SMounteaLoadoutsEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObjects(Loadouts);
}

TSharedRef<SWidget> SMounteaLoadoutsEditor::CreateToolbar()
{
	FMounteaInventoryEditorToolbarActions actions;
	actions.Create = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::NewLoadout);
	actions.Save = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::SaveCurrent);
	actions.SaveAll = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::SaveAll);
	actions.Import = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::ImportLoadouts);
	actions.ReimportAll = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::ReimportAll);
	actions.Export = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::ExportLoadouts);
	actions.Close = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::CloseSelection);
	actions.Help = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::ShowHelp);
	actions.CanSave = TAttribute<bool>::CreateLambda([this]()
	{
		for (const UMounteaAdvancedInventoryLoadoutConfig* loadout : SelectedLoadouts())
		{
			if (loadout->GetPackage()->IsDirty())
				return true;
		}

		return false;
	});
	actions.CanSaveAll = TAttribute<bool>::CreateLambda([this]()
	{
		return !DirtyLoadouts().IsEmpty();
	});

	return MounteaInventoryEditorLayout::MakeToolbar(actions,
		SAssignNew(Search, SSearchBox)
		.HintText(LOCTEXT("Search", "Search loadouts, items, slots..."))
		.OnTextChanged_Lambda([this](const FText& Text)
		{
			SearchText = Text.ToString();
			RefreshLoadouts();
		}), EMounteaInventoryEditorToolbarContext::Loadout);
}

void SMounteaLoadoutsEditor::RefreshLoadouts()
{
	TGuardValue<bool> guard(bRefreshing, true);

	TArray<UObject*> selected;
	for (const FTreeItem& row : Tree->GetSelectedItems())
	{
		if (UObject* object = RowObject(row))
			selected.Add(object);
	}

	TArray<FAssetData> assets;
	auto& registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	registry.GetAssetsByClass(UMounteaAdvancedInventoryLoadoutConfig::StaticClass()->GetClassPathName(), assets, true);

	Loadouts.Reset();
	for (const FAssetData& asset : assets)
	{
		auto* loadout = Cast<UMounteaAdvancedInventoryLoadoutConfig>(asset.GetAsset());

		if (!loadout || loadout->HasAnyFlags(RF_Transient))
			continue;

		loadout->SetFlags(RF_Transactional);
		for (UMounteaAdvancedInventoryLoadoutItem* item : loadout->Items)
		{
			if (item)
				item->SetFlags(RF_Transactional);
		}

		Loadouts.Add(loadout);
	}

	Loadouts.Sort([](const UMounteaAdvancedInventoryLoadoutConfig& A, const UMounteaAdvancedInventoryLoadoutConfig& B)
	{
		return LoadoutLabel(&A).ToString() < LoadoutLabel(&B).ToString();
	});

	Roots.Reset();
	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : Loadouts)
	{
		const FString loadoutText = LoadoutLabel(loadout).ToString() + TEXT(" ") + loadout->GetPathName() + TEXT(" ") +
			loadout->Guid.ToString() + TEXT(" ") + loadout->LoadoutDescription.ToString();
		// A matching loadout keeps all its items; otherwise only matching items keep their loadout visible.
		const bool loadoutMatches = SearchText.IsEmpty() || loadoutText.Contains(SearchText);
		FTreeItem root = MakeShared<FMounteaLoadoutTreeItem>();
		root->Loadout = loadout;

		for (UMounteaAdvancedInventoryLoadoutItem* item : loadout->Items)
		{
			if (!item)
				continue;

			const FString itemText = ItemLabel(item).ToString() + TEXT(" ") + ItemSummary(item) + TEXT(" ") + item->Guid.ToString();

			if (!loadoutMatches && !itemText.Contains(SearchText))
				continue;

			FTreeItem row = MakeShared<FMounteaLoadoutTreeItem>();
			row->Loadout = loadout;
			row->Item = item;
			root->Children.Add(row);
		}

		if (loadoutMatches || !root->Children.IsEmpty())
			Roots.Add(root);
	}

	Tree->RequestTreeRefresh();
	Tree->ClearSelection();

	TArray<UObject*> restored;
	for (const FTreeItem& root : Roots)
	{
		Tree->SetItemExpansion(root, !CollapsedLoadouts.Contains(root->Loadout->GetPathName()));

		if (selected.Contains(RowObject(root)))
		{
			Tree->SetItemSelection(root, true, ESelectInfo::Direct);
			restored.Add(RowObject(root));
		}

		for (const FTreeItem& child : root->Children)
		{
			if (selected.Contains(RowObject(child)))
			{
				Tree->SetItemSelection(child, true, ESelectInfo::Direct);
				restored.Add(RowObject(child));
			}
		}
	}

	TArray<UObject*> shown;
	for (const TWeakObjectPtr<UObject>& object : Details->GetSelectedObjects())
	{
		if (object.IsValid())
			shown.Add(object.Get());
	}

	// Rebuilding the details view on every property refresh would reset its scroll and expansion.
	if (shown != restored)
		Details->SetObjects(restored);
}

void SMounteaLoadoutsEditor::SelectObject(UObject* Object)
{
	TGuardValue<bool> guard(bRefreshing, true);
	Tree->ClearSelection();
	Details->SetObject(Object);

	for (const FTreeItem& root : Roots)
	{
		if (RowObject(root) == Object)
		{
			Tree->SetSelection(root, ESelectInfo::Direct);
			return;
		}

		for (const FTreeItem& child : root->Children)
		{
			if (RowObject(child) == Object)
			{
				Tree->SetItemExpansion(root, true);
				Tree->SetSelection(child, ESelectInfo::Direct);
				return;
			}
		}
	}
}

void SMounteaLoadoutsEditor::GetLoadoutChildren(FTreeItem Item, TArray<FTreeItem>& Children) const
{
	if (Item)
		Children = Item->Children;
}

void SMounteaLoadoutsEditor::SelectionChanged(FTreeItem Item, ESelectInfo::Type Type)
{
	if (bRefreshing)
		return;

	TArray<UObject*> selection;
	for (const FTreeItem& selected : Tree->GetSelectedItems())
	{
		if (UObject* object = RowObject(selected))
			selection.Add(object);
	}

	Details->SetObjects(selection);
}

TSharedRef<ITableRow> SMounteaLoadoutsEditor::GenerateRow(FTreeItem Item, const TSharedRef<STableViewBase>& Owner)
{
	using SLoadoutTreeItemRow = SMounteaInventoryTreeItemRow<FTreeItem>;

	if (!Item.IsValid() || !Item->Loadout.IsValid())
		return SNew(SLoadoutTreeItemRow, Owner)
		[
			SNullWidget::NullWidget
		];

	const TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> loadout = Item->Loadout;
	const TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> item = Item->Item;
	FMounteaInventoryAssetRowPresentation presentation;
	presentation.IsSelected = TAttribute<bool>::CreateLambda([this, Item]()
	{
		return Tree.IsValid() && Tree->IsItemSelected(Item);
	});
	presentation.Select = FOnClicked::CreateLambda([this, Item]()
	{
		return MounteaInventoryTreeRows::SelectItem(Tree, Item, Roots);
	});
	presentation.Locate = FOnClicked::CreateLambda([loadout]()
	{
		return MounteaInventoryTreeRows::LocateAsset(loadout.Get());
	});

	if (!item.IsValid())
	{
		presentation.Add = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::AddLoadoutItem, loadout);
		presentation.Duplicate = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::DuplicateLoadout, loadout);
		presentation.Delete = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::DeleteLoadout, loadout);
		presentation.Name = TAttribute<FText>::CreateLambda([loadout]()
		{
			if (!loadout.IsValid())
				return FText::GetEmpty();

			return MounteaInventoryTreeRows::DisplayName(LoadoutLabel(loadout.Get()), loadout->GetPackage()->IsDirty());
		});
		presentation.Tooltip = FText::FromString(loadout->GetPathName());
		presentation.AssetPath = FString::Printf(TEXT("%s | %d items"), *MounteaInventoryTreeRows::AssetPath(loadout.Get()), loadout->Items.Num());
		presentation.NameColor = TAttribute<FSlateColor>::CreateLambda([loadout]()
		{
			if (loadout.IsValid() && loadout->GetPackage()->IsDirty())
				return FSlateColor(FLinearColor(1.f, 0.7f, 0.7f));

			return FSlateColor::UseForeground();
		});

		return SNew(SLoadoutTreeItemRow, Owner)
			.Padding(FMargin(4, 2))
			[
				MounteaInventoryTreeRows::MakeAssetContent(presentation)
			];
	}

	presentation.Name = TAttribute<FText>::CreateLambda([item]()
	{
		return MounteaInventoryTreeRows::DisplayName(ItemLabel(item.Get()), false);
	});
	presentation.Tooltip = FText::FromString(item->Guid.ToString(EGuidFormats::DigitsWithHyphens));
	presentation.AssetPath = ItemSummary(item.Get());
	presentation.NameColor = TAttribute<FSlateColor>::CreateLambda([item]()
	{
		if (item.IsValid() && item->ItemTemplate)
			return FSlateColor::UseForeground();

		return FSlateColor::UseSubduedForeground();
	});
	presentation.Duplicate = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::DuplicateLoadoutItem, item);
	presentation.Delete = FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::DeleteLoadoutItem, item);

	return SNew(SLoadoutTreeItemRow, Owner)
		.Padding(FMargin(4, 2))
		[
			MounteaInventoryTreeRows::MakeAssetContent(presentation)
		];
}

void SMounteaLoadoutsEditor::RequestRefresh()
{
	if (bRefreshPending)
		return;

	bRefreshPending = true;
	RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SMounteaLoadoutsEditor::DeferredRefresh));
}

void SMounteaLoadoutsEditor::OnAssetChanged(const FAssetData& Asset)
{
	if (Asset.AssetClassPath == UMounteaAdvancedInventoryLoadoutConfig::StaticClass()->GetClassPathName())
		RequestRefresh();
}

void SMounteaLoadoutsEditor::OnAssetRenamed(const FAssetData& Asset, const FString& OldPath)
{
	OnAssetChanged(Asset);
}

EActiveTimerReturnType SMounteaLoadoutsEditor::DeferredRefresh(double Time, float Delta)
{
	bRefreshPending = false;
	RefreshLoadouts();
	return EActiveTimerReturnType::Stop;
}

void SMounteaLoadoutsEditor::OnObjectChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (!Object || Event.ChangeType == EPropertyChangeType::Interactive)
		return;

	auto* loadout = Cast<UMounteaAdvancedInventoryLoadoutConfig>(Object);

	if (!loadout)
		loadout = Object->GetTypedOuter<UMounteaAdvancedInventoryLoadoutConfig>();

	if (loadout && Loadouts.Contains(loadout))
		RequestRefresh();
}

void SMounteaLoadoutsEditor::NotifyPostChange(const FPropertyChangedEvent& Event, FProperty* Property)
{
	Tree->RequestTreeRefresh();
}

void SMounteaLoadoutsEditor::PostUndo(bool bSuccess)
{
	if (!bSuccess)
		return;

	RefreshLoadouts();
	Details->ForceRefresh();
}

TArray<UMounteaAdvancedInventoryLoadoutConfig*> SMounteaLoadoutsEditor::SelectedLoadouts() const
{
	TArray<UMounteaAdvancedInventoryLoadoutConfig*> selected;
	for (const FTreeItem& row : Tree->GetSelectedItems())
	{
		if (row->Loadout.IsValid())
			selected.AddUnique(row->Loadout.Get());
	}

	return selected;
}

TArray<UMounteaAdvancedInventoryLoadoutConfig*> SMounteaLoadoutsEditor::DirtyLoadouts() const
{
	TArray<UMounteaAdvancedInventoryLoadoutConfig*> dirty;
	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : Loadouts)
	{
		if (IsValid(loadout) && loadout->GetPackage()->IsDirty())
			dirty.Add(loadout);
	}

	return dirty;
}

bool SMounteaLoadoutsEditor::CanCloseEditor()
{
	if (DirtyLoadouts().IsEmpty())
		return true;

	const auto answer = FMessageDialog::Open(EAppMsgType::YesNoCancel,
		LOCTEXT("ClosePrompt", "Save modified loadouts before closing? Existing assets remain dirty in the project if you choose No."));

	if (answer == EAppReturnType::No)
		return true;

	if (answer != EAppReturnType::Yes)
		return false;

	SaveAll();
	return DirtyLoadouts().IsEmpty();
}

bool SMounteaLoadoutsEditor::SaveLoadouts(const TArray<UMounteaAdvancedInventoryLoadoutConfig*>& ToSave)
{
	TArray<UPackage*> packages;
	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : ToSave)
	{
		packages.AddUnique(loadout->GetPackage());
	}

	if (packages.IsEmpty())
		return true;

	const bool saved = FEditorFileUtils::PromptForCheckoutAndSave(packages, false, false) == FEditorFileUtils::PR_Success;

	if (!saved)
		FMounteaEditorNotificationHelpers::ShowNotification(TEXT("Loadouts could not be saved. Their changes remain available in the editor."), EMounteaEditorNotificationType::Error);

	RefreshLoadouts();
	return saved;
}

FReply SMounteaLoadoutsEditor::NewLoadout()
{
	auto* factory = NewObject<UMounteaAdvancedInventoryLoadoutConfigs_Factory>();
	UObject* created = FAssetToolsModule::GetModule().Get().CreateAssetWithDialog(UMounteaAdvancedInventoryLoadoutConfig::StaticClass(), factory);

	if (!created)
		return FReply::Handled();

	Search->SetText(FText::GetEmpty());
	SearchText.Reset();
	RefreshLoadouts();
	SelectObject(created);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::DuplicateLoadout(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout)
{
	UMounteaAdvancedInventoryLoadoutConfig* source = Loadout.Get();

	if (!source)
		return FReply::Handled();

	const FString packagePath = FPackageName::GetLongPackagePath(source->GetPackage()->GetName());
	UObject* copy = FAssetToolsModule::GetModule().Get().DuplicateAssetWithDialog(source->GetName() + TEXT("_Copy"), packagePath, source);

	if (!copy)
		return FReply::Handled();

	RefreshLoadouts();
	SelectObject(copy);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::DeleteLoadout(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout)
{
	UMounteaAdvancedInventoryLoadoutConfig* loadout = Loadout.Get();

	if (!loadout)
		return FReply::Handled();

	// Drop this editor's own references first, or the delete dialog reports the loadout as still in use.
	CloseSelection();
	Loadouts.Remove(loadout);
	ObjectTools::DeleteObjects({ loadout });
	RefreshLoadouts();
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::AddLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout)
{
	UMounteaAdvancedInventoryLoadoutConfig* loadout = Loadout.Get();

	if (!loadout)
		return FReply::Handled();

	UMounteaAdvancedInventoryLoadoutItem* item = nullptr;
	{
		const FScopedTransaction transaction(LOCTEXT("AddItemTransaction", "Add loadout item"));
		loadout->Modify();
		item = NewObject<UMounteaAdvancedInventoryLoadoutItem>(loadout, NAME_None, RF_Transactional);
		item->Guid = FGuid::NewGuid();
		loadout->Items.Add(item);
	}

	Search->SetText(FText::GetEmpty());
	SearchText.Reset();
	RefreshLoadouts();
	SelectObject(item);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::DuplicateLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> Item)
{
	UMounteaAdvancedInventoryLoadoutItem* source = Item.Get();
	auto* loadout = source ? source->GetTypedOuter<UMounteaAdvancedInventoryLoadoutConfig>() : nullptr;

	if (!loadout)
		return FReply::Handled();

	UMounteaAdvancedInventoryLoadoutItem* copy = nullptr;
	{
		const FScopedTransaction transaction(LOCTEXT("DuplicateItemTransaction", "Duplicate loadout item"));
		loadout->Modify();
		copy = DuplicateObject<UMounteaAdvancedInventoryLoadoutItem>(source, loadout);
		copy->SetFlags(RF_Transactional);
		const int32 index = loadout->Items.Find(source);
		loadout->Items.Insert(copy, index == INDEX_NONE ? loadout->Items.Num() : index + 1);
	}

	RefreshLoadouts();
	SelectObject(copy);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::DeleteLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> Item)
{
	UMounteaAdvancedInventoryLoadoutItem* source = Item.Get();
	auto* loadout = source ? source->GetTypedOuter<UMounteaAdvancedInventoryLoadoutConfig>() : nullptr;

	if (!loadout)
		return FReply::Handled();

	{
		const FScopedTransaction transaction(LOCTEXT("DeleteItemTransaction", "Delete loadout item"));
		loadout->Modify();
		loadout->Items.Remove(source);
	}

	RefreshLoadouts();
	SelectObject(loadout);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::SaveCurrent()
{
	SaveLoadouts(SelectedLoadouts());
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::SaveAll()
{
	SaveLoadouts(DirtyLoadouts());
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::CloseSelection()
{
	TGuardValue<bool> guard(bRefreshing, true);
	Tree->ClearSelection();
	Details->SetObject(nullptr);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::ImportLoadouts()
{
	IDesktopPlatform* desktop = FDesktopPlatformModule::Get();

	if (!desktop)
	{
		FMounteaEditorNotificationHelpers::ShowNotification(TEXT("File dialogs are unavailable."), EMounteaEditorNotificationType::Error);
		return FReply::Handled();
	}

	TArray<FString> files;
	const void* parent = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(AsShared());

	if (!desktop->OpenFileDialog(parent, TEXT("Import Loadouts"), FString(), FString(),
		TEXT("Mountea Loadouts (*.mntealoadout;*.mntealoadouts)|*.mntealoadout;*.mntealoadouts"), EFileDialogFlags::None, files) || files.IsEmpty())
		return FReply::Handled();

	if (!DirtyLoadouts().IsEmpty())
	{
		if (FMessageDialog::Open(EAppMsgType::OkCancel,
			LOCTEXT("ImportDirtyPrompt", "Import may update existing loadouts. Save all modified loadouts before importing?")) != EAppReturnType::Ok)
			return FReply::Handled();

		SaveAll();

		if (!DirtyLoadouts().IsEmpty())
			return FReply::Handled();
	}

	FString folder;

	if (!MounteaInventoryEditorLayout::PickImportFolder(LOCTEXT("ImportFolder", "Choose Loadout Import Folder"), AsShared(), folder))
		return FReply::Handled();

	TArray<UMounteaAdvancedInventoryLoadoutConfig*> imported;
	FString error;

	if (!UMounteaAdvancedInventoryLoadoutEditorStatics::ImportLoadoutsFromFilePath(files[0], folder, imported, error))
	{
		FMounteaEditorNotificationHelpers::ShowNotification(error, EMounteaEditorNotificationType::Error);
		return FReply::Handled();
	}

	RefreshLoadouts();

	if (!imported.IsEmpty())
		SelectObject(imported[0]);

	FMounteaEditorNotificationHelpers::ShowNotification(FString::Printf(TEXT("Imported %d loadouts."), imported.Num()), EMounteaEditorNotificationType::Success);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::ReimportAll()
{
	TArray<UObject*> assets;
	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : UMounteaAdvancedInventoryLoadoutEditorStatics::LoadAllExistingLoadouts())
	{
		assets.Add(loadout);
	}

	const FMounteaInventoryReimportResult result = FMounteaInventoryReimportHelpers::Reimport(assets);

	if (!result.bCancelled)
	{
		RefreshLoadouts();
		Details->ForceRefresh();
	}

	FMounteaInventoryReimportHelpers::ShowResult(result);
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::ExportLoadouts()
{
	const TArray<UMounteaAdvancedInventoryLoadoutConfig*> selected = SelectedLoadouts();

	if (selected.IsEmpty())
	{
		FMounteaEditorNotificationHelpers::ShowNotification(TEXT("Select at least one loadout to export."), EMounteaEditorNotificationType::Error);
		return FReply::Handled();
	}

	IDesktopPlatform* desktop = FDesktopPlatformModule::Get();

	if (!desktop)
	{
		FMounteaEditorNotificationHelpers::ShowNotification(TEXT("File dialogs are unavailable."), EMounteaEditorNotificationType::Error);
		return FReply::Handled();
	}

	const bool single = selected.Num() == 1;
	const FString extension = single ? TEXT("mntealoadout") : TEXT("mntealoadouts");
	const FString filter = single ? TEXT("Mountea Loadout (*.mntealoadout)|*.mntealoadout") : TEXT("Mountea Loadouts (*.mntealoadouts)|*.mntealoadouts");
	TArray<FString> files;

	if (!desktop->SaveFileDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(AsShared()), TEXT("Export Loadouts"), FString(),
		TEXT("loadouts.") + extension, filter, EFileDialogFlags::None, files) || files.IsEmpty())
		return FReply::Handled();

	FString error;

	if (!UMounteaAdvancedInventoryLoadoutEditorStatics::ExportLoadoutsToFilePath(selected, FPaths::ChangeExtension(files[0], extension), error))
		FMounteaEditorNotificationHelpers::ShowNotification(error, EMounteaEditorNotificationType::Error);
	else
		FMounteaEditorNotificationHelpers::ShowNotification(TEXT("Loadouts exported successfully."), EMounteaEditorNotificationType::Success);

	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::ShowHelp()
{
	if (HelpWidget.IsValid())
		return FReply::Handled();

	SAssignNew(HelpWidget, SMounteaItemTemplatesEditorHelp)
		.Pages(TOptional<TMap<int32, FItemTemplateEditorPageConfig>>(GetDefault<UMounteaAdvancedInventorySettingsEditor>()->EditorLoadoutPages));
	RootOverlay->AddSlot()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	[
		SAssignNew(HelpModalContent, SBox)
		[
			MounteaInventoryEditorLayout::MakeHelpModal(AsShared(), HelpWidget.ToSharedRef(),
				FOnClicked::CreateSP(this, &SMounteaLoadoutsEditor::OnCloseHelp))
		]
	];

	HelpWidget->Start();
	return FReply::Handled();
}

FReply SMounteaLoadoutsEditor::OnCloseHelp()
{
	if (RootOverlay.IsValid() && HelpModalContent.IsValid())
	{
		HelpWidget->Reset();
		HelpWidget.Reset();
		RootOverlay->RemoveSlot(HelpModalContent.ToSharedRef());
		HelpModalContent.Reset();
	}

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
