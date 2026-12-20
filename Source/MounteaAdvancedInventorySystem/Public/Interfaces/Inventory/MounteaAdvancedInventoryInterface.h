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
#include "Definitions/MounteaAdvancedInventoryNotification.h"
#include "Definitions/MounteaInventoryItem.h"
#include "UObject/Interface.h"
#include "MounteaAdvancedInventoryInterface.generated.h"

class UMounteaInventoryItemTemplate;

/**
 * FInventoryItemSearchParams defines search criteria for locating inventory items.
 * Search parameters support multiple filtering methods including GUID, template, tags, category,
 * and rarity for flexible item queries within inventory systems.
 *
 * @see [Item Search](https://mountea.tools/docs/AdvancedInventoryEquipmentSystem/ItemSearch)
 * @see IMounteaAdvancedInventoryInterface
 * @see UMounteaInventoryItemTemplate
 */
USTRUCT(BlueprintType)
struct FInventoryItemSearchParams
{
	GENERATED_BODY()

	FInventoryItemSearchParams()
		: bSearchByGuid(false)
		, bSearchByTemplate(false)
		, bSearchByTags(false)
		, bRequireAllTags(false)
		, bSearchByCategory(false)
		, bSearchByRarity(false)
	{
	}

	explicit FInventoryItemSearchParams(const FGuid& InGuid)
		: bSearchByGuid(true)
		, ItemGuid(InGuid)
		, bSearchByTemplate(false)
		, bSearchByTags(false)
		, bRequireAllTags(false)
		, bSearchByCategory(false)
		, bSearchByRarity(false)
	{}

	explicit FInventoryItemSearchParams(UMounteaInventoryItemTemplate* const InTemplate)
		: bSearchByGuid(false)
		, bSearchByTemplate(true)
		, Template(InTemplate)
		, bSearchByTags(false)
		, bRequireAllTags(false)
		, bSearchByCategory(false)
		, bSearchByRarity(false)
	{}

	explicit FInventoryItemSearchParams(const FGameplayTagContainer& InTags, const bool bInRequireAllTags = false)	
		: bSearchByGuid(false)
		, bSearchByTemplate(false)
		, bSearchByTags(true)
		, Tags(InTags)
		, bRequireAllTags(bInRequireAllTags)
		, bSearchByCategory(false)
		, bSearchByRarity(false)
	{}

	FInventoryItemSearchParams(const FGuid& InGuid, UMounteaInventoryItemTemplate* const InTemplate, const FGameplayTagContainer& InTags, const bool bInRequireAllTags = false)
		: bSearchByGuid(true)
		, ItemGuid(InGuid)
		, bSearchByTemplate(true)
		, Template(InTemplate)
		, bSearchByTags(true)
		, Tags(InTags)
		, bRequireAllTags(bInRequireAllTags)
		, bSearchByCategory(false)
		, bSearchByRarity(false)
	{
	}

