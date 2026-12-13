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
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MounteaAdvancedInventoryItemTemplateEditorStatics.generated.h"

struct FGameplayTagContainer;
class UMounteaInventoryItemTemplate;

/**
 * 
 */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEMEDITOR_API
	UMounteaAdvancedInventoryItemTemplateEditorStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
public:
	static bool ImportTemplatesFromFile(TArray<UMounteaInventoryItemTemplate*>& OutTemplates, FString& OutErrorMessage);
	static bool ImportTemplatesFromFilePath(const FString& FilePath, const FString& TargetFolder, TArray<UMounteaInventoryItemTemplate*>& OutTemplates, FString& OutErrorMessage);
	static bool ExportTemplatesToFile(const TArray<UMounteaInventoryItemTemplate*>& Templates, FString& OutErrorMessage);
	static bool ExportTemplatesToFilePath(const TArray<UMounteaInventoryItemTemplate*>& Templates, const FString& FilePath, FString& OutErrorMessage);

public:
	static TArray<UMounteaInventoryItemTemplate*> LoadAllExistingTemplates();
	static UMounteaInventoryItemTemplate* FindTemplateByGuid(const TArray<UMounteaInventoryItemTemplate*>& Templates, const FGuid& Guid);
	static bool ApplyTemplateUpdate(UMounteaInventoryItemTemplate* Template, const FString& JsonString, const FString& SourceFilePath, FString& OutErrorMessage);
	static bool UpdateExistingTemplate(UMounteaInventoryItemTemplate* Template, const FString& JsonString, const FString& SourceFilePath, FString& OutErrorMessage);
	static FGuid ExtractGuidFromJson(const FString& JsonString);
	static FString ExtractNameFromJson(const FString& JsonString);
	
	static bool ParseSingleTemplateJson(const FString& JsonString, UMounteaInventoryItemTemplate* Template, FString& OutErrorMessage);

	// ZIP-format import (web companion export)
	static bool ParseItemJsonFromZip(const TArray<uint8>& ZipBytes, FString& OutItemJson, FString& OutErrorMessage);
	static bool ImportTemplatesFromZipBytes(const TArray<uint8>& ZipBytes, const FString& TargetFolder, const FString& SourceFilePath, TArray<UMounteaInventoryItemTemplate*>& OutTemplates, FString& OutErrorMessage);
    
	static UMounteaInventoryItemTemplate* CreateTemplateAsset(const FString& TargetFolder, const FString& AssetName, FString& OutErrorMessage);
	static bool SaveTemplateAsset(UMounteaInventoryItemTemplate* Template, const FString& PackagePath);
    
	static FString ShowOpenFileDialog(const FString& DialogTitle, const FString& FileTypes);
	static FString ShowSaveFileDialog(const FString& DialogTitle, const FString& DefaultFileName, const FString& FileTypes);
	static FString ShowFolderDialog(const FString& DialogTitle, const FString& DefaultPath);
	static FString ShowContentBrowserPathPicker(const FString& DialogTitle, const FString& DefaultPath);

	static bool DeserializeTemplateFromJson(const TSharedPtr<FJsonObject>& JsonObject, UMounteaInventoryItemTemplate* Template, FString& OutErrorMessage);
	static bool DeserializeGameplayTagContainer(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, FGameplayTagContainer& OutContainer);
	static bool DeserializeSoftClassPtrSet(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TSet<TSoftClassPtr<UObject>>& OutSet);
};
