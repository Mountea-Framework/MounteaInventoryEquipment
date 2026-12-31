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

#include "Statics/MounteaAdvancedInventoryWorkspaceEditorStatics.h"

#include "Helpers/MounteaInventoryImportHelpers.h"
#include "Helpers/MounteaInventoryZipHelper.h"
#include "Statics/MounteaAdvancedInventoryItemTemplateEditorStatics.h"
#include "Statics/MounteaAdvancedInventoryLoadoutEditorStatics.h"
#include "Statics/MounteaAdvancedInventoryRecipeEditorStatics.h"

#include "Definitions/MounteaAdvancedInventoryLoadoutConfig.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutItem.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Logs/MounteaAdvancedInventoryEditorLog.h"

#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

bool UMounteaAdvancedInventoryWorkspaceEditorStatics::ImportWorkspaceFromFile(
	TArray<UMounteaInventoryItemTemplate*>& OutItems,
	TArray<UMounteaRecipeTemplate*>& OutRecipes,
	TArray<UMounteaAdvancedInventoryLoadoutConfig*>& OutLoadouts,
	FString& OutErrorMessage)
{
	const FString filePath = UMounteaAdvancedInventoryItemTemplateEditorStatics::ShowOpenFileDialog(
		TEXT("Import Workspace"),
		TEXT("Mountea Workspace File (*.mnteainventory)|*.mnteainventory")
	);

	if (filePath.IsEmpty())
	{
		OutErrorMessage = TEXT("No file selected");
		return false;
	}

	const FString targetFolder = UMounteaAdvancedInventoryItemTemplateEditorStatics::ShowContentBrowserPathPicker(
		TEXT("Select Target Root Folder for Workspace Import"),
		TEXT("/Game/")
	);

	if (targetFolder.IsEmpty())
	{
		OutErrorMessage = TEXT("No target folder selected");
		return false;
	}

	return ImportWorkspaceFromFilePath(filePath, targetFolder, OutItems, OutRecipes, OutLoadouts, OutErrorMessage);
}

