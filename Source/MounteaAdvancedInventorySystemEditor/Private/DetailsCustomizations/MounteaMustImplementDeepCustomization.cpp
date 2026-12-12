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

#include "MounteaMustImplementDeepCustomization.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "Blueprint/BlueprintSupport.h"
#include "Components/ActorComponent.h"
#include "DetailWidgetRow.h"
#include "Editor.h"
#include "Engine/AssetManager.h"
#include "Engine/Blueprint.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "PropertyHandle.h"
#include "PropertyRestriction.h"
#include "Statics/MounteaInventorySystemStatics.h"
#include "UObject/UnrealType.h"

const FName FMounteaMustImplementDeepIdentifier::MetadataKey(TEXT("MustImplementDeep"));

bool FMounteaMustImplementDeepIdentifier::IsPropertyTypeCustomized(const IPropertyHandle& PropertyHandle) const
{
	const FProperty* property = PropertyHandle.GetProperty();
	return property && (property->IsA<FClassProperty>() || property->IsA<FSoftClassProperty>()) &&
		PropertyHandle.HasMetaData(MetadataKey);
}

TSharedRef<IPropertyTypeCustomization> FMounteaMustImplementDeepCustomization::MakeInstance()
{
	return MakeShared<FMounteaMustImplementDeepCustomization>();
}

void FMounteaMustImplementDeepCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle,
	FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	if (!this->Restriction)
	{
		const FName key = FMounteaMustImplementDeepIdentifier::MetadataKey;
		const FString& interfacePath = PropertyHandle->GetMetaData(key);
		UClass* requiredInterface = PropertyHandle->GetClassMetaData(key);

		if (!requiredInterface && interfacePath.StartsWith(TEXT("/")))
			requiredInterface = FSoftClassPath(interfacePath).TryLoadClass<UInterface>();

		const auto* hardClass = CastField<FClassProperty>(PropertyHandle->GetProperty());
		const UClass* baseClass = hardClass ? hardClass->MetaClass.Get() :
			CastFieldChecked<FSoftClassProperty>(PropertyHandle->GetProperty())->MetaClass.Get();
		const FText reason = FText::Format(NSLOCTEXT("MounteaClassPicker", "MustImplementDeep",
			"The class or one of its default components must implement {0}."), FText::FromString(interfacePath));
		this->Restriction = MakeShared<FPropertyRestriction>(reason);
		this->Restriction->AddClassFilter(MakeShared<FMounteaMustImplementDeepClassFilter>(requiredInterface, baseClass));
	}

	PropertyHandle->AddRestriction(this->Restriction.ToSharedRef());
	HeaderRow.NameContent()
	[
		PropertyHandle->CreatePropertyNameWidget()
	]
	.ValueContent()
	[
		PropertyHandle->CreatePropertyValueWidget(false)
	];
}

void FMounteaMustImplementDeepCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle,
	IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
}

FMounteaMustImplementDeepClassFilter::FMounteaMustImplementDeepClassFilter(const UClass* RequiredInterface, const UClass* BaseClass)
	: PropertyBaseClass(BaseClass)
{
	if (RequiredInterface && RequiredInterface->HasAnyClassFlags(CLASS_Interface) && RequiredInterface != UInterface::StaticClass())
		this->InterfaceClass = RequiredInterface;
}

bool FMounteaMustImplementDeepClassFilter::IsClassAllowed(const FClassViewerInitializationOptions& Options, const UClass* Class,
	TSharedRef<FClassViewerFilterFuncs> FilterFunctions)
{
	return Class && Class->IsChildOf(this->PropertyBaseClass.Get()) &&
		UMounteaInventorySystemStatics::ClassImplementsInterfaceDeep(Class, this->InterfaceClass.LoadSynchronous());
}

bool FMounteaMustImplementDeepClassFilter::IsUnloadedClassAllowed(const FClassViewerInitializationOptions& Options,
	TSharedRef<const IUnloadedBlueprintData> ClassData, TSharedRef<FClassViewerFilterFuncs> FilterFunctions)
{
	const UClass* requiredInterface = this->InterfaceClass.LoadSynchronous();

	if (!requiredInterface || !this->PropertyBaseClass.IsValid() || !ClassData->IsChildOf(this->PropertyBaseClass.Get()))
		return false;

	const FSoftObjectPath classPath(ClassData->GetClassPathName());

	if (const UClass* loadedClass = Cast<UClass>(classPath.ResolveObject()))
		return this->IsClassAllowed(Options, loadedClass, FilterFunctions);

	if (ClassData->ImplementsInterface(requiredInterface))
		return true;

	if (!ClassData->IsChildOf(AActor::StaticClass()))
		return false;

	if (const TOptional<bool>* result = this->Results.Find(classPath))
		return result->Get(false);

	if (GEditor && !GEditor->OnBlueprintCompiled().IsBoundToObject(this))
		GEditor->OnBlueprintCompiled().AddSP(this, &FMounteaMustImplementDeepClassFilter::InvalidateResults);

	if (!MayHaveComponentMatch(*ClassData, requiredInterface))
	{
		this->Results.Add(classPath, false);
		return false;
	}

	// Imported types can rule out a match. Only class defaults can confirm which components the actor owns.
	this->Results.Add(classPath);
	this->PendingClasses.Add(classPath);

	if (!this->bLoadingClasses)
		this->LoadNextBatch();

	return false;
}

