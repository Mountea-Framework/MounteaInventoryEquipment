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

#include "MounteaLootingWidgetConfig_Factory.h"
#include "Utilities/MounteaAdvancedInventoryEditorUtilities.h"
#include "Settings/TemplatesConfig/MounteaLootingWidgetConfig.h"

UMounteaLootingWidgetConfig_Factory::UMounteaLootingWidgetConfig_Factory()
{
	this->bCreateNew = true;
	this->bEditAfterNew = true;

	this->SupportedClass = UMounteaLootingWidgetConfig::StaticClass();
}

UObject* UMounteaLootingWidgetConfig_Factory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	UClass* lootingConfigClass = this->ParentClass ? this->ParentClass.Get() : Class;

	return NewObject<UMounteaLootingWidgetConfig>(InParent, lootingConfigClass, Name, Flags);
}

bool UMounteaLootingWidgetConfig_Factory::ConfigureProperties()
{
	static const FText titleText = NSLOCTEXT("MounteaLootingWidgetConfig", "ChooseParent", "Choose a parent class for the looting widget config");

	UClass* chosenClass = nullptr;
	const bool pressedOk = FMounteaAdvancedInventoryEditorUtilities::PickChildrenOfClass(titleText, chosenClass, UMounteaLootingWidgetConfig::StaticClass());

	if (pressedOk)
		this->ParentClass = chosenClass;

	return pressedOk;
}
