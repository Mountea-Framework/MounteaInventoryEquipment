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

#include "MounteaAdvancedInventoryScriptableAction_Factory.h"

#include "Decorations/MounteaInventoryScriptableAction.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Utilities/MounteaAdvancedInventoryEditorUtilities.h"

UMounteaAdvancedInventoryScriptableAction_Factory::UMounteaAdvancedInventoryScriptableAction_Factory()
{
	this->bCreateNew = true;
	this->bEditAfterNew = true;

	this->SupportedClass = UMounteaInventoryScriptableAction::StaticClass();
}

UObject* UMounteaAdvancedInventoryScriptableAction_Factory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	auto* parentClass = this->ParentClass.Get();

	if (!IsValid(parentClass) || !FKismetEditorUtilities::CanCreateBlueprintOfClass(parentClass))
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::Format(
			NSLOCTEXT("UnrealEd", "CannotCreateBlueprintFromClass", "Cannot create a blueprint based on the class '{0}'."),
			FText::FromString(GetNameSafe(parentClass))));
		return nullptr;
	}

	UBlueprint* createdBlueprint = FKismetEditorUtilities::CreateBlueprint(
		parentClass,
		InParent,
		Name,
		BPTYPE_Normal,
		UBlueprint::StaticClass(),
		UBlueprintGeneratedClass::StaticClass(),
		NAME_None
	);

	if (!IsValid(createdBlueprint))
		return nullptr;

	createdBlueprint->HideCategories.Add("Hidden");
	createdBlueprint->HideCategories.Add("Private");
	createdBlueprint->HideCategories.Add("Base");
	createdBlueprint->HideCategories.Add("Hide");
	createdBlueprint->HideCategories.Add("Editor");

	createdBlueprint->BlueprintCategory = FString(TEXT("Mountea Inventory & Equipment"));

	return createdBlueprint;
}

bool UMounteaAdvancedInventoryScriptableAction_Factory::ConfigureProperties()
{
	static const FText titleText = FText::FromString(TEXT("Pick Parent Class for new Mountea Scriptable Action Blueprint"));
	this->ParentClass = nullptr;

	UClass* chosenClass = nullptr;
	const bool pressedOk = FMounteaAdvancedInventoryEditorUtilities::PickChildrenOfClass(titleText, chosenClass, this->SupportedClass);

	if (pressedOk)
		this->ParentClass = chosenClass;

	return pressedOk;
}