bool FMounteaMustImplementDeepClassFilter::MayHaveComponentMatch(const IUnloadedBlueprintData& ClassData, const UClass* RequiredInterface)
{
	const UClass* nativeParent = ClassData.GetNativeParent();
	const IAssetRegistry* registry = IAssetRegistry::Get();

	if (!registry || !nativeParent || !nativeParent->GetDefaultObject<AActor>()->GetComponents().IsEmpty())
		return true;

	const FTopLevelAssetPath classPath = ClassData.GetClassPathName();
	TArray<FAssetData> assets;
	registry->GetAssetsByPackageName(classPath.GetPackageName(), assets, true);

	if (assets.Num() != 1 || assets[0].AssetClassPath != UBlueprint::StaticClass()->GetClassPathName())
		return true;

	// Only a directly native-parented Blueprint can be judged from its own package alone.
	const FAssetData& blueprint = assets[0];
	const auto generatedClass = blueprint.GetTagValueRef<FAssetRegistryExportPath>(FBlueprintTags::GeneratedClassPath);
	const auto parentClass = blueprint.GetTagValueRef<FAssetRegistryExportPath>(FBlueprintTags::ParentClassPath);
	int32 nativeComponents = 0;

	if (generatedClass.ToTopLevelAssetPath() != classPath || parentClass.ToTopLevelAssetPath() != nativeParent->GetClassPathName() ||
		!blueprint.GetTagValue(FBlueprintTags::NumNativeComponents, nativeComponents) || nativeComponents > 0)
		return true;

	const auto package = registry->GetAssetPackageDataCopy(classPath.GetPackageName());

	if (!package || package->ImportedClasses.IsEmpty())
		return true;

	return package->ImportedClasses.ContainsByPredicate([RequiredInterface](FName ImportedType)
	{
		const UObject* type = FSoftObjectPath(ImportedType.ToString()).ResolveObject();
		const UClass* componentClass = Cast<UClass>(type);
		return !type || (componentClass && componentClass->IsChildOf(UActorComponent::StaticClass()) &&
			componentClass->ImplementsInterface(RequiredInterface));
	});
}

void FMounteaMustImplementDeepClassFilter::LoadNextBatch()
{
	constexpr int32 batchSize = 16;
	const int32 count = FMath::Min(batchSize, this->PendingClasses.Num());
	this->bLoadingClasses = count > 0;

	if (!this->bLoadingClasses)
		return;

	TArray<FSoftObjectPath> batch;
	batch.Append(this->PendingClasses.GetData() + this->PendingClasses.Num() - count, count);
	this->PendingClasses.SetNum(this->PendingClasses.Num() - count, EAllowShrinking::No);

	UAssetManager::GetStreamableManager().RequestAsyncLoad(batch,
		FStreamableDelegate::CreateSP(this, &FMounteaMustImplementDeepClassFilter::OnBatchLoaded, batch));
}

void FMounteaMustImplementDeepClassFilter::OnBatchLoaded(TArray<FSoftObjectPath> ClassPaths)
{
	const UClass* requiredInterface = this->InterfaceClass.LoadSynchronous();
	bool foundMatch = false;

	for (const FSoftObjectPath& path : ClassPaths)
	{
		const UClass* actorClass = Cast<UClass>(path.ResolveObject());
		const bool allowed = UMounteaInventorySystemStatics::ClassImplementsInterfaceDeep(actorClass, requiredInterface);
		this->Results.Add(path, allowed);
		foundMatch |= allowed;
	}

	if (foundMatch && GEditor)
		GEditor->BroadcastClassPackageLoadedOrUnloaded();

	this->LoadNextBatch();
}

void FMounteaMustImplementDeepClassFilter::InvalidateResults()
{
	for (auto iterator = this->Results.CreateIterator(); iterator; ++iterator)
	{
		if (iterator.Value().IsSet())
			iterator.RemoveCurrent();
	}
}
