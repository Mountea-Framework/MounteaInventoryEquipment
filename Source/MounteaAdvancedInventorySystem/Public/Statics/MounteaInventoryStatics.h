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
#include "Definitions/MounteaInventoryBaseDataTypes.h"
#include "Interfaces/Inventory/MounteaAdvancedInventoryInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "MounteaInventoryStatics.generated.h"

class UMounteaAdvancedInventorySettings;
class UMounteaAdvancedInventorySettingsConfig;
class UMounteaInventoryDropConfig;
class UMounteaSelectableInventoryItemAction;
class UMounteaCallbackInventoryItemAction;
class UMounteaInventoryScriptableAction;
class UMounteaJsonObject;

enum class EInventoryNotificationCategory : uint8;
enum class EInventoryNotificationType : uint8;

UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	
#pragma region ItemActions
	/**
	 * Creates an independent invocation from a configured action and an already prepared payload.
	 * @param Owner Object that owns the runtime invocation.
	 * @param ConfiguredAction Action whose class and authored settings are copied.
	 * @param Payload Execution data supplied to initialization and execution.
	 * @param Subject Optional original selection retained separately for callbacks.
	 * @return Initialized invocation, or nullptr if creation or initialization failed.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Owner"),
		DisplayName="Create Initialized Scriptable Action")
	static UMounteaInventoryScriptableAction* CreateInitializedScriptableAction(UObject* Owner,
		UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Payload, const UMounteaJsonObject* Subject = nullptr);
	
	/**
	 * Creates a fresh action for an activation and initializes it using the provider's subject data.
	 * @param Target Object implementing the item action context interface.
	 * @param ConfiguredAction Action containing the authored configuration.
	 * @param Subject Selection captured for this activation.
	 * @return Initialized instance, or nullptr if the provider or action rejects the request.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Create Initialized Item Action")
	static UMounteaInventoryScriptableAction* CreateInitializedItemAction(
		UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaItemActionContextInterface")) UObject* Target,
		UMounteaInventoryScriptableAction* ConfiguredAction, const UMounteaJsonObject* Subject);

	/**
	 * Executes a fresh invocation once using its captured context.
	 * @param Target Initialized runtime action returned by Create Initialized Item Action.
	 * @return True if execution was accepted.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaSetter),
		meta=(Keywords="start"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Execute Inventory Action")
	static bool ExecuteInventoryAction(UMounteaInventoryScriptableAction* Target);

	/**
	 * Runs a fresh configured callback using the response and the queued action's captured subject.
	 * @param QueuedAction Pending invocation that owns the callback configuration.
	 * @param Response Response delivered when the pending action completes.
	 * @return True when the callback initialized and executed successfully.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaSetter),
		DisplayName="Execute Item Action Callback")
	static bool ExecuteItemActionCallback(UMounteaSelectableInventoryItemAction* QueuedAction, UMounteaJsonObject* Response);

	/**
	 * Looks up the current inventory item identified by the invocation's captured subject.
	 * @param Action Invocation whose original inventory and item are requested.
	 * @param Inventory Inventory containing the item.
	 * @param Item Current item including quantity and tags.
	 * @return True when the inventory and item still exist.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaGetter),
		DisplayName="Resolve Item Action Target")
	static bool ResolveItemActionTarget(UMounteaInventoryScriptableAction* Action, TScriptInterface<IMounteaAdvancedInventoryInterface>& Inventory, FMounteaInventoryItem& Item);

	/**
	 * Checks whether an invocation is currently inside its one-shot execute event.
	 * @param Action Invocation to check.
	 * @return True while the invocation is executing.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaValidate),
		DisplayName="Is Item Action Executing")
	static bool IsItemActionExecuting(UMounteaInventoryScriptableAction* Action);

	/** C++ only: builds an "InventoryActionSubject" payload for the given owner object and item GUID. Returns nullptr on failure. */
	static UMounteaJsonObject* CreateItemActionPayload(UObject* Owner, const FGuid& ItemGuid);
	
	/**
	 * Returns the gameplay tags configured for the action.
	 * 
	 * @param Target Scriptable action to inspect.
	 * @return Action tags, or an empty container if the action is invalid.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(MounteaGetter),
		DisplayName="Get Inventory Action Tags")
	static FGameplayTagContainer GetInventoryActionTags(UMounteaInventoryScriptableAction* Target);

#pragma endregion
	
	//------------------------------------------------------------------------------------------

#pragma region Bindings

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Item Added")
	static bool BindToOnItemAdded(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemAddedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From On Item Added")
	static bool UnbindFromOnItemAdded(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemAddedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Item Removed")
	static bool BindToOnItemRemoved(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemRemovedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From On Item Removed")
	static bool UnbindFromOnItemRemoved(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemRemovedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Item Quantity Changed")
	static bool BindToOnItemQuantityChanged(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemQuantityChangedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From On Item Quantity Changed")
	static bool UnbindFromOnItemQuantityChanged(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemQuantityChangedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Item Durability Changed")
	static bool BindToOnItemDurabilityChanged(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemDurabilityChangedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From On Item Durability Changed")
	static bool UnbindFromOnItemDurabilityChanged(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryItemDurabilityChangedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Notification Processed")
	static bool BindToOnNotificationProcessed(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryNotificationProcessedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Bindings",
		meta=(MounteaBinding),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From On Notification Processed")
	static bool UnbindFromOnNotificationProcessed(UPARAM(meta=(MustImplement="/Script/MounteaAdvancedInventorySystem.MounteaAdvancedInventoryInterface")) UObject* Target, const FMounteaInventoryNotificationProcessedBinding& Binding);

#pragma endregion

#pragma region Category
	
	/**
	 * Returns Category Data if category exists.
	 * You can search for 
	 * 
	 * @param CategoryName Category to search data for.
	 * @param ParentCategory Optional parent category. If left empty, only first level categories are searched.
	 * @param bResult Returns whether this operation was success or not.
	 * @return Category data structure.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Config", 
		meta=(MounteaGetter),
		meta=(MounteaInventoryCategoryPin="CategoryName", MounteaInventoryParentCategoryPin="ParentCategory"),
		DisplayName="Get Category Data")
	static FInventoryCategoryData GetInventoryCategoryData(const FString& CategoryName, const FString ParentCategory, 
		UPARAM(DisplayName="Success") bool& bResult);
	
#pragma endregion
	
#pragma region Settings
	// --- Settings & Configuration
	
	/**
	 * Retrieves the configuration settings for the Mountea Inventory System.
	 * Provides access to inventory-related configurations such as inventory types, rarities, and categories.
	 *
	 * @return - A reference to the Mountea Advanced Inventory Settings configuration object
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Config", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Settings")
	static UMounteaAdvancedInventorySettings* GetInventorySettings();

	/**
	 * Retrieves the advanced configuration settings for the Mountea Inventory System.
	 * Facilitates access to inventory-specific configurations like inventory types, rarities, and categories.
	 *
	 * @return - A pointer to the Mountea Advanced Inventory Settings configuration object
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Config", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Settings Config")
	static UMounteaAdvancedInventorySettingsConfig* GetInventorySettingsConfig();

	/**
	 * Retrieves configuration asset from the Mountea Inventory Confiration
	 *
	 * @param Key Identifier to search the config by.
	 * @return - A pointer to the Configuration Asset or null
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Config",
		meta=(MounteaGetter),
		meta=(MounteaTemplateConfig),
		DisplayName="Get Template Config")
	static UPrimaryDataAsset* GetTemplateConfig(const FString& Key);

	/**
	 * Loads the Drop entry from the active inventory gameplay settings.
	 * @return The configured drop settings, or nullptr if the entry is missing or has the wrong type.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Config",
		meta=(MounteaGetter),
		DisplayName="Get Drop Config")
	static UMounteaInventoryDropConfig* GetDropConfig();
	
#pragma endregion
	
#pragma region Inventory

	/**
	 * Finds the nearest inventory on the target, an actor component, or a related owner.
	 * Widgets start with their owning pawn, controller and player state. Actors follow ownership
	 * and possession links, including a controller's pawn. Each object is checked once across up to eight levels.
	 *
	 * @param Target The object to query for the advanced inventory interface.
	 *
	 * @return The resolved inventory interface, or an empty interface if no inventory is available.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Inventory|Helpers",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Get Inventory Interface")
	static TScriptInterface<IMounteaAdvancedInventoryInterface> GetInventoryInterface(UObject* Target);
	
	/**
	 * Creates a new inventory item associated with the given unique identifier.
	 * This item is NOT valid item! This is to simplify searching for item related data!
	 * 
	 * @param ItemGuid - The globally unique identifier (GUID) for the new item
	 * @return - A new inventory item initialized with the specified GUID
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Inventory|Helpers", 
		meta = (Keywords = "construct,build,make", NativeMakeFunc), 
		meta=(MounteaGetter),
		DisplayName="New Inventory Item")
	static FMounteaInventoryItem NewInventoryItem(const FGuid& ItemGuid);

	/**
	 * Checks if the specified flags are set in the value.
	 * @param Value - The value to check
	 * @param FlagMask - The flag(s) to check for
	 * @return - True if all flags in the mask are set in the value
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mountea|Inventory & Equipment|Inventory|Helpers", 
		meta=(MounteaGetter),
		DisplayName="Has Inventory Flags")
	static bool HasInventoryFlags(const uint8 Value, UPARAM(meta = (Bitmask, BitmaskEnum="/Script/MounteaAdvancedInventorySystem.EInventoryItemFlags")) const int32 FlagMask)
	{
		return (Value & FlagMask) == FlagMask;
	}
	
	/**
	 * Returns the owning actor for this Dialogue Inventory Component.
	 * @param Target The inventory interface to execute on
	 * @return The owning actor for this Dialogue Inventory Component.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaGetter),
		DisplayName="Get Owning Actor")
	static AActor* GetOwningActor(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target);

	/**
	 * Adds an item to the inventory
	 * @param Target The inventory interface to execute on
	 * @param Item The item to add
	 * @return True if item was added successfully
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Add Item")
	static bool AddItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FMounteaInventoryItem& Item);

	/**
	 * Removes an item from inventory
	 * @param Target The inventory interface to execute on
	 * @param ItemGuid GUID of item to remove
	 * @return True if item was removed
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Remove Item")
	static bool RemoveItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid);

	/**
	 * Drops a stack through the source inventory. An owning client sends the request to the server.
	 * @param Source Inventory holding the stack.
	 * @param ItemGuid Identifier of the stack to drop.
	 * @param Quantity Number of units to place in one actor.
	 * @return True when the drop succeeds on authority or the owning client submits the request.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management",
		meta=(MounteaSetter),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Drop Item")
	static bool DropItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source, const FGuid& ItemGuid, int32 Quantity = 1);

	/**
	 * Transfers a stack through its source inventory. A client submits the request through an owned inventory.
	 * @param Source Inventory holding the stack.
	 * @param Target Inventory receiving the stack.
	 * @param ItemGuid Identifier of the source stack.
	 * @param Quantity Maximum number of units to move.
	 * @return Number of units transferred on authority. Client requests are asynchronous and return zero.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management",
		meta=(MounteaSetter),
		DisplayName="Transfer Item")
	static int32 TransferItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Source,
		const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity = 1);

	/** Returns a detached stack for the quantity that fits on authority, or an invalid item if it cannot be transferred. */
	static FMounteaInventoryItem PrepareItemForTransfer(const TScriptInterface<const IMounteaAdvancedInventoryInterface>& Source,
		const TScriptInterface<const IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity);

	/**
	 * Checks if can add item to inventory
	 * @param Target The inventory interface to execute on
	 * @param Item Item to check
	 * @return True if item can be added
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaValidate),
		DisplayName="Can Add Item")
	static bool CanAddItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FMounteaInventoryItem& Item);

	/**
	 * Adds an item from template
	 * @param Target The inventory interface to execute on
	 * @param Template The template to create item from
	 * @param Quantity Amount to add
	 * @param Durability Initial durability
	 * @return True if item was added successfully
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Add Item From Template")
	static bool AddItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, 
		const int32 Quantity = 1, const float Durability = 1.f);

	/**
	 * Removes items by template
	 * @param Target The inventory interface to execute on
	 * @param Template Template to match
	 * @param Quantity Amount to remove
	 * @return True if items were removed
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Remove Item From Template")
	static bool RemoveItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, 
		const int32 Quantity = 1);

	/**
	 * Checks if can add item from template
	 * @param Target The inventory interface to execute on
	 * @param Template Template to check
	 * @param Quantity Amount to validate
	 * @return True if item can be added
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaValidate),
		DisplayName="Can Add Item From Template")
	static bool CanAddItemFromTemplate(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, UMounteaInventoryItemTemplate* Template, 
		const int32 Quantity = 1);

	/**
	 * Finds item based on Search conditions.
	 * @param Target The inventory interface to execute on
	 * @param SearchParams Search params to search by.
	 * @return Found item or nullptr
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Search", 
		meta=(MounteaGetter),
		DisplayName="Find Item")
	static FMounteaInventoryItem FindItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams);

	/**
	 * Finds item index based on Search conditions.
	 * @param Target The inventory interface to execute on
	 * @param SearchParams Search params to search by.
	 * @return Found item index or -1
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Search", 
		meta=(MounteaGetter),
		DisplayName="Find Item Index")
	static int32 FindItemIndex(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams);
	
	/**
	 * Finds items based on Search conditions.
	 * @param Target The inventory interface to execute on
	 * @param SearchParams Search params to search by.
	 * @return Found items or empty array
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Search", 
		meta=(MounteaGetter),
		DisplayName="Find Items")
	static TArray<FMounteaInventoryItem> FindItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams);

	/**
	 * Gets all items in inventory
	 * @param Target The inventory interface to execute on
	 * @return Array of inventory items
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaGetter),
		DisplayName="Get All Items")
	static TArray<FMounteaInventoryItem> GetAllItems(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target);

	/**
	 * Checks if the inventory is empty.
	 *
	 * @param Target The inventory interface to execute on
	 * @return True if the target object exists and the inventory contains no items, false otherwise
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management",
		meta=(MounteaValidate),
		DisplayName="Is Empty")
	static bool IsInventoryEmpty(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target);

	/**
	 * Clears all items from inventory
	 * @param Target The inventory interface to execute on
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaSetter),
		DisplayName="Clear Inventory")
	static void ClearInventory(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target);

	/**
	 * Checks if the provided Inventory Interface contains an item matching the specified search parameters.
	 *
	 * @param Target The inventory interface to execute on.
	 * @param SearchParams The parameters to filter and match the desired item in the inventory.
	 * @return True if the specified item exists in the inventory, False otherwise.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Management", 
		meta=(MounteaGetter),
		DisplayName="Has Item")
	static bool HasItem(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryItemSearchParams& SearchParams);
	
#pragma endregion 
	
#pragma region Item
	
	/**
	 * Increases item quantity
	 * @param Target The inventory interface to execute on
	 * @param ItemGuid Target item GUID
	 * @param Amount Amount to increase
	 * @return True if successful
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item|Quantity",
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Increase Item Quantity")
	static bool IncreaseItemQuantity(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, 
		UPARAM(meta=(UIMin=1,ClampMin=1)) int32 Amount = 1);

	/**
	 * Decreases item quantity
	 * @param Target The inventory interface to execute on
	 * @param ItemGuid Target item GUID
	 * @param Amount Amount to decrease, must be positive number!
	 * @return True if successful
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item|Quantity",
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Decrease Item Quantity")
	static bool DecreaseItemQuantity(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, 
		UPARAM(meta=(UIMin=1,ClampMin=1)) int32 Amount = 1);

	/**
	 * Modifies item durability
	 * @param Target The inventory interface to execute on
	 * @param ItemGuid Target item GUID
	 * @param DeltaDurability Change in durability
	 * @return True if successful
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Item|Durability",
		BlueprintAuthorityOnly,
		meta=(MounteaSetter), 
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Modify Item Durability")
	static bool ModifyItemDurability(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, 
		UPARAM(meta=(UIMin=0.f,ClampMin=0.f)) float DeltaDurability);
	
#pragma endregion
	
#pragma region Notification
	
	/**
	 * Processes inventory notification
	 * @param Target The inventory interface to execute on
	 * @param Notification The notification to process
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Inventory|Notifications", 
		meta=(MounteaSetter),
		DisplayName="Process Inventory Notification")
	static void ProcessInventoryNotification(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FInventoryNotificationData& Notification);

	/**
	 * Builds inventory feedback from a configured type and a snapshot of the requested item.
	 * Missing items retain the requested identity and use the configured text fallback.
	 *
	 * @param Type Notification type key in the Global UI Config.
	 * @param SourceInventory Inventory used to resolve the item at construction time.
	 * @param ItemGuid Original item instance identifier, including when the item no longer exists.
	 * @param QuantityDelta Display amount; its absolute value is used by existing quantity templates.
	 * @return Formatted notification, or a suppressed result for an invalid source, missing type or disabled config.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Notifications",
		meta=(MounteaGetter),
		meta=(MounteaNotificationType),
		meta=(MounteaNotificationTypePin="Type"),
		DisplayName="Create Inventory Notification Data")
	static FInventoryNotificationData CreateNotificationData(const FString& Type, const TScriptInterface<IMounteaAdvancedInventoryInterface>& SourceInventory,
		const FGuid& ItemGuid, const int32 QuantityDelta);

	/** Native snapshot path for producers that already hold the item, including pre-removal callbacks. */
	static FInventoryNotificationData CreateNotificationDataFromItem(const FString& Type, const TScriptInterface<IMounteaAdvancedInventoryInterface>& SourceInventory,
		const FMounteaInventoryItem& Item, const int32 QuantityDelta, const float DurabilityDelta = 0.0f);
