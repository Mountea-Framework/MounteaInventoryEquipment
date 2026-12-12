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

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "ClassViewerFilter.h"
#include "ClassViewerModule.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "DetailsCustomizations/MounteaMustImplementDeepCustomization.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "HAL/PlatformTime.h"
#include "PropertyHandle.h"
#include "ISinglePropertyView.h"
#include "Interfaces/Inventory/MounteaInventoryPickup.h"
#include "Misc/ScopeExit.h"
#include "Modules/ModuleManager.h"
#include "MounteaPickupTestProbe.h"
#include "PropertyEditorModule.h"
#include "UObject/SoftObjectPath.h"

namespace MounteaMustImplementDeepTest
{
	/** Supplies the actor ancestry and class path normally provided by the class viewer's asset registry node. */
	class FUnloadedActorData : public IUnloadedBlueprintData
	{
	public:
		explicit FUnloadedActorData(const TCHAR* ClassPath)
			: Path(ClassPath)
		{
		}

		virtual bool HasAnyClassFlags(uint32 FlagsToCheck) const override
		{
			return (Flags & FlagsToCheck) != 0;
		}

		virtual bool HasAllClassFlags(uint32 FlagsToCheck) const override
		{
			return (Flags & FlagsToCheck) == FlagsToCheck;
		}

		virtual void SetClassFlags(uint32 InFlags) override
		{
			Flags = InFlags;
		}

		virtual bool ImplementsInterface(const UClass* Interface) const override
		{
			return false;
		}

		virtual bool IsChildOf(const UClass* Class) const override
		{
			return AActor::StaticClass()->IsChildOf(Class);
		}

		virtual bool IsA(const UClass* Class) const override
		{
			return UBlueprintGeneratedClass::StaticClass()->IsChildOf(Class);
		}

		virtual const UClass* GetClassWithin() const override
		{
			return UObject::StaticClass();
		}

		virtual const UClass* GetNativeParent() const override
		{
			return AActor::StaticClass();
		}

		virtual void SetNormalBlueprintType(bool IsNormal) override
		{
			bNormalBlueprint = IsNormal;
		}

		virtual bool IsNormalBlueprintType() const override
		{
			return bNormalBlueprint;
		}

		virtual TSharedPtr<FString> GetClassName() const override
		{
			return MakeShared<FString>(Path.GetAssetName().ToString());
		}

		virtual FName GetClassPath() const override
		{
			return FName(*Path.ToString());
		}

		virtual FTopLevelAssetPath GetClassPathName() const override
		{
			return Path;
		}

		FTopLevelAssetPath Path;
		uint32 Flags = CLASS_CompiledFromBlueprint;
		bool bNormalBlueprint = true;
	};

	class FCheckBlueprints : public IAutomationLatentCommand
	{
	public:
		explicit FCheckBlueprints(FAutomationTestBase* InTest)
			: Test(InTest)
			, Filter(MakeShared<FMounteaMustImplementDeepClassFilter>(UMounteaInventoryPickup::StaticClass()))
			, FilterFunctions(MakeShared<FClassViewerFilterFuncs>())
			, PickupData(MakeShared<FUnloadedActorData>(TEXT("/MounteaAdvancedInventorySystem/Blueprints/BaseClasses/BP_DropItem.BP_DropItem_C")))
			, UnrelatedData(MakeShared<FUnloadedActorData>(TEXT("/MounteaAdvancedInventorySystem/Blueprints/BaseClasses/BP_EquipmentItemBase.BP_EquipmentItemBase_C")))
		{
		}