bool UMounteaAdvancedInventoryWorkspaceEditorStatics::ImportWorkspaceFromFilePath(
	const FString& FilePath,
	const FString& TargetRootFolder,
	TArray<UMounteaInventoryItemTemplate*>& OutItems,
	TArray<UMounteaRecipeTemplate*>& OutRecipes,
	TArray<UMounteaAdvancedInventoryLoadoutConfig*>& OutLoadouts,
	FString& OutErrorMessage,
	int32* OutSkippedCount)
{
	OutItems.Reset();
	OutRecipes.Reset();
	OutLoadouts.Reset();

	if (OutSkippedCount)
		*OutSkippedCount = 0;

	TArray<uint8> fileBytes;

	if (!FMounteaInventoryZipHelper::LoadFileToBytes(FilePath, fileBytes))
	{
		OutErrorMessage = FString::Printf(TEXT("Failed to read file: %s"), *FilePath);
		EDITORLOG_ERROR(TEXT("[MAI-IMP-015] [Workspace Import] %s"), *OutErrorMessage);
		return false;
	}

	if (!FMounteaInventoryZipHelper::IsZipFile(fileBytes))
	{
		OutErrorMessage = TEXT("File is not a valid ZIP archive");
		EDITORLOG_ERROR(TEXT("[MAI-IMP-016] [Workspace Import] %s"), *OutErrorMessage);
		return false;
	}

	TMap<FString, FString> textFiles;
	TMap<FString, TArray<uint8>> binaryFiles;

	if (!FMounteaInventoryZipHelper::ExtractEntries(fileBytes, textFiles, binaryFiles))
	{
		OutErrorMessage = TEXT("Failed to extract ZIP entries");
		EDITORLOG_ERROR(TEXT("[MAI-IMP-017] [Workspace Import] %s"), *OutErrorMessage);
		return false;
	}

	if (const FString* manifestJson = textFiles.Find(TEXT("manifest.json")))
	{
		TSharedPtr<FJsonObject> manifestObj;
		TSharedRef<TJsonReader<>> manifestReader = TJsonReaderFactory<>::Create(*manifestJson);

		if (FJsonSerializer::Deserialize(manifestReader, manifestObj) && manifestObj.IsValid())
		{
			FString schemaVersion, exportedAt;
			manifestObj->TryGetStringField(TEXT("schemaVersion"), schemaVersion);
			manifestObj->TryGetStringField(TEXT("exportedAt"), exportedAt);
			EDITORLOG_INFO(TEXT("[MAI-IMP-018] [Workspace Import] Importing workspace (schema %s, exported %s)"), *schemaVersion, *exportedAt);
		}
	}

	// taxonomy.json's "craftingStations" array is the workspace equivalent of a per-recipe taxonomy/crafting-stations.json.
	TMap<FString, FString> stationTagByName;

	if (const FString* taxonomyJson = textFiles.Find(TEXT("taxonomy.json")))
	{
		TSharedPtr<FJsonObject> taxonomyObj;
		TSharedRef<TJsonReader<>> taxonomyReader = TJsonReaderFactory<>::Create(*taxonomyJson);

		if (FJsonSerializer::Deserialize(taxonomyReader, taxonomyObj) && taxonomyObj.IsValid())
		{
			const TArray<TSharedPtr<FJsonValue>>* craftingStations;

			if (taxonomyObj->TryGetArrayField(TEXT("craftingStations"), craftingStations))
				stationTagByName = UMounteaAdvancedInventoryRecipeEditorStatics::ParseStationTagMap(*craftingStations);
		}
		else
			EDITORLOG_WARNING(TEXT("[MAI-IMP-019] [Workspace Import] Failed to parse taxonomy.json"));
	}

	const FString itemsFolder = FPaths::Combine(TargetRootFolder, TEXT("Items"));
	const FString recipesFolder = FPaths::Combine(TargetRootFolder, TEXT("Recipes"));
	const FString loadoutsFolder = FPaths::Combine(TargetRootFolder, TEXT("Loadouts"));

	// ── Phase 1: import every item first, building a workspace-wide GUID -> template map ──

	TArray<FString> itemJsons;

	for (const auto& kv : textFiles)
		if (kv.Key.StartsWith(TEXT("items/")) && kv.Key.EndsWith(TEXT(".json")))
			itemJsons.Add(kv.Value);

	TMap<FGuid, UMounteaInventoryItemTemplate*> itemsByGuid = FMounteaInventoryImportHelpers::BuildProjectItemGuidMap();

	if (!FMounteaInventoryImportHelpers::ImportBundledItems(itemJsons, itemsFolder, FilePath, itemsByGuid, OutErrorMessage))
		return false;

	TArray<FString> skippedEntries;
	auto recordSkip = [&skippedEntries](const FString& Entry, const FString& Reason)
	{
		skippedEntries.Add(FString::Printf(TEXT("Skipped %s: %s"), *Entry,
			Reason.IsEmpty() ? TEXT("Import failed") : *Reason));
	};

	for (const FString& itemJson : itemJsons)
	{
		const FGuid itemGuid = UMounteaAdvancedInventoryItemTemplateEditorStatics::ExtractGuidFromJson(itemJson);

		if (UMounteaInventoryItemTemplate* const* found = itemsByGuid.Find(itemGuid))
			OutItems.AddUnique(*found);
		else
			recordSkip(itemGuid.ToString(), TEXT("Item GUID could not be resolved"));
	}

	TSet<FGuid> knownGuids;

	for (const auto& kv : itemsByGuid)
		knownGuids.Add(kv.Key);

	// ── Phase 2: recipes (best-effort — a malformed recipe is skipped, not fatal to the rest) ──

	TArray<UMounteaRecipeTemplate*> existingRecipes = UMounteaAdvancedInventoryRecipeEditorStatics::LoadAllExistingRecipes();

	for (const auto& kv : textFiles)
	{
		if (!kv.Key.StartsWith(TEXT("crafting/")) || !kv.Key.EndsWith(TEXT(".json")))
			continue;

		TSharedPtr<FJsonObject> recipeJson;
		TSharedRef<TJsonReader<>> recipeReader = TJsonReaderFactory<>::Create(kv.Value);

		if (!FJsonSerializer::Deserialize(recipeReader, recipeJson) || !recipeJson.IsValid())
		{
			recordSkip(kv.Key, TEXT("Failed to parse recipe JSON"));
			continue;
		}

		FString validationError;

		if (!UMounteaAdvancedInventoryRecipeEditorStatics::ValidateRecipe(recipeJson, knownGuids, validationError))
		{
			recordSkip(kv.Key, validationError);
			continue;
		}

		const FGuid recipeGuid = UMounteaAdvancedInventoryRecipeEditorStatics::ExtractGuidFromRecipeJson(kv.Value);
		UMounteaRecipeTemplate* recipe = UMounteaAdvancedInventoryRecipeEditorStatics::FindRecipeByGuid(existingRecipes, recipeGuid);

		if (recipe)
		{
			FString updateError;

			if (UMounteaAdvancedInventoryRecipeEditorStatics::UpdateExistingRecipe(recipe, recipeJson, itemsByGuid, stationTagByName, FilePath, updateError))
				OutRecipes.Add(recipe);
			else
				recordSkip(kv.Key, updateError);
		}
		else
		{
			const FString name = UMounteaAdvancedInventoryRecipeEditorStatics::ExtractNameFromRecipeJson(kv.Value);
			const FString assetName = name.IsEmpty() ? recipeGuid.ToString(EGuidFormats::Short) : name;

			FString createError;
			recipe = UMounteaAdvancedInventoryRecipeEditorStatics::CreateRecipeAsset(recipesFolder, assetName, createError);

			if (!recipe)
			{
				recordSkip(kv.Key, createError);
				continue;
			}

			FString deserError;

			if (UMounteaAdvancedInventoryRecipeEditorStatics::DeserializeRecipeFromJson(recipeJson, recipe, itemsByGuid, stationTagByName, deserError))
			{
				recipe->SetSourceFilePath(FilePath);

				if (UMounteaAdvancedInventoryRecipeEditorStatics::SaveRecipeAsset(recipe, recipe->GetOutermost()->GetName()))
					OutRecipes.Add(recipe);
				else
					recordSkip(kv.Key, FString::Printf(TEXT("Failed to save recipe asset '%s'"), *assetName));
			}
			else
				recordSkip(kv.Key, deserError);
		}
	}

	// ── Phase 3: loadouts (same best-effort treatment) ──

	TArray<UMounteaAdvancedInventoryLoadoutConfig*> existingLoadouts = UMounteaAdvancedInventoryLoadoutEditorStatics::LoadAllExistingLoadouts();

	for (const auto& kv : textFiles)
	{
		if (!kv.Key.StartsWith(TEXT("loadouts/")) || !kv.Key.EndsWith(TEXT(".json")))
			continue;

		TSharedPtr<FJsonObject> loadoutJson;
		TSharedRef<TJsonReader<>> loadoutReader = TJsonReaderFactory<>::Create(kv.Value);

		if (!FJsonSerializer::Deserialize(loadoutReader, loadoutJson) || !loadoutJson.IsValid())
		{
			recordSkip(kv.Key, TEXT("Failed to parse loadout JSON"));
			continue;
		}

		FString validationError;

		if (!UMounteaAdvancedInventoryLoadoutEditorStatics::ValidateLoadout(loadoutJson, knownGuids, validationError))
		{
			recordSkip(kv.Key, validationError);
			continue;
		}

		const FGuid loadoutGuid = UMounteaAdvancedInventoryLoadoutEditorStatics::ExtractGuidFromLoadoutJson(kv.Value);
		UMounteaAdvancedInventoryLoadoutConfig* loadout = UMounteaAdvancedInventoryLoadoutEditorStatics::FindLoadoutByGuid(existingLoadouts, loadoutGuid);

		if (loadout)
		{
			FString updateError;

			if (UMounteaAdvancedInventoryLoadoutEditorStatics::UpdateExistingLoadout(loadout, loadoutJson, itemsByGuid, FilePath, updateError))
				OutLoadouts.Add(loadout);
			else
				recordSkip(kv.Key, updateError);
		}
		else
		{
			const FString name = UMounteaAdvancedInventoryLoadoutEditorStatics::ExtractNameFromLoadoutJson(kv.Value);
			const FString assetName = name.IsEmpty() ? loadoutGuid.ToString(EGuidFormats::Short) : name;

			FString createError;
			loadout = UMounteaAdvancedInventoryLoadoutEditorStatics::CreateLoadoutAsset(loadoutsFolder, assetName, createError);

			if (!loadout)
			{
				recordSkip(kv.Key, createError);
				continue;
			}

			FString deserError;

			if (UMounteaAdvancedInventoryLoadoutEditorStatics::DeserializeLoadoutFromJson(loadoutJson, loadout, itemsByGuid, deserError))
			{
				loadout->SetSourceFilePath(FilePath);

				if (UMounteaAdvancedInventoryLoadoutEditorStatics::SaveLoadoutAsset(loadout, loadout->GetOutermost()->GetName()))
					OutLoadouts.Add(loadout);
				else
					recordSkip(kv.Key, FString::Printf(TEXT("Failed to save loadout asset '%s'"), *assetName));
			}
			else
				recordSkip(kv.Key, deserError);
		}
	}

	if (OutSkippedCount)
		*OutSkippedCount = skippedEntries.Num();

	const bool importedAny = !OutItems.IsEmpty() || !OutRecipes.IsEmpty() || !OutLoadouts.IsEmpty();

	if (!importedAny)
	{
		OutErrorMessage = TEXT("No workspace content was successfully imported");
		EDITORLOG_ERROR(TEXT("[MAI-IMP-027] [Workspace Import] %s"), *OutErrorMessage);
	}
	else if (!skippedEntries.IsEmpty())
	{
		OutErrorMessage = FString::Printf(TEXT("Workspace import - Partial Success: %d items, %d recipes, %d loadouts, %d skipped"),
			OutItems.Num(), OutRecipes.Num(), OutLoadouts.Num(), skippedEntries.Num());
		EDITORLOG_WARNING(TEXT("[MAI-IMP-028] [Workspace Import] %s"), *OutErrorMessage);
	}
	else
	{
		OutErrorMessage = FString::Printf(TEXT("Workspace import complete: %d items, %d recipes, %d loadouts"),
			OutItems.Num(), OutRecipes.Num(), OutLoadouts.Num());
		return true;
	}

	for (const FString& entry : skippedEntries)
	{
		EDITORLOG_WARNING(TEXT("[MAI-IMP-029] [Workspace Import] %s"), *entry);
		OutErrorMessage += TEXT("\n") + entry;
	}

	return importedAny;
}

