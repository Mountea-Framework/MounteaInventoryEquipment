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


#include "MounteaAdvancedInventoryItemTemplate_Factory.h"

#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Helpers/MounteaEditorNotificationHelpers.h"
#include "Helpers/MounteaInventoryReimportHelpers.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "Statics/MounteaAdvancedInventoryItemTemplateEditorStatics.h"
#include "Subsystems/MounteaInventoryTemplateEditorSubsystem.h"
#include "Utilities/MounteaAdvancedInventoryEditorUtilities.h"
#include "UObject/Package.h"


UMounteaAdvancedInventoryItemTemplate_Factory::UMounteaAdvancedInventoryItemTemplate_Factory()
{
	bCreateNew = true;
	bEditAfterNew = true;
	bEditorImport = true;
	Formats.Add("mnteaitem;Mountea Item Template File");
	Formats.Add("mnteaitems;Mountea Item Templates File");
	SupportedClass = UMounteaInventoryItemTemplate::StaticClass();
}

UObject* UMounteaAdvancedInventoryItemTemplate_Factory::FactoryCreateNew(UClass* Class, UObject* InParent, const FName Name,
	const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	return NewObject<UMounteaInventoryItemTemplate>(InParent, ParentClass, Name, Flags, Context);
}

bool UMounteaAdvancedInventoryItemTemplate_Factory::ConfigureProperties()
{
	static const FText TitleText = FText::FromString(TEXT("Pick Parent Class for new Mountea Inventory Item Template"));
	
	UClass* ChosenClass = nullptr;
	const bool bPressedOk = FMounteaAdvancedInventoryEditorUtilities::PickChildrenOfClass
	(
		TitleText, ChosenClass, UMounteaInventoryItemTemplate::StaticClass()
	);

	if ( bPressedOk )
		ParentClass = ChosenClass;

	return bPressedOk;
}

bool UMounteaAdvancedInventoryItemTemplate_Factory::FactoryCanImport(const FString& Filename)
{
	const FString Extension = FPaths::GetExtension(Filename);
	return Extension.Equals(TEXT("mnteaitem"), ESearchCase::IgnoreCase) || 
		   Extension.Equals(TEXT("mnteaitems"), ESearchCase::IgnoreCase);
}

bool UMounteaAdvancedInventoryItemTemplate_Factory::CanReimport(UObject* Obj, TArray<FString>& OutFilenames)
{
	const auto* item = Cast<UMounteaInventoryItemTemplate>(Obj);

	if (!IsValid(item) || !item->IsAsset() || !item->Guid.IsValid() || item->GetSourceFilePath().IsEmpty())
		return false;

	const FPendingSource* pending = this->PendingSources.Find(Obj);
	OutFilenames.Add(FPaths::ConvertRelativePathToFull(pending ? pending->Filename : item->GetSourceFilePath()));
	return true;
}

void UMounteaAdvancedInventoryItemTemplate_Factory::SetReimportPaths(UObject* Obj, const TArray<FString>& NewReimportPaths)
{
	if (!IsValid(Obj) || !Obj->IsA<UMounteaInventoryItemTemplate>())
		return;

	if (NewReimportPaths.Num() != 1 || NewReimportPaths[0].IsEmpty())
	{
		this->PendingSources.Remove(Obj);
		return;
	}

	// UpdateReimportPath marks the package dirty after this call, before Reimport runs.
	this->PendingSources.Add(Obj, FPendingSource{NewReimportPaths[0], Obj->GetOutermost()->IsDirty()});
}