		virtual bool Update() override
		{
			const FSoftObjectPath pickupPath(PickupData->Path);

			if (!bStarted)
			{
				bStarted = true;
				StartedAt = FPlatformTime::Seconds();
				const bool pickupWasLoaded = pickupPath.ResolveObject() != nullptr;
				const bool initiallyAllowed = Filter->IsUnloadedClassAllowed(Options, PickupData, FilterFunctions);

				if (!pickupWasLoaded)
				{
					Test->TestFalse(TEXT("Cold component Blueprint remains hidden while eligibility is pending"), initiallyAllowed);
					Test->TestNull(TEXT("Cold picker evaluation does not synchronously load BP_DropItem"), pickupPath.ResolveObject());
				}
				else
					Test->AddInfo(TEXT("BP_DropItem was already loaded; cold asynchronous loading assertions require a fresh editor session."));
			}

			const bool pickupAllowed = Filter->IsUnloadedClassAllowed(Options, PickupData, FilterFunctions);
			auto* pickupClass = Cast<UClass>(pickupPath.ResolveObject());

			if (!pickupAllowed || !pickupClass)
			{
				if (FPlatformTime::Seconds() - StartedAt < 30.0)
					return false;

				Test->AddError(TEXT("Deep interface filter did not asynchronously resolve BP_DropItem within 30 seconds."));
				return true;
			}

			Test->TestFalse(TEXT("BP_DropItem actor does not implement the pickup interface itself"),
				pickupClass->ImplementsInterface(UMounteaInventoryPickup::StaticClass()));
			Test->TestTrue(TEXT("Loaded BP_DropItem is selectable through its authored pickup component"),
				Filter->IsClassAllowed(Options, pickupClass, FilterFunctions));
			Test->TestTrue(TEXT("Previously unloaded BP_DropItem becomes selectable after resolution"), pickupAllowed);
			const FName childName = MakeUniqueObjectName(GetTransientPackage(), UBlueprint::StaticClass(), TEXT("InheritedPickupFilterTest"));
			const UBlueprint* child = FKismetEditorUtilities::CreateBlueprint(pickupClass, GetTransientPackage(), childName, BPTYPE_Normal);
			Test->TestTrue(TEXT("Blueprint inheriting its only pickup component is selectable"),
				child && Filter->IsClassAllowed(Options, child->GeneratedClass, FilterFunctions));
			Test->TestFalse(TEXT("Unrelated unloaded Blueprint is hidden"),
				Filter->IsUnloadedClassAllowed(Options, UnrelatedData, FilterFunctions));
			auto* unrelatedClass = LoadClass<AActor>(nullptr, *UnrelatedData->Path.ToString());
			Test->TestNotNull(TEXT("Load unrelated Blueprint for loaded-path rejection"), unrelatedClass);
			Test->TestFalse(TEXT("Loaded unrelated Blueprint is hidden"),
				Filter->IsClassAllowed(Options, unrelatedClass, FilterFunctions));
			return true;
		}