bool UMounteaAdvancedInventoryWorkspaceEditorStatics::BackfillLoadoutText(
	UMounteaAdvancedInventoryLoadoutConfig& Loadout, const FJsonObject& Json)
{
	bool changed = false;
	FString name;

	if (Loadout.LoadoutName.IsEmpty() && Json.TryGetStringField(TEXT("name"), name) && !name.IsEmpty())
	{
		Loadout.LoadoutName = FText::FromString(name);
		changed = true;
	}

	const auto* defaults = GetDefault<UMounteaAdvancedInventoryLoadoutConfig>();
	const bool needsDescription = Loadout.LoadoutDescription.IsEmpty() || Loadout.LoadoutDescription.EqualTo(defaults->LoadoutDescription);
	FString description;

	if (needsDescription && Json.TryGetStringField(TEXT("desc"), description) &&
		!Loadout.LoadoutDescription.ToString().Equals(description, ESearchCase::CaseSensitive))
	{
		Loadout.LoadoutDescription = FText::FromString(description);
		changed = true;
	}

	return changed;
}

int32 UMounteaAdvancedInventoryWorkspaceEditorStatics::BackfillMissingJson()
{
	int32 filled = 0;

	const auto saveFilled = [&filled](UObject* Asset)
	{
		FString error;
		Asset->MarkPackageDirty();

		if (FMounteaInventoryImportHelpers::SaveExistingAssetPackage(Asset, error))
			++filled;
		else
			EDITORLOG_ERROR(TEXT("[MAI-IMP-020] [Json Backfill] Failed to save %s: %s"), *Asset->GetPathName(), *error);
	};

	// Items carry their own serializer, no source file needed.
	for (UMounteaInventoryItemTemplate* item : UMounteaAdvancedInventoryItemTemplateEditorStatics::LoadAllExistingTemplates())
	{
		if (IsValid(item) && item->GetJson().IsEmpty() && item->CalculateJson())
			saveFilled(item);
	}

	TMap<FGuid, UMounteaRecipeTemplate*> recipesByGuid;
	TMap<FGuid, UMounteaAdvancedInventoryLoadoutConfig*> loadoutsByGuid;
	TSet<UMounteaAdvancedInventoryLoadoutConfig*> changedLoadouts;
	TSet<FString> sources;

	for (UMounteaRecipeTemplate* recipe : UMounteaAdvancedInventoryRecipeEditorStatics::LoadAllExistingRecipes())
	{
		if (IsValid(recipe) && recipe->GetJson().IsEmpty() && !recipe->GetSourceFilePath().IsEmpty())
		{
			recipesByGuid.Add(recipe->RecipeGuid, recipe);
			sources.Add(recipe->GetSourceFilePath());
		}
	}

	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : UMounteaAdvancedInventoryLoadoutEditorStatics::LoadAllExistingLoadouts())
	{
		if (!IsValid(loadout))
			continue;

		const FString storedJson = loadout->GetJson();
		TSharedPtr<FJsonObject> manifest;

		if (!storedJson.IsEmpty() && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(storedJson), manifest) && manifest.IsValid())
		{
			if (BackfillLoadoutText(*loadout, *manifest))
				changedLoadouts.Add(loadout);
		}

		const bool missingItemJson = loadout->Items.ContainsByPredicate([](const UMounteaAdvancedInventoryLoadoutItem* Item)
		{
			return Item && Item->GetStoredJson_Implementation().IsEmpty();
		});

		if ((!manifest.IsValid() || missingItemJson) && !loadout->GetSourceFilePath().IsEmpty())
		{
			loadoutsByGuid.Add(loadout->Guid, loadout);
			sources.Add(loadout->GetSourceFilePath());
		}
	}

	const auto applyEntityJson = [&](const FString& Json)
	{
		TSharedPtr<FJsonObject> object;

		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), object) || !object.IsValid())
			return;

		FGuid guid;
		FGuid::Parse(object->GetStringField(TEXT("guid")), guid);

		const FString pretty = FMounteaInventoryImportHelpers::ToPrettyJson(object.ToSharedRef());

		if (pretty.IsEmpty())
			return;

		// Remove on match so an entity listed twice (or in two sources) is only saved once.
		UMounteaRecipeTemplate* recipe = nullptr;
		UMounteaAdvancedInventoryLoadoutConfig* loadout = nullptr;

		if (recipesByGuid.RemoveAndCopyValue(guid, recipe))
		{
			recipe->SetJson(pretty);
			saveFilled(recipe);
		}
		else if (loadoutsByGuid.RemoveAndCopyValue(guid, loadout))
		{
			loadout->SetJson(pretty);
			BackfillLoadoutText(*loadout, *object);

			// Rows and Items are created in the same order by the importer; a mismatch means the asset was edited, so leave items alone.
			const TArray<TSharedPtr<FJsonValue>>* rows = nullptr;

			if (object->TryGetArrayField(TEXT("items"), rows) && rows->Num() == loadout->Items.Num())
			{
				for (int32 index = 0; index < rows->Num(); ++index)
				{
					const TSharedPtr<FJsonObject> row = (*rows)[index]->AsObject();

					if (row.IsValid() && loadout->Items[index] && loadout->Items[index]->GetStoredJson_Implementation().IsEmpty())
						loadout->Items[index]->SetJson(FMounteaInventoryImportHelpers::ToPrettyJson(row.ToSharedRef()));
				}
			}

			changedLoadouts.Add(loadout);
		}
	};

	for (const FString& source : sources)
	{
		const FString extension = FPaths::GetExtension(source).ToLower();
		FString error;

		if (extension == TEXT("mnteainventory"))
		{
			TArray<uint8> bytes;
			TMap<FString, FString> textFiles;
			TMap<FString, TArray<uint8>> binaryFiles;

			if (FMounteaInventoryZipHelper::LoadFileToBytes(source, bytes) && FMounteaInventoryZipHelper::ExtractEntries(bytes, textFiles, binaryFiles))
			{
				for (const TPair<FString, FString>& entry : textFiles)
				{
					if (entry.Key.EndsWith(TEXT(".json")) && (entry.Key.StartsWith(TEXT("crafting/")) || entry.Key.StartsWith(TEXT("loadouts/"))))
						applyEntityJson(entry.Value);
				}
			}
			else
				EDITORLOG_WARNING(TEXT("[MAI-IMP-021] [Json Backfill] Cannot read source: %s"), *source);

			continue;
		}

		const bool isRecipe = extension == TEXT("mntearecipe") || extension == TEXT("mntearecipes");
		const bool isLoadout = extension == TEXT("mntealoadout") || extension == TEXT("mntealoadouts");

		if (!isRecipe && !isLoadout)
			continue;

		TArray<TArray<uint8>> archives;

		if (!FMounteaInventoryZipHelper::ReadEntityArchives(source, isRecipe ? TEXT("mntearecipe") : TEXT("mntealoadout"),
			isRecipe ? TEXT("mntearecipes") : TEXT("mntealoadouts"), archives, error))
		{
			EDITORLOG_WARNING(TEXT("[MAI-IMP-022] [Json Backfill] Cannot read source %s: %s"), *source, *error);
			continue;
		}

		for (const TArray<uint8>& archive : archives)
		{
			FString json, station;
			TArray<FString> bundledItems;
			const bool parsed = isRecipe
				? UMounteaAdvancedInventoryRecipeEditorStatics::ParseRecipeFromZip(archive, json, bundledItems, station, error)
				: UMounteaAdvancedInventoryLoadoutEditorStatics::ParseLoadoutFromZip(archive, json, bundledItems, error);

			if (parsed)
				applyEntityJson(json);
		}
	}

	for (UMounteaAdvancedInventoryLoadoutConfig* loadout : changedLoadouts)
	{
		saveFilled(loadout);
	}

	EDITORLOG_INFO(TEXT("[MAI-IMP-023] [Json Backfill] Updated %d assets; %d recipes and %d loadouts still without JSON (source file missing or moved)"),
		filled, recipesByGuid.Num(), loadoutsByGuid.Num());

	return filled;
}

static FAutoConsoleCommand BackfillInventoryJsonCommand(
	TEXT("Mountea.Inventory.BackfillJson"),
	TEXT("Restores missing item, recipe and loadout JSON and fills missing loadout names and descriptions."),
	FConsoleCommandDelegate::CreateStatic([]()
	{
		UMounteaAdvancedInventoryWorkspaceEditorStatics::BackfillMissingJson();
	}));
