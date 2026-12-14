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
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MounteaInventorySystemStatics.generated.h"

class UMounteaAdvancedInventorySettingsConfig;
/**
 * 
 */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventorySystemStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	static bool CanExecuteCosmeticEvents(const UWorld* WorldContext);

	/** Finds a replicated component on a locally owned actor that can send a client request. */
	template<typename ComponentType>
	static ComponentType* FindClientRequestComponent(UObject* Endpoint, const AActor* Owner)
	{
		if (!IsValid(Owner) || !Owner->GetIsReplicated() || !Owner->HasLocalNetOwner())
			return nullptr;

		auto* component = Cast<ComponentType>(Endpoint);

		if (!component)
			component = Owner->FindComponentByClass<ComponentType>();

		return IsValid(component) && component->GetIsReplicated() ? component : nullptr;
	}

	/** Checks the class itself, then an actor's native and Blueprint default component templates. */
	static bool ClassImplementsInterfaceDeep(const UClass* Class, const UClass* RequiredInterface);
	
public:

	/**
	 * Retrieves the given object if it is of the specified class type.
	 *
	 * This function checks whether the provided Object is of the class type specified by ClassFilter.
	 * If the Object is of the specified class or a subclass thereof, it returns the Object of the specified class and sets bResult to true.
	 * Otherwise, it returns nullptr and sets bResult to false.
	 *
	 * @param Object		The object to check and potentially retrieve.
	 * @param ClassFilter	The class type to check against. Only objects of this class or subclasses will be returned.
	 * @param bResult		(Out) true if the object is of the specified class type; false otherwise.
	 * @return				The casted Object if it is of the specified class type; otherwise, nullptr.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Helpers",
		meta=(ClassFilter="/Script/CoreUObject.Object"),
		meta=(DeterminesOutputType = "ClassFilter"),
		meta=(MounteaGetter),
		DisplayName="Get Object By Class")
	static UObject* GetObjectByClass(UObject* Object, const TSubclassOf<UObject> ClassFilter, bool& bResult);

	/**
	 * Retrieves actually used Inventory Config.
	 * If no Inventory Config is setup, null is returned instead.
	 * 
	 * Inventory Config is to be selected in:
	 * * Project Settings
	 * * * Mountea Inventor & Equipment
	 * 
	 * @return Inventory Config, or null
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Configuration",
		meta=(MounteaGetter),
		DisplayName="Get Inventory Config")
	static UMounteaAdvancedInventorySettingsConfig* GetMounteaAdvancedInventoryConfig();

	/**
	 * Replaces text in a source string using a regular expression.
	 * 
	 * @param Regex The regular expression pattern to search for in the source text.
	 * @param Replacement The text to replace the matched pattern.
	 * @param SourceText The original text where the replacement will occur.
	 * @return The modified text with the replacements applied.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Text",
		meta=(MounteaGetter),
		DisplayName="Replace Regex (Text)")
	static FText ReplaceRegexInText(const FString& Regex, const FText& Replacement, const FText& SourceText);
	static FString EscapeRegexSpecialChars(const FString& Input);

	/**
	 * Replaces string in a source string using a regular expression.
	 * 
	 * @param Regex The regular expression pattern to search for in the source string.
	 * @param Replacement The string to replace the matched pattern.
	 * @param SourceText The original string where the replacement will occur.
	 * @return The modified string with the replacements applied.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Text",
		meta=(MounteaGetter),
		DisplayName="Replace Regex (String)")
	static FString ReplaceRegexInString(const FString& Regex, const FString& Replacement, const FString& SourceText);

	/**
	 * 
	 * @param Source
	 * @param TagIndex 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|GameplayTags",
		meta=(MounteaGetter),
		DisplayName="Get Gameplay Tag")
	static FGameplayTag GetGameplayTag(const FGameplayTagContainer& Source, const int TagIndex = 0);

	/**
	 * Returns whether the tag container is empty or not.
	 * @param Source Container to check
	 * @return True if empty or invalid, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|GameplayTags",
		meta=(MounteaValidate),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Is Tag Container Empty")
	static bool IsTagsContainerEmpty(const FGameplayTagContainer& Source);

	/**
	 * Retrieves an invalid FGuid.
	 *
	 * This function provides a static method to return an invalid/uninitialized FGuid.
	 *
	 * @return An invalid FGuid.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Guid",
		meta=(MounteaGetter),
		meta=(CompactNodeTitle="Invalid Guid"),
		DisplayName="Invalid Guid")
	static FGuid GetInvalidGuid() { return FGuid(); };

	/**
	 * Retrieves the owning actor of a given component.
	 *
	 * This function returns the actor that owns the specified component.
	 * If the component is valid, it retrieves the actor from the component's GetOwner method.
	 *
	 * @param Target The object for which to retrieve the owning actor.
	 * @return The actor that owns the specified component, or nullptr if the component is invalid.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Owner",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Get Owning Actor")
	static AActor* GetOwningActor(const UObject* Target);

	/**
	 * Checks whether the actor represents a local player or belongs to one through its owner chain.
	 * Locally simulated AI and unpossessed pawns do not count as players.
	 *
	 * @param Owner Actor, controller, player state, or pawn to evaluate for local player ownership.
	 * @return True if the actor resolves to a local player controller.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Actor",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Owner"),
		DisplayName="Is Local Player")
	static bool IsLocalPlayer(const AActor* Owner);

	/**
	 * Loads all assets of given class.
	 * 
	 * @param FilterClass Class to filter by.
	 * @return All assets of given class if any exist.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Assets", 
		meta = (DeterminesOutputType = "FilterClass"),
		meta=(MounteaGetter),
		DisplayName="Get Assets")
	static TArray<UObject*> GetAssets(const TSubclassOf<UObject> FilterClass);
		
	/**
	 * Finds the first component on the target actor that implements the requested interface.
	 *
	 * This helper queries all actor components implementing InterfaceFilter and returns the first match.
	 * Use this when you need direct access to the component object itself.
	 *
	 * @param Target			Actor whose components will be searched.
	 * @param InterfaceFilter	Interface class used as the search filter.
	 * @param bResult			(Out) True if at least one matching component was found; false otherwise.
	 * @return					The first matching component, or nullptr if no component matches.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Helpers", 
		meta=(ClassFilter = "Interface"), 
		meta=(DeterminesOutputType = "InterfaceFilter"), 
		meta=(MounteaGetter),
		DisplayName="Get Single Component By Interface")
	static UActorComponent* GetSingleComponentByInterface(const AActor* Target, const TSubclassOf<UInterface> InterfaceFilter, bool& bResult);

	/**
	 * Finds the first implementation of the requested interface on the target object and returns it as a script interface.
	 *
	 * This helper first checks whether the target object itself implements InterfaceFilter.
	 * If not and the target is an actor, it queries actor components implementing InterfaceFilter and wraps the first match
	 * into TScriptInterface, preserving both object and interface pointers for Blueprint/C++ interface calls.
	 *
	 * @param Target			Object to inspect. If this is an actor, actor components are also searched.
	 * @param InterfaceFilter	Interface class used as the search filter.
	 * @param bResult			(Out) True if at least one matching component was found; false otherwise.
	 * @return					Target interface (if implemented by target), otherwise first matching actor component interface, or null interface.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Helpers", 
		meta=(ClassFilter = "Interface"),
		meta=(DefaultToSelf="Target"),
		meta=(DeterminesOutputType = "InterfaceFilter"), 
		meta=(MounteaGetter),
		DisplayName="Get Single Interface By Class")
	static TScriptInterface<IInterface> GetSingleInterfaceByClass(const UObject* Target, const TSubclassOf<UInterface> InterfaceFilter, bool& bResult);
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Helpers", 
		meta=(MounteaGetter),
		DisplayName="Get Object from Interface")
	static UObject* GetObjectFromInterface(const TScriptInterface<IInterface>& Input);
	
#pragma region K2NodeHelpers
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetIntPropertyValue(UObject* Target, FName PropertyName, int32 Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly,Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetInt64PropertyValue(UObject* Target, FName PropertyName, int64 Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly,Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetFloatPropertyValue(UObject* Target, FName PropertyName, float Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetStringPropertyValue(UObject* Target, FName PropertyName, const FString& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetBoolPropertyValue(UObject* Target, FName PropertyName, bool Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetNamePropertyValue(UObject* Target, FName PropertyName, const FName& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetBytePropertyValue(UObject* Target, FName PropertyName, uint8 Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetObjectPropertyValue(UObject* Target, const FName PropertyName, UObject* Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetSoftObjectPropertyValue(UObject* Target, FName PropertyName, const TSoftObjectPtr<UObject>& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetClassPropertyValue(UObject* Target, FName PropertyName, const TSubclassOf<UObject> Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool SetSoftClassPropertyValue(UObject* Target, FName PropertyName, const TSoftClassPtr<UObject>& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads", CustomThunk,
		meta=(CustomStructureParam="Value"),
		meta=(DefaultToSelf="Target"))
	static bool SetGenericStructPropertyValue(UObject* Target, FName PropertyName, const int32& Value);

	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetIntPropertyValue(UObject* Target, FName PropertyName, int32& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetInt64PropertyValue(UObject* Target, FName PropertyName, int64& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetFloatPropertyValue(UObject* Target, FName PropertyName, float& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetStringPropertyValue(UObject* Target, FName PropertyName, FString& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetBoolPropertyValue(UObject* Target, FName PropertyName, bool& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetNamePropertyValue(UObject* Target, FName PropertyName, FName& Value);

	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetBytePropertyValue(UObject* Target, FName PropertyName, uint8& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetObjectPropertyValue(UObject* Target, const FName PropertyName, UObject*& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetSoftObjectPropertyValue(UObject* Target, FName PropertyName, TSoftObjectPtr<UObject>& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetClassPropertyValue(UObject* Target, FName PropertyName, TSubclassOf<UObject>& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads",
		meta=(DefaultToSelf="Target"))
	static bool GetSoftClassPropertyValue(UObject* Target, FName PropertyName, TSoftClassPtr<UObject>& Value);
	
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "Mountea|Inventory & Equipment|Payloads", CustomThunk,
		meta=(CustomStructureParam="Value"),
		meta=(DefaultToSelf="Target"))
	static bool GetGenericStructPropertyValue(UObject* Target, FName PropertyName, int32& Value);

	
	DECLARE_FUNCTION(execSetGenericStructPropertyValue);
	DECLARE_FUNCTION(execGetGenericStructPropertyValue);

#pragma endregion
	
#pragma region Templates
	
public:
	
	template<typename TEnum>
	static constexpr bool HasFlag(const uint8 Value, TEnum Flag)
	{
		static_assert(std::is_enum<TEnum>::value, "TEnum must be an enum type.");
		return (Value & static_cast<uint8>(Flag)) != 0;
	}
	
	template<typename T, typename PropertyType>
	static bool SetPropertyValueInternal(UObject* Target, const FName PropertyName, const T Value)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		PropertyType* typedProperty = CastField<PropertyType>(targetProperty);
		if (!typedProperty)
			return false;

		void* propertyAddress = typedProperty->template ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		typedProperty->SetPropertyValue(propertyAddress, Value);
		return true;
	}
	
	template<typename T, typename PropertyType>
	static bool GetPropertyValueInternal(UObject* Target, const FName PropertyName, T& OutValue)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		PropertyType* typedProperty = CastField<PropertyType>(targetProperty);
		if (!typedProperty)
			return false;

		const void* propertyAddress = typedProperty->template ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		OutValue = typedProperty->GetPropertyValue(propertyAddress);
		return true;
	}
	
	template<typename T>
	static bool SetSoftObjectPropertyValueInternal(UObject* Target, const FName PropertyName, const TSoftObjectPtr<T>& Value)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FSoftObjectProperty* softObjectProperty = CastField<FSoftObjectProperty>(targetProperty);
		if (!softObjectProperty)
			return false;

		// Validate class compatibility
		if (Value.IsValid())
		{
			UObject* loadedObject = Value.LoadSynchronous();
			if (loadedObject && !loadedObject->IsA(softObjectProperty->PropertyClass))
				return false;
		}

		void* propertyAddress = softObjectProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		*static_cast<TSoftObjectPtr<T>*>(propertyAddress) = Value;
		return true;
	}

	template<typename T>
	static bool GetSoftObjectPropertyValueInternal(UObject* Target, const FName PropertyName, TSoftObjectPtr<T>& OutValue)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FSoftObjectProperty* softObjectProperty = CastField<FSoftObjectProperty>(targetProperty);
		if (!softObjectProperty)
			return false;

		const void* propertyAddress = softObjectProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		OutValue = *static_cast<const TSoftObjectPtr<T>*>(propertyAddress);
		return true;
	}
	
	template<typename T>
	static bool SetClassPropertyValueInternal(UObject* Target, const FName PropertyName, const TSubclassOf<T>& Value)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FClassProperty* classProperty = CastField<FClassProperty>(targetProperty);
		if (!classProperty)
			return false;

		// Validate metaclass compatibility
		if (Value && !Value->IsChildOf(classProperty->MetaClass))
			return false;

		void* propertyAddress = classProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		*static_cast<TSubclassOf<T>*>(propertyAddress) = Value;
		return true;
	}

	template<typename T>
	static bool GetClassPropertyValueInternal(UObject* Target, const FName PropertyName, TSubclassOf<T>& OutValue)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FClassProperty* classProperty = CastField<FClassProperty>(targetProperty);
		if (!classProperty)
			return false;

		const void* propertyAddress = classProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		OutValue = *static_cast<const TSubclassOf<T>*>(propertyAddress);
		return true;
	}
	
	template<typename T>
	static bool SetSoftClassPropertyValueInternal(UObject* Target, const FName PropertyName, const TSoftClassPtr<T>& Value)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FSoftClassProperty* softClassProperty = CastField<FSoftClassProperty>(targetProperty);
		if (!softClassProperty)
			return false;

		// Validate metaclass compatibility
		if (Value.IsValid())
		{
			UClass* loadedClass = Value.LoadSynchronous();
			if (loadedClass && !loadedClass->IsChildOf(softClassProperty->MetaClass))
				return false;
		}

		void* propertyAddress = softClassProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		*static_cast<TSoftClassPtr<T>*>(propertyAddress) = Value;
		return true;
	}

	template<typename T>
	static bool GetSoftClassPropertyValueInternal(UObject* Target, const FName PropertyName, TSoftClassPtr<T>& OutValue)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FSoftClassProperty* softClassProperty = CastField<FSoftClassProperty>(targetProperty);
		if (!softClassProperty)
			return false;

		const void* propertyAddress = softClassProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		OutValue = *static_cast<const TSoftClassPtr<T>*>(propertyAddress);
		return true;
	}
	
	static bool SetObjectPropertyValueInternal(UObject* Target, const FName PropertyName, UObject* Value)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FObjectProperty* objectProperty = CastField<FObjectProperty>(targetProperty);
		if (!objectProperty)
			return false;

		// CRITICAL: Validate object class compatibility
		if (Value && !Value->IsA(objectProperty->PropertyClass))
			return false;

		void* propertyAddress = objectProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		objectProperty->SetObjectPropertyValue(propertyAddress, Value);
		return true;
	}
	static bool GetObjectPropertyValueInternal(UObject* Target, const FName PropertyName, UObject*& OutValue)
	{
		if (!IsValid(Target))
			return false;

		UClass* targetClass = Target->GetClass();
		if (!targetClass)
			return false;

		FProperty* targetProperty = targetClass->FindPropertyByName(PropertyName);
		if (!targetProperty)
			return false;

		FObjectProperty* objectProperty = CastField<FObjectProperty>(targetProperty);
		if (!objectProperty)
			return false;

		const void* propertyAddress = objectProperty->ContainerPtrToValuePtr<void>(Target);
		if (!propertyAddress)
			return false;

		OutValue = objectProperty->GetObjectPropertyValue(propertyAddress);
		return true;
	}
	
#pragma endregion 
};