#pragma endregion 
	
	/**
	 * Translates Inventory to list of Items.
	 * Add some additional info.
	 * 
	 * @param Target Inventory interface.
	 * @return A message that provides details about inventory content.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Inventory To String")
	static FString InventoryToString(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target);
	
	// --- Item
	
	/**
	 * Translates Inventory Item to string.
	 * @param Item Item to be translated to String.
	 * @return  String representation of the Inventory Item.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Inventory Item To String")
	static FString InventoryItemToString(const FMounteaInventoryItem& Item);

	/**
	 * 
	 * @param Item 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Category")
	static FInventoryCategory GetInventoryCategory(const FMounteaInventoryItem& Item);

	/**
	 * 
	 * @param Item 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Category Key")
	static FString GetInventoryCategoryKey(const FMounteaInventoryItem& Item);

	/**
	 * 
	 * @param Item 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Rarity")
	static FInventoryRarity GetInventoryRarity(const FMounteaInventoryItem& Item);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Rarity Key")
	static FString GetInventoryRarityKey(const FMounteaInventoryItem& Item);

	/**
	 * Retrieves the display name of the specified inventory item.
	 * This name represents how the item is identified or labeled in the inventory system.
	 *
	 * @param Item - A reference to the inventory item for which the name is to be retrieved
	 * @return - The display name of the specified inventory item as an FText object
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Item Name")
	static FText GetInventoryItemName(const FMounteaInventoryItem& Item);

	/**
	 * Retrieves a short descriptive text for the specified inventory item.
	 * This text provides a concise summary of the item's key information.
	 *
	 * @param Item - The inventory item for which the short information is to be retrieved.
	 * @return - A localized text containing the short info of the specified inventory item.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Item Short Info")
	static FText GetInventoryItemShortInfo(const FMounteaInventoryItem& Item);

	/**
	 * Retrieves a detailed description of the specified inventory item.
	 * Provides a comprehensive string representation of the item's attributes, suitable for display in UI or logs.
	 *
	 * @param Item - The inventory item for which detailed information is to be retrieved.
	 * @return - A localized text representation containing the long description of the specified inventory item.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Item Long Info")
	static FText GetInventoryItemLongInfo(const FMounteaInventoryItem& Item);

	/**
	 * Retrieves the cover image associated with a specified inventory item.
	 * This method provides access to the visual representation of the inventory item if a cover image is assigned.
	 *
	 * @param Item - The inventory item for which the cover image is to be retrieved.
	 * @return - A pointer to the UTexture2D representing the cover image of the inventory item.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Inventory Item Cover")
	static UTexture2D* GetInventoryItemCover(const FMounteaInventoryItem& Item);
	
	/**
	 * Determines whether the provided inventory item is valid.
	 * Validity is based on the item's internal validation rules.
	 *
	 * @param Item - The inventory item to be evaluated for validity
	 * @return - True if the inventory item is valid, false otherwise
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaValidate),
		DisplayName="Is Inventory Item Valid")
	static bool IsInventoryItemValid(const FMounteaInventoryItem& Item);

	/**
	 * Retrieves the actions associated with a specified inventory item.
	 * This function returns an array of Inventory Action data representing the actions that can be performed on the item.
	 * Actions must implement the `MounteaAdvancedInventoryItemActionInterface` interface.
	 *
	 * @param Item - The inventory item for which to retrieve the associated actions
	 * @return - An array of Inventory Action data containing the item actions
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Get Item Actions")
	static TArray<UMounteaCallbackInventoryItemAction*> GetItemActions(const FMounteaInventoryItem& Item);
	
	/**
	 * Retrieves the actions associated with a specified inventory item which are allowed to be displayed in UI.
	 * This function returns an array of Inventory Action data representing the actions that can be performed on the item.
	 * Actions must implement the `MounteaAdvancedInventoryItemActionInterface` interface.
	 *
	 * @param Item - The inventory item for which to retrieve the associated actions
	 * @return - An array of Inventory Action data containing the item actions which can be displayed in UI
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		meta=(Keywords="selectable,display"),
		DisplayName="Get Displayable Item Actions")
	static TArray<UMounteaSelectableInventoryItemAction*> GetDisplayableItemActions(const FMounteaInventoryItem& Item);
	
	/**
	 * Retrieves the Custom Data Tags Container, which serves a purpose of being a write/read container for
	 * transient data, like `QuestItem` for items, which are not by default Quest Items.
	 *
	 * @param Item - The inventory item for which to retrieve the associated actions
	 * @return The custom data tags associated with this item
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Item - Get Item Custom Data")
	static FGameplayTagContainer GetItemCustomData(const FMounteaInventoryItem& Item);

	// --- Items
	
	/**
	 * Sorts provided Inventory Items based on Sorting Criteria.
	 * 
	 * Defaults:
	 * * Name
	 * * Value
	 * * Weight
	 * * Rarity
	 * 
	 * @param Items List of cached Items. This is to avoid touching the "source" Items, so we rather sort temp. data.
	 * @param SortingCriteria Defines what criteria are applied
	 * @return Sorted Items.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item", 
		meta=(MounteaGetter),
		DisplayName="Sort Inventory Items")
	static TArray<FMounteaInventoryItem> SortInventoryItems(const TArray<FMounteaInventoryItem>& Items, const TArray<FInventorySortCriteria>& SortingCriteria );

	/**
	 * Extracts valid item GUIDs from the provided inventory items.
	 *
	 * @param Items Inventory items to read GUIDs from.
	 * @param Errors Descriptions of items skipped because they are invalid or have invalid GUIDs.
	 * @return GUIDs from valid inventory items.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Item",
		meta=(MounteaGetter),
		DisplayName="Get Inventory Item Guids")
	static TArray<FGuid> GetInventoryItemGuids(const TArray<FMounteaInventoryItem>& Items, UPARAM(DisplayName="Errors") TArray<FString>& Errors);
	
#pragma region ItemTemplate

	/**
	 * Retrieve JSON manifest of the Inventory Item Template.
	 * 
	 * @param ItemTemplate Template to read JSON from
	 * @return Returns JSON manifest of the Item Template if already written.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|Inventory|Item Actions",
		meta=(DisplayName="Get Item Template Json"), 
		meta=(MounteaGetter))
	static FString ItemTemplate_GetItemTemplateJson(UMounteaInventoryItemTemplate* ItemTemplate);
	
	static bool ItemTemplate_CalculateItemTemplateJson(UMounteaInventoryItemTemplate* ItemTemplate);
	
#pragma endregion

};
