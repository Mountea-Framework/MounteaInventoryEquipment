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


#include "Definitions/MounteaInventoryItemTemplate.h"

#include "Decorations/MounteaSelectableInventoryItemAction.h"
#include "GameFramework/Actor.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Statics/MounteaInventoryPickupStatics.h"
#include "Statics/MounteaInventoryStatics.h"

#if WITH_EDITOR
#include "EditorFramework/AssetImportData.h"
#include "UObject/AssetRegistryTagsContext.h"
#endif

UMounteaInventoryItemTemplate::UMounteaInventoryItemTemplate():
	Guid(FGuid::NewGuid()),
	ItemCategory(TEXT("Miscellaneous")),
	ItemRarity(TEXT("Common")),
	MaxQuantity(1),
	MaxStackSize(99),
	ItemFlags(0),
	SpawnActor(nullptr),
	ItemMesh(nullptr),
	bHasDurability(false),
	MaxDurability(0),
	BaseDurability(0),
	DurabilityPenalization(0),
	DurabilityToPriceCoefficient(0),
	bHasPrice(false),
	BasePrice(0),
	SellPriceCoefficient(1.f),
	bHasWeight(false),
	Weight(0)
{
}

FString UMounteaInventoryItemTemplate::GetJson() const
{
	return JsonManifest;
}

void UMounteaInventoryItemTemplate::SetJson(const FString& Json)
{
	if (Json.Equals(JsonManifest))
		return;
	
	JsonManifest = Json;
}

bool UMounteaInventoryItemTemplate::CalculateJson()
{
    return UMounteaInventoryStatics::ItemTemplate_CalculateItemTemplateJson(this);
}

TArray<FString> UMounteaInventoryItemTemplate::GetAllowedCategories()
{
	auto inventorySettings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	TArray<FString> returnValues;
	if (!IsValid(inventorySettings))
	{		
		returnValues.Add(TEXT("Miscellaneous"));
		return returnValues;
	}
	inventorySettings->GetAllowedCategories().GetKeys(returnValues);
	return returnValues;
}

TArray<FString> UMounteaInventoryItemTemplate::GetAllowedSubCategories() const
{
	auto inventorySettings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	if (!IsValid(inventorySettings))
		return TArray<FString>();
	
	auto advancedInventorySettingsConfig = inventorySettings->AdvancedInventorySettingsConfig.LoadSynchronous();
	if (!IsValid(advancedInventorySettingsConfig))
		return TArray<FString>();

	if (advancedInventorySettingsConfig->AllowedCategories.Num() <= 0)
		return TArray<FString>();

	TArray<FString> returnValues;
	if (const auto categoryConfiguration = advancedInventorySettingsConfig->AllowedCategories.Find(ItemCategory))
		categoryConfiguration->SubCategories.GetKeys(returnValues);
	
	return returnValues;
}

TArray<FString> UMounteaInventoryItemTemplate::GetAllowedRarities()
{	
	auto inventorySettings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	TArray<FString> returnValues;
	if (!IsValid(inventorySettings))
	{
		returnValues.Add(TEXT("Common"));
		return returnValues;
	}
	inventorySettings->GetAllowedRarities().GetKeys(returnValues);
	return returnValues;
}

#if WITH_EDITOR

void UMounteaInventoryItemTemplate::GetAssetRegistryTags(FAssetRegistryTagsContext Context) const
{
	Super::GetAssetRegistryTags(Context);

	if (this->SourceFilePath.IsEmpty())
		return;

	FAssetImportInfo importInfo;
	importInfo.SourceFiles.Emplace(UAssetImportData::SanitizeImportFilename(this->SourceFilePath, this->GetOutermost()));
	Context.AddTag(FAssetRegistryTag(SourceFileTagName(), importInfo.ToJson(), FAssetRegistryTag::TT_Hidden));
}

FString UMounteaInventoryItemTemplate::GetSourceFilePath() const
{
	return SourceFilePath;
}

void UMounteaInventoryItemTemplate::SetSourceFilePath(const FString& InPath)
{
	SourceFilePath = InPath;
}

void UMounteaInventoryItemTemplate::ReloadItemActions()
{
	const auto inventorySettings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	if (!inventorySettings)
		return;

	if (const auto advancedInventorySettingsConfig = inventorySettings->AdvancedInventorySettingsConfig.LoadSynchronous())
	{
		auto categoryConfiguration = advancedInventorySettingsConfig->AllowedCategories.Find(ItemCategory);
		if (categoryConfiguration && categoryConfiguration->CategoryData.AllowedActions.Num() > 0)
		{
			const auto categoryActionClasses = categoryConfiguration->CategoryData.AllowedActions;
			const auto currentItemActions = ItemActions;
			for (const auto& currentItemAction : currentItemActions)
			{
				if (currentItemAction)
					currentItemAction->MarkAsGarbage();
			}
			ItemActions.Empty();
			
			for (const auto& categoryActionClass : categoryActionClasses)
			{
				UMounteaSelectableInventoryItemAction* newAction = NewObject<UMounteaSelectableInventoryItemAction>(this, categoryActionClass.LoadSynchronous());
				ItemActions.Add(newAction);
			}
		}
	}
	
	MarkPackageDirty();
	TemplateChangedDelegate.Broadcast(this);
}

void UMounteaInventoryItemTemplate::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	auto inventorySettings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	if (!inventorySettings)
		return;
	auto advancedInventorySettingsConfig = inventorySettings->AdvancedInventorySettingsConfig.LoadSynchronous();
	
	const FName propertyName = PropertyChangedEvent.GetPropertyName();

	if (propertyName == GET_MEMBER_NAME_CHECKED(UMounteaInventoryItemTemplate, ItemCategory))
	{
		if (advancedInventorySettingsConfig)
		{
			auto categoryConfiguration = advancedInventorySettingsConfig->AllowedCategories.Find(ItemCategory);
			ItemFlags = categoryConfiguration->CategoryData.CategoryFlags;
			
			ReloadItemActions();
		}

		ItemSubCategory = TEXT("");
	}
	
	if (propertyName == GET_MEMBER_NAME_CHECKED(UMounteaInventoryItemTemplate, SpawnActor)
		&& !this->SpawnActor.IsNull() && !UMounteaInventoryPickupStatics::IsValidPickupClass(this->SpawnActor))
	{
		LOG_WARNING(TEXT("[MAI-ITM-002] Clearing SpawnActor '%s'. Select an actor class that implements IMounteaInventoryPickup or has a default component that does."),
			*this->SpawnActor.ToSoftObjectPath().ToString());
		this->SpawnActor.Reset();
	}
	
	CalculateJson();
}

#endif