EReimportResult::Type UMounteaAdvancedInventoryItemTemplate_Factory::Reimport(UObject* Obj)
{
	TArray<FString> filenames;

	if (!this->CanReimport(Obj, filenames))
		return EReimportResult::Failed;

	auto* item = CastChecked<UMounteaInventoryItemTemplate>(Obj);
	FPendingSource pending;
	const bool replacingSource = this->PendingSources.RemoveAndCopyValue(Obj, pending);
	const bool wasDirty = replacingSource ? pending.bWasDirty : item->GetOutermost()->IsDirty();
	const FString& filename = filenames[0];
	FMounteaInventoryReimportSource source;

	if (!FMounteaInventoryReimportHelpers::ReadSource(filename, source))
	{
		UE_LOG(LogMounteaAdvancedInventorySystem, Warning, TEXT("Cannot reimport %s from %s: %s"),
			*item->GetPathName(), *filename, *source.Error);
		return EReimportResult::Failed;
	}

	const FString* json = source.Items.Find(item->Guid);

	if (!json)
	{
		UE_LOG(LogMounteaAdvancedInventorySystem, Warning, TEXT("Cannot reimport %s: item GUID %s is missing from %s"),
			*item->GetPathName(), *item->Guid.ToString(), *filename);
		return EReimportResult::Failed;
	}

	if (wasDirty && !this->IsAutomatedReimport())
	{
		const FText prompt = FText::Format(NSLOCTEXT("MounteaInventory", "ReimportDirtyItem",
			"Reimporting {0} will overwrite its unsaved changes. Continue?"), FText::FromString(item->GetName()));

		if (FMessageDialog::Open(EAppMsgType::OkCancel, prompt) != EAppReturnType::Ok)
			return EReimportResult::Cancelled;
	}

	FString error;
	item->Modify();

	if (!UMounteaAdvancedInventoryItemTemplateEditorStatics::ApplyTemplateUpdate(item, *json, filename, error))
	{
		UE_LOG(LogMounteaAdvancedInventorySystem, Warning, TEXT("Cannot reimport %s from %s: %s"),
			*item->GetPathName(), *filename, *error);
		return EReimportResult::Failed;
	}

	if (auto* subsystem = GEditor->GetEditorSubsystem<UMounteaInventoryTemplateEditorSubsystem>())
		subsystem->NotifyTemplatesChanged();

	return EReimportResult::Succeeded;
}

void UMounteaAdvancedInventoryItemTemplate_Factory::PostImportCleanUp()
{
	FReimportHandler::PostImportCleanUp();
	
	this->PendingSources.Reset();
}

UObject* UMounteaAdvancedInventoryItemTemplate_Factory::FactoryCreateFile(UClass* InClass, UObject* InParent,
	const FName InName, const EObjectFlags Flags, const FString& Filename, const TCHAR* Parms, FFeedbackContext* Warn,
	bool& bOutOperationCanceled)
{
	const FString targetFolder = InParent->GetPathName();
    
	TArray<UMounteaInventoryItemTemplate*> importedTemplates;
	FString errorMessage;
    
	if (!UMounteaAdvancedInventoryItemTemplateEditorStatics::ImportTemplatesFromFilePath(Filename, targetFolder, importedTemplates, errorMessage))
	{
		if (Warn)
			Warn->Logf(ELogVerbosity::Error, TEXT("%s"), *errorMessage);
		FMounteaEditorNotificationHelpers::ShowNotification(errorMessage, EMounteaEditorNotificationType::Error);
		bOutOperationCanceled = true;
		return nullptr;
	}

	if (importedTemplates.Num() == 0)
	{
		bOutOperationCanceled = true;
		return nullptr;
	}

	if (UMounteaInventoryTemplateEditorSubsystem* editorTemplateSubsystem = GEditor->GetEditorSubsystem<UMounteaInventoryTemplateEditorSubsystem>())
		editorTemplateSubsystem->NotifyTemplatesChanged();

	FMounteaEditorNotificationHelpers::ShowNotification(
		FString::Printf(TEXT("Successfully imported %d item template(s)"), importedTemplates.Num()),
		EMounteaEditorNotificationType::Success);

	return importedTemplates[0];
}

UObject* UMounteaAdvancedInventoryItemTemplate_Factory::ImportObject(UClass* InClass, UObject* InOuter, const FName InName,
	const EObjectFlags Flags, const FString& Filename, const TCHAR* Parms, bool& OutCanceled)
{
	if (!FactoryCanImport(Filename))
		return nullptr;
	return FactoryCreateFile(InClass, InOuter, InName, Flags, Filename, Parms, nullptr, OutCanceled);
}
