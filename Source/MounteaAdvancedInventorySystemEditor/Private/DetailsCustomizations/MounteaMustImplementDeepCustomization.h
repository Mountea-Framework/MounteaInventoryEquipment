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

#pragma once

#include "ClassViewerFilter.h"
#include "IPropertyTypeCustomization.h"
#include "PropertyEditorModule.h"
#include "UObject/SoftObjectPtr.h"

class FPropertyRestriction;

/** Opts class properties into component-aware interface filtering only when annotated with MustImplementDeep. */
class FMounteaMustImplementDeepIdentifier : public IPropertyTypeIdentifier
{
public:
	static const FName MetadataKey;
	virtual bool IsPropertyTypeCustomized(const IPropertyHandle& PropertyHandle) const override;
};

class FMounteaMustImplementDeepCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance();
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow,
		IPropertyTypeCustomizationUtils& CustomizationUtils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder,
		IPropertyTypeCustomizationUtils& CustomizationUtils) override;

private:
	TSharedPtr<FPropertyRestriction> Restriction;
};

class FMounteaMustImplementDeepClassFilter : public IClassViewerFilter, public TSharedFromThis<FMounteaMustImplementDeepClassFilter>
{
public:
	explicit FMounteaMustImplementDeepClassFilter(const UClass* RequiredInterface, const UClass* BaseClass = UObject::StaticClass());
	virtual bool IsClassAllowed(const FClassViewerInitializationOptions& Options, const UClass* Class,
		TSharedRef<FClassViewerFilterFuncs> FilterFunctions) override;
	virtual bool IsUnloadedClassAllowed(const FClassViewerInitializationOptions& Options,
		TSharedRef<const IUnloadedBlueprintData> ClassData, TSharedRef<FClassViewerFilterFuncs> FilterFunctions) override;

private:
	static bool MayHaveComponentMatch(const IUnloadedBlueprintData& ClassData, const UClass* RequiredInterface);
	void LoadNextBatch();
	void OnBatchLoaded(TArray<FSoftObjectPath> ClassPaths);
	void InvalidateResults();

	TSoftClassPtr<UInterface> InterfaceClass;
	TWeakObjectPtr<const UClass> PropertyBaseClass;
	TArray<FSoftObjectPath> PendingClasses;
	TMap<FSoftObjectPath, TOptional<bool>> Results;
	bool bLoadingClasses = false;
};
