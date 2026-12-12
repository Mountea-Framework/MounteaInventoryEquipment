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
#include "EdGraph/EdGraphPin.h"
#include "Engine/DataAsset.h"
#include "MounteaAdvancedInventoryGlobalConfig.generated.h"


USTRUCT(BlueprintType)
struct MOUNTEAADVANCEDINVENTORYSYSTEM_API FMounteaJsonObjectDefinitionField
{
	GENERATED_BODY()

public:

	FMounteaJsonObjectDefinitionField()
	{
		FieldValueType.PinCategory = TEXT("string");
		FieldValueType.ContainerType = EPinContainerType::None;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault))
	FName FieldName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault))
	FEdGraphPinType FieldValueType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault))
	bool bRequired = true;

	/** Default value for scalar int32 fields, including a missing optional field read by a Break node. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition")
	int32 DefaultIntValue = 0;

	/** Omits optional fields from initial JSON defaults. Construct also omits unconnected scalar int32 pins at their configured default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition")
	bool bOmitIfUnset = false;

public:

	bool IsValid() const
	{
		return !FieldName.IsNone();
	}
};

USTRUCT(BlueprintType)
struct MOUNTEAADVANCEDINVENTORYSYSTEM_API FMounteaJsonObjectDefinitionInclude
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault))
	FString DefinitionKey;

public:

	bool IsValid() const
	{
		return !DefinitionKey.IsEmpty();
	}
};

USTRUCT(BlueprintType)
struct MOUNTEAADVANCEDINVENTORYSYSTEM_API FMounteaJsonObjectDefinition
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(MultiLine=true, NoResetToDefault))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault),
		meta=(TitleProperty="{DefinitionKey}"))
	TArray<FMounteaJsonObjectDefinitionInclude> IncludedDefinitions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="JSON Definition",
		meta=(NoResetToDefault),
		meta=(TitleProperty="{FieldName}"))
	TArray<FMounteaJsonObjectDefinitionField> Fields;

public:

	bool IsValid() const
	{
		return Fields.Num() > 0;
	}
};

#if WITH_EDITOR

DECLARE_MULTICAST_DELEGATE_OneParam(FMounteaOnRecalculateJsonDefinitionDependencies, class UMounteaAdvancedInventoryGlobalConfig*);

#endif

UCLASS(ClassGroup=(Mountea), BlueprintType, Blueprintable, DisplayName="Global Config",
	meta=(ShortTooltip="Global configuration asset for Mountea Inventory & Equipment shared definitions."))
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaAdvancedInventoryGlobalConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

#if WITH_EDITOR
	
	/** Broadcast by RecalculateDependencies; the editor module listens and runs the dependency scan. */
	static inline FMounteaOnRecalculateJsonDefinitionDependencies OnRecalculateDependencies;
	
	/**
	 * Installs built-in JSON definitions, including footer actions and notification payloads.
	 * Replaces matching non-notification defaults and installs missing notification definitions without changing existing ones.
	 */
	UFUNCTION(CallInEditor, Category="Defaults",
		meta=(MounteaSetter),
		DisplayName="Setup Defaults")
	void SetupDefaults();

	/** Installs missing composable notification definitions while preserving existing definitions and authored fields. */
	UFUNCTION(CallInEditor, Category="Defaults",
		meta=(MounteaSetter),
		DisplayName="Setup Notification Definitions")
	void SetupNotificationDefinitions();
	
	/**
	 * Starts a scan of where each JSON object definition key is used by Blueprints and C++.
	 * Results are stored in the editor-only dependency cache, not in this asset.
	 */
	UFUNCTION(CallInEditor, Category="Defaults",
		meta=(MounteaSetter),
		DisplayName="Recalculate Dependencies")
	void RecalculateDependencies()
	{
		OnRecalculateDependencies.Broadcast(this);
	}
	
#endif
	

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="JSON Definitions",
		meta=(ForceInlineRow, NoResetToDefault))
	TMap<FString, FMounteaJsonObjectDefinition> JsonObjectDefinitions;

};