	/**
	 * Enables filtering inventory item search results by a specific item GUID.
	 *
	 * When set, the search criteria will use ItemGuid to match an exact inventory item identifier.
	 * Leave disabled to ignore GUID matching and rely on other enabled search filters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bSearchByGuid : 1;

	/**
	 * Unique identifier used to match a specific inventory item during search operations.
	 *
	 * ItemGuid is evaluated when GUID-based searching is enabled and is compared against
	 * the stored GUID of inventory items to locate an exact item instance.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	FGuid ItemGuid;

	/**
	 * Enables filtering inventory item search results by item template.
	 *
	 * When set, the search criteria will use the configured template to match inventory items
	 * created from or associated with that template. Leave disabled to ignore template matching
	 * and rely on other enabled search filters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bSearchByTemplate : 1;

	/**
	 * Item template used as the target value for template-based inventory searches.
	 *
	 * When template searching is enabled, inventory items are matched against this template pointer
	 * to locate items created from or associated with the specified item definition.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	TObjectPtr<UMounteaInventoryItemTemplate> Template;

	/**
	 * Enables filtering inventory item search results by gameplay tags.
	 *
	 * When set, the search criteria will use the configured tag container to match inventory items
	 * with corresponding inventory tags. Tag matching behavior may require any matching tag or all
	 * specified tags depending on the configured tag requirement flag.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bSearchByTags : 1;

	/**
	 * Gameplay tags used as criteria for inventory item search filtering.
	 *
	 * When tag-based searching is enabled, items are matched against this container using their
	 * custom inventory data tags. Matching can require either any tag or all tags depending on
	 * the configured tag requirement flag.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search",
		meta=(Categories="Mountea_Inventory"))
	FGameplayTagContainer Tags;

	/**
	 * Determines whether tag-based inventory searches must match every specified gameplay tag.
	 *
	 * When enabled, matching items must contain all tags from the search tag container.
	 * When disabled, items may match if they contain at least one of the specified tags.
	 * This option is evaluated only when tag-based searching is enabled.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bRequireAllTags : 1;

	/**
	 * Enables filtering inventory item search results by item category.
	 *
	 * When set, the search criteria will use the configured category value to match inventory items
	 * assigned to that category. Leave disabled to ignore category matching and rely on other enabled
	 * search filters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bSearchByCategory : 1;

	/**
	 * Category identifier used as criteria for inventory item search filtering.
	 *
	 * When category-based searching is enabled, inventory items are matched against this value
	 * by comparing it with the category identifier defined by their item template.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	FString CategoryId;

	/**
	 * Enables filtering inventory item search results by item rarity.
	 *
	 * When set, the search criteria will use the configured rarity value to match inventory items
	 * assigned to that rarity. Leave disabled to ignore rarity matching and rely on other enabled
	 * search filters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	uint8 bSearchByRarity : 1;

	/**
	 * Rarity identifier used as criteria for inventory item search filtering.
	 *
	 * When rarity-based searching is enabled, inventory items are matched against this value
	 * by comparing it with the rarity identifier defined by their item template.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Search")
	FString RarityId;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemAdded, const FMounteaInventoryItem&, AddedItem);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemRemoved, const FMounteaInventoryItem&, RemovedItem);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnItemQuantityChanged, const FMounteaInventoryItem&, Item, int32, OldQuantity, int32, NewQuantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnItemDurabilityChanged, const FMounteaInventoryItem&, Item, float, OldDurability, float, NewDurability);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNotificationProcessed, const FInventoryNotificationData&, NotificationData);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaInventoryItemAddedBinding, const FMounteaInventoryItem&, AddedItem);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaInventoryItemRemovedBinding, const FMounteaInventoryItem&, RemovedItem);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FMounteaInventoryItemQuantityChangedBinding, const FMounteaInventoryItem&, Item, int32, OldQuantity, int32, NewQuantity);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FMounteaInventoryItemDurabilityChangedBinding, const FMounteaInventoryItem&, Item, float, OldDurability, float, NewDurability);
DECLARE_DYNAMIC_DELEGATE_OneParam(FMounteaInventoryNotificationProcessedBinding, const FInventoryNotificationData&, NotificationData);

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UMounteaAdvancedInventoryInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IMounteaAdvancedInventoryInterface defines comprehensive inventory management operations.
 * Inventory interfaces provide item addition, removal, searching, quantity management, durability handling,
 * and notification processing with event broadcasting for complete inventory system functionality.
 *
 * @see [Inventory Interface](https://mountea.tools/docs/advancedinventoryequipmentsystem/inventorysystem/inventorysystem/)
 * @see UMounteaInventoryComponent
 * @see FInventoryItem
 */
class MOUNTEAADVANCEDINVENTORYSYSTEM_API IMounteaAdvancedInventoryInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	// --- Actor functions ------------------------------

