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

#pragma once

#include "CoreMinimal.h"
#include "EditorUndoClient.h"
#include "UObject/GCObject.h"
#include "Misc/NotifyHook.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/STreeView.h"

class IDetailsView;
class SOverlay;
class SMounteaItemTemplatesEditorHelp;
class SSearchBox;
class UMounteaAdvancedInventoryLoadoutConfig;
class UMounteaAdvancedInventoryLoadoutItem;
struct FAssetData;

/** A loadout config row (Item unset) or one of its instanced loadout item rows. */
struct FMounteaLoadoutTreeItem
{
	TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout;
	TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> Item;
	TArray<TSharedPtr<FMounteaLoadoutTreeItem>> Children;
};

/**
 * Native loadout authoring with the shared toolbar and browser/details layout.
 * Loadout configs are the tree groups; their instanced loadout items are the children.
 */
class SMounteaLoadoutsEditor : public SCompoundWidget, public FNotifyHook, public FEditorUndoClient, public FGCObject
{
public:
	SLATE_BEGIN_ARGS(SMounteaLoadoutsEditor)
	{
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SMounteaLoadoutsEditor() override;
	bool CanCloseEditor();
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
	virtual FString GetReferencerName() const override
	{
		return TEXT("SMounteaLoadoutsEditor");
	}

	virtual void NotifyPostChange(const FPropertyChangedEvent& Event, FProperty* Property) override;
	virtual void PostUndo(bool bSuccess) override;
	virtual void PostRedo(bool bSuccess) override
	{
		PostUndo(bSuccess);
	}

private:
	friend class FMounteaLoadoutsEditorLifecycleTest;
	friend class FMounteaLoadoutsHelpTest;
	friend class FMounteaLoadoutsRegisteredTabTest;
	using FTreeItem = TSharedPtr<FMounteaLoadoutTreeItem>;

	static FText LoadoutLabel(const UMounteaAdvancedInventoryLoadoutConfig* Loadout);
	static FText ItemLabel(const UMounteaAdvancedInventoryLoadoutItem* Item);
	static FString ItemSummary(const UMounteaAdvancedInventoryLoadoutItem* Item);
	static UObject* RowObject(const FTreeItem& Row);

	TSharedRef<SWidget> CreateToolbar();
	TSharedRef<ITableRow> GenerateRow(FTreeItem Item, const TSharedRef<STableViewBase>& Owner);
	void GetLoadoutChildren(FTreeItem Item, TArray<FTreeItem>& Children) const;
	void SelectionChanged(FTreeItem Item, ESelectInfo::Type Type);
	void RefreshLoadouts();
	void SelectObject(UObject* Object);
	void RequestRefresh();
	void OnAssetChanged(const FAssetData& Asset);
	void OnAssetRenamed(const FAssetData& Asset, const FString& OldPath);
	EActiveTimerReturnType DeferredRefresh(double Time, float Delta);
	void OnObjectChanged(UObject* Object, FPropertyChangedEvent& Event);
	TArray<UMounteaAdvancedInventoryLoadoutConfig*> SelectedLoadouts() const;
	TArray<UMounteaAdvancedInventoryLoadoutConfig*> DirtyLoadouts() const;
	bool SaveLoadouts(const TArray<UMounteaAdvancedInventoryLoadoutConfig*>& ToSave);
	FReply NewLoadout();
	FReply DuplicateLoadout(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout);
	FReply DeleteLoadout(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout);
	FReply AddLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutConfig> Loadout);
	FReply SaveCurrent();
	FReply SaveAll();
	FReply CloseSelection();
	FReply ImportLoadouts();
	FReply ReimportAll();
	FReply ExportLoadouts();
	FReply ShowHelp();
	FReply OnCloseHelp();
	FReply DuplicateLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> Item);
	FReply DeleteLoadoutItem(TWeakObjectPtr<UMounteaAdvancedInventoryLoadoutItem> Item);

	TSharedPtr<SOverlay> RootOverlay;
	TSharedPtr<SWidget> HelpModalContent;
	TSharedPtr<SMounteaItemTemplatesEditorHelp> HelpWidget;
	TSharedPtr<IDetailsView> Details;
	TSharedPtr<SSearchBox> Search;
	TSharedPtr<STreeView<FTreeItem>> Tree;
	TArray<FTreeItem> Roots;
	TArray<TObjectPtr<UMounteaAdvancedInventoryLoadoutConfig>> Loadouts;
	FString SearchText;
	TSet<FString> CollapsedLoadouts;
	bool bRefreshing = false;
	bool bRefreshPending = false;
	FDelegateHandle AddedHandle, RemovedHandle, UpdatedHandle, RenamedHandle, ChangedHandle;
};
