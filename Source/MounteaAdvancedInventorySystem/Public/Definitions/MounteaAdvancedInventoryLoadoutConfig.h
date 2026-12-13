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
#include "Engine/DataAsset.h"
#include "Interfaces/Data/MounteaInventoryJsonDataProvider.h"
#include "MounteaAdvancedInventoryLoadoutConfig.generated.h"

class UMounteaAdvancedInventoryLoadoutItem;

#define LOCTEXT_NAMESPACE "MounteaAdvancedInventoryLoadoutConfig"

/**
 * UMounteaAdvancedInventoryLoadoutConfig stores a predefined set of loadout entries as a data asset.
 * It defines which items should be granted by a loadout component, including per-item setup such as
 * quantity, durability, and optional equipment slot preferences.
 *
 * @see [Loadout System](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/LoadoutSystem)
 * @see UMounteaAdvancedInventoryLoadoutComponent
 * @see UMounteaAdvancedInventoryLoadoutItem
 */
UCLASS(ClassGroup=(Mountea), Blueprintable, BlueprintType, 
	meta=(DisplayName = "Mountea Loadout Configuration"))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaAdvancedInventoryLoadoutConfig : public UPrimaryDataAsset, public IMounteaInventoryJsonDataProvider
{
	GENERATED_BODY()
	
public:
	
	/**
	 * Unique identifier for this loadout asset, independent of the referenced item template GUIDs.
	 * Used by the import pipeline to match and update existing entries without loading the template.
	 */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Configuration",
		meta=(NoResetToDefault))
	FGuid Guid = FGuid::NewGuid();
	
	/**
	 * Ordered list of item entries that make up this loadout configuration.
	 *
	 * Each entry describes one item to add when the loadout is executed. Entries are instanced inline
	 * for direct editing in the asset and are consumed by UMounteaAdvancedInventoryLoadoutComponent
	 * during LoadLoadout.
	 */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadOnly, Category = "Configuration",
		Instanced,
		meta=(NoResetToDefault),
		meta=(TitleProperty="item: {DisplayName} | slot: {EquipmentSlot}"),
		meta=(ShowInnerProperties, ShowOnlyInnerProperties),
		meta=(FullyExpand=true))
	TArray<TObjectPtr<UMounteaAdvancedInventoryLoadoutItem>> Items;

	/** Localized display name. Export uses the asset name when this is empty. */
	UPROPERTY(SaveGame, EditDefaultsOnly, BlueprintReadOnly, Category = "Configuration",
		meta=(NoResetToDefault))
	FText LoadoutName;

	/**
	 * Localized description text shown for this loadout configuration.
	 *
	 * Provides human-readable context about the purpose, theme, or contents of the loadout without
	 * affecting the items granted when the loadout is applied.
	 */
	UPROPERTY(SaveGame, EditDefaultsOnly, BlueprintReadOnly, Category = "Configuration",
		meta=(NoResetToDefault),
		meta=(MultiLine))
	FText LoadoutDescription = LOCTEXT("MounteaDefaultLoadoutDescription", "Loadout Description");

protected:

	// JSON source this loadout was imported from (set automatically by the import pipeline).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Technical Data", AdvancedDisplay,
		meta=(DisplayAsJson),
		meta=(NoResetToDefault))
	FString JsonManifest;

#if WITH_EDITORONLY_DATA
	// Absolute path to the file this loadout was imported from (set automatically by the import pipeline).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Technical Data", AdvancedDisplay,
		meta=(NoResetToDefault))
	FString SourceFilePath;
#endif

public:

	virtual void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;

	// --- Json Data Provider -----
	virtual FString GetStoredJson_Implementation() const override
	{
		return GetJson();
	}

	FString GetJson() const;
	void SetJson(const FString& Json);

#if WITH_EDITOR
	FString GetSourceFilePath() const;
	void SetSourceFilePath(const FString& InPath);

	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif
};

#undef LOCTEXT_NAMESPACE