	/**
	 * Returns the actor that owns this inventory.
	 *
	 * @return Owning actor, or nullptr if no actor can be resolved.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Get Owning Actor")
	AActor* GetOwningActor() const;
	virtual AActor* GetOwningActor_Implementation() const = 0;

	// --- Core Inventory Functions ------------------------------

	/**
	* Adds an item to the inventory
	* @param Item The item to add
	* @return True if item was added successfully
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Add Item")
	bool AddItem(const FMounteaInventoryItem& Item);
	virtual bool AddItem_Implementation(const FMounteaInventoryItem& Item) = 0;

	/**
	* Removes an item from inventory
	* @param ItemGuid GUID of item to remove
	* @return True if item was removed
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Remove Item")
	bool RemoveItem(const FGuid& ItemGuid);
	virtual bool RemoveItem_Implementation(const FGuid& ItemGuid) = 0;

	/**
	 * Drops items from this inventory into the inventory of a newly spawned actor.
	 * @param ItemGuid Identifier of the stack in this inventory.
	 * @param Quantity Number of units to drop together.
	 * @return True when the full quantity was dropped on authority.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Drop Item")
	bool DropItem(const FGuid& ItemGuid, int32 Quantity = 1);
	virtual bool DropItem_Implementation(const FGuid& ItemGuid, int32 Quantity) = 0;

	/**
	 * Gives the target inventory a quantity of this stack, then debits this inventory after acceptance.
	 * @param Target Inventory receiving the item.
	 * @param ItemGuid Identifier of the stack in this inventory.
	 * @param Quantity Maximum number of units to transfer.
	 * @return Number of units transferred on authority.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Transfer Item")
	int32 ItemTransfer(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity = 1);
	virtual int32 ItemTransfer_Implementation(const TScriptInterface<IMounteaAdvancedInventoryInterface>& Target, const FGuid& ItemGuid, int32 Quantity) = 0;

	/**
	* Checks if can add item to inventory
	* @param Item Item to check
	* @return True if item can be added
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Can Add Item")
	bool CanAddItem(const FMounteaInventoryItem& Item) const;
	virtual bool CanAddItem_Implementation(const FMounteaInventoryItem& Item) const = 0;

	/**
	* Adds an item from template
	* @param Template The template to create item from
	* @param Quantity Amount to add
	* @param Durability Initial durability
	* @return True if item was added successfully
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Add Item From Template")
	bool AddItemFromTemplate(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1, const float Durability = 1.f);
	virtual bool AddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1, const float Durability = 1.f) = 0;

	/**
	* Removes items by template
	* @param Template Template to match
	* @param Quantity Amount to remove
	* @return True if items were removed
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Remove Item From Template")
	bool RemoveItemFromTemplate(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1);
	virtual bool RemoveItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1) = 0;

	/**
	* Checks if can add item from template
	* @param Template Template to check
	* @param Quantity Amount to validate
	* @return True if item can be added
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Can Add Item From Template")
	bool CanAddItemFromTemplate(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1) const;
	virtual bool CanAddItemFromTemplate_Implementation(UMounteaInventoryItemTemplate* Template, const int32 Quantity = 1) const = 0;

	/**
	 * Finds the first inventory item matching the supplied search conditions.
	 *
	 * @param SearchParams Search conditions used to locate the item.
	 * @return Matching item value, or a default-constructed item if none is found.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Search",
		DisplayName="Find Item")
	FMounteaInventoryItem FindItem(const FInventoryItemSearchParams& SearchParams) const;
	virtual FMounteaInventoryItem FindItem_Implementation(const FInventoryItemSearchParams& SearchParams) const = 0;

	/**
	* Finds item index based on Search conditions.
	* @param SearchParams Search params to search by.
	* @return Found item index or -1
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Search",
		DisplayName="Find Item Index")
	int32 FindItemIndex(const FInventoryItemSearchParams& SearchParams) const;
	virtual int32 FindItemIndex_Implementation(const FInventoryItemSearchParams& SearchParams) const = 0;

	/**
	* Finds items based on Search conditions.
	* @param SearchParams Search params to search by.
	* @return Found items or empty array
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Search",
		DisplayName="Find Items")
	TArray<FMounteaInventoryItem> FindItems(const FInventoryItemSearchParams& SearchParams) const;
	virtual TArray<FMounteaInventoryItem> FindItems_Implementation(const FInventoryItemSearchParams& SearchParams) const = 0;

	/**
	* Gets all items in inventory
	* @return Array of inventory items
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Get All Items")
	TArray<FMounteaInventoryItem> GetAllItems() const;
	virtual TArray<FMounteaInventoryItem> GetAllItems_Implementation() const = 0;

	/**
	* Clears all items from inventory
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Clear Inventory")
	void ClearInventory();
	virtual void ClearInventory_Implementation() = 0;

	/**
	 * Checks if an item matching the provided search parameters exists in the inventory.
	 *
	 * @param SearchParams The search parameters used to locate the item.
	 * @return True if an item matching the search parameters exists in the inventory, false otherwise.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Management",
		DisplayName="Has Item")
	bool HasItem(const FInventoryItemSearchParams& SearchParams) const;
	virtual bool HasItem_Implementation(const FInventoryItemSearchParams& SearchParams) const = 0;

	// --- Item Stack Management ------------------------------

	/**
	* Increases item quantity
	* @param ItemGuid Target item GUID
	* @param Amount Amount to increase
	* @return True if successful
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Stack",
		DisplayName="Increase Item Quantity")
	bool IncreaseItemQuantity(const FGuid& ItemGuid, int32 Amount = 1);
	virtual bool IncreaseItemQuantity_Implementation(const FGuid& ItemGuid, int32 Amount = 1) = 0;
	
	/**
	* Decreases item quantity
	* @param ItemGuid Target item GUID
	* @param Amount Amount to decrease
	* @return True if successful
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Stack",
		DisplayName="Decrease Item Quantity")
	bool DecreaseItemQuantity(const FGuid& ItemGuid, int32 Amount = 1);
	virtual bool DecreaseItemQuantity_Implementation(const FGuid& ItemGuid, int32 Amount = 1) = 0;

	// --- Durability Management ------------------------------

	/**
	* Modifies item durability
	* @param ItemGuid Target item GUID
	* @param DeltaDurability Change in durability
	* @return True if successful
	*/
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Durability",
		DisplayName="Modify Item Durability")
	bool ModifyItemDurability(const FGuid& ItemGuid, float DeltaDurability);
	virtual bool ModifyItemDurability_Implementation(const FGuid& ItemGuid, float DeltaDurability) = 0;

	
	// --- Notification Management ------------------------------

	/**
	 * Processes an enabled inventory notification and routes it to the appropriate cosmetic notification listeners.
	 *
	 * @param Notification Notification payload, including its configuration, item, type and amount change.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Mountea|Inventory & Equipment|Inventory|Notifications",
		DisplayName="Process Inventory Notification")
	void ProcessInventoryNotification(const FInventoryNotificationData& Notification);
	virtual void ProcessInventoryNotification_Implementation(const FInventoryNotificationData& Notification) = 0;

	// --- Events	------------------------------
	virtual FOnItemAdded& GetOnItemAddedEventHandle() = 0;
	virtual FOnItemRemoved& GetOnItemRemovedEventHandle() = 0;
	virtual FOnItemQuantityChanged& GetOnItemQuantityChangedEventHandle() = 0;
	virtual FOnItemDurabilityChanged& GetOnItemDurabilityChangedEventHandle() = 0;
	virtual FOnNotificationProcessed& GetOnNotificationProcessedEventHandle() = 0;
};