	private:
		FAutomationTestBase* Test;
		TSharedRef<FMounteaMustImplementDeepClassFilter> Filter;
		TSharedRef<FClassViewerFilterFuncs> FilterFunctions;
		TSharedRef<FUnloadedActorData> PickupData;
		TSharedRef<FUnloadedActorData> UnrelatedData;
		FClassViewerInitializationOptions Options;
		double StartedAt = 0.0;
		bool bStarted = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaMustImplementDeepTest, "Mountea.InventorySystem.Editor.MustImplementDeep.Filter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaMustImplementDeepTest::RunTest(const FString& Parameters)
{
	const auto filter = MakeShared<FMounteaMustImplementDeepClassFilter>(UMounteaInventoryPickup::StaticClass());
	const auto filterFunctions = MakeShared<FClassViewerFilterFuncs>();
	const FClassViewerInitializationOptions options;
	TestTrue(TEXT("Native actor implementing pickup directly is selectable"),
		filter->IsClassAllowed(options, AMounteaPickupTestProbe::StaticClass(), filterFunctions));
	TestFalse(TEXT("Unrelated native actor is hidden"),
		filter->IsClassAllowed(options, AActor::StaticClass(), filterFunctions));
	TestFalse(TEXT("Non-actor class is hidden"),
		filter->IsClassAllowed(options, UObject::StaticClass(), filterFunctions));
	const auto inventoryFilter = MakeShared<FMounteaMustImplementDeepClassFilter>(UMounteaAdvancedInventoryInterface::StaticClass());
	TestTrue(TEXT("A different interface accepts an actor through its ordinary inventory component"),
		inventoryFilter->IsClassAllowed(options, AMounteaPickupCollectorTestProbe::StaticClass(), filterFunctions));
	TestFalse(TEXT("Ordinary inventory component does not satisfy the pickup interface"),
		filter->IsClassAllowed(options, AMounteaPickupCollectorTestProbe::StaticClass(), filterFunctions));
	TestTrue(TEXT("A non-actor implementing the requested interface directly is accepted"),
		inventoryFilter->IsClassAllowed(options, UMounteaPickupInventoryTestProbe::StaticClass(), filterFunctions));

	ADD_LATENT_AUTOMATION_COMMAND(MounteaMustImplementDeepTest::FCheckBlueprints(this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaMustImplementDeepRegistrationTest, "Mountea.InventorySystem.Editor.MustImplementDeep.PropertyRegistration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaMustImplementDeepRegistrationTest::RunTest(const FString& Parameters)
{
	const FName metadataName(TEXT("MustImplementDeep"));
	const FString interfacePath = UMounteaInventoryPickup::StaticClass()->GetPathName();
	auto& propertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	auto* spawnProperty = FindFProperty<FProperty>(UMounteaInventoryItemTemplate::StaticClass(), TEXT("SpawnActor"));

	if (!TestNotNull(TEXT("Find SpawnActor soft-class property"), spawnProperty))
		return false;

	TestEqual(TEXT("SpawnActor opts into generic deep interface filtering"), spawnProperty->GetMetaData(metadataName), interfacePath);
	TestFalse(TEXT("SpawnActor has no conflicting shallow interface restriction"), spawnProperty->HasMetaData(TEXT("MustImplement")));

	const auto checkProperty = [&](UObject* Object, FName PropertyName)
	{
		auto* property = FindFProperty<FProperty>(Object->GetClass(), PropertyName);

		if (!TestNotNull(TEXT("Find class property for registration test"), property))
			return;

		const bool hadMetadata = property->HasMetaData(metadataName);
		const FString previousMetadata = property->GetMetaData(metadataName);
		ON_SCOPE_EXIT
		{
			if (hadMetadata)
				property->SetMetaData(metadataName, *previousMetadata);
			else
				property->RemoveMetaData(metadataName);
		};
		property->SetMetaData(metadataName, *interfacePath);
		const auto view = propertyEditor.CreateSingleProperty(Object, PropertyName, FSinglePropertyParams());

		if (!TestTrue(TEXT("Create real single-property picker widget"), view.IsValid() && view->HasValidProperty()))
			return;

		const auto handle = view->GetPropertyHandle();

		if (!TestTrue(TEXT("Picker supplies a valid real property handle"), handle.IsValid() && handle->IsValidHandle()))
			return;

		const FName customizedWidget(TEXT("SStandaloneCustomizedValueWidget"));
		TestEqual(TEXT("PropertyEditor uses a registered layout for a tagged class picker"),
			handle->CreatePropertyValueWidgetWithCustomization(nullptr)->GetType(), customizedWidget);
		property->RemoveMetaData(metadataName);
		TestNotEqual(TEXT("An untagged class property uses its ordinary editor"),
			handle->CreatePropertyValueWidgetWithCustomization(nullptr)->GetType(), customizedWidget);

		property->SetMetaData(metadataName, TEXT("/Script/CoreUObject.Object"));
		TestEqual(TEXT("An invalid interface tag still selects the restrictive layout"),
			handle->CreatePropertyValueWidgetWithCustomization(nullptr)->GetType(), customizedWidget);
	};

	checkProperty(NewObject<UMounteaInventoryItemTemplate>(), TEXT("SpawnActor"));
	checkProperty(NewObject<UMounteaRecipeTemplate>(), TEXT("DefaultIngredientClass"));
	const auto invalidFilter = MakeShared<FMounteaMustImplementDeepClassFilter>(nullptr);
	TestFalse(TEXT("Missing required interface fails closed"), invalidFilter->IsClassAllowed(
		FClassViewerInitializationOptions(), AMounteaPickupTestProbe::StaticClass(), MakeShared<FClassViewerFilterFuncs>()));
	return true;
}

#endif
