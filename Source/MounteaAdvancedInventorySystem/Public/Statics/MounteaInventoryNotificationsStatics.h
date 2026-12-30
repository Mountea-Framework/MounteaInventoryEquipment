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
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationWidgetInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "MounteaInventoryNotificationsStatics.generated.h"

class IMounteaAdvancedInventoryUIManagerInterface;
struct FInventoryNotificationData;
class UUserWidget;
class UMounteaJsonObject;

/**
 * 
 */
class UImage;

UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryNotificationsStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	/*************************************************************/
	/********************* TEMPLATES **********************/
	/*************************************************************/
public:
	/**
	 * Finds the JSON schema selected for a notification in the active Global UI Config.
	 * @param Type Notification type key.
	 * @return Registered schema key, or an empty string when unavailable.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaGetter),
		meta=(MounteaNotificationType),
		meta=(MounteaNotificationTypePin="Type"),
		DisplayName="Get Notification Payload Definition Key")
	static FString GetNotificationPayloadDefinitionKey(const FString& Type);

	/**
	 * Formats a configured notification from a custom feature payload.
	 * @param Type Notification type key in Global UI Config.
	 * @param Payload Optional JSON values for text placeholders and custom card presentation.
	 * @return Prepared card data. Disabled and unknown types are suppressed.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaGetter),
		meta=(MounteaNotificationType),
		meta=(MounteaNotificationTypePin="Type"),
		DisplayName="Create Notification From Payload")
	static FInventoryNotificationData CreateNotificationFromPayload(const FString& Type, UMounteaJsonObject* Payload);

	/**
	 * Reads the card appearance overrides carried by the notification.
	 * @param Data Resolved notification with optional appearance fields.
	 * @param Category Severity used for card styling.
	 * @param BackgroundColor Card background tint.
	 * @param bShowProgressBar Whether to show expiry progress.
	 * @param bCanBeClosed Whether the card offers manual dismissal.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaGetter),
		DisplayName="Get Notification Appearance")
	static void GetNotificationAppearance(const FInventoryNotificationData& Data, EInventoryNotificationCategory& Category,
		FLinearColor& BackgroundColor, bool& bShowProgressBar, bool& bCanBeClosed);

	/**
	 * Applies the card's payload-driven icon, retaining its themed brush when no usable subject icon is available.
	 *
	 * @param Image Image owned by the card, or nullptr to skip icon presentation.
	 * @param Data Notification whose optional payload contains the subject category or thumbnail.
	 * @param OwnerWidget Card whose retained theme supplies the category glyph family.
	 * @param bUseCategoryIcon Whether to select category and subcategory glyphs instead of the item thumbnail.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		DisplayName="Apply Notification Icon")
	static void ApplyNotificationIcon(UImage* Image, const FInventoryNotificationData& Data, UUserWidget* OwnerWidget, bool bUseCategoryIcon = true);

	static FInventoryNotificationData BuildNotificationData(const FString& Type, UMounteaJsonObject* Payload,
		const FFormatNamedArguments& LocalizedArguments = {});
	template<typename ReturnType, typename Func, typename... Args>
	static ReturnType ExecuteIfImplements(UObject* Target, const TCHAR* FunctionName, Func Function, Args&&... args)
	{
		if (!IsValid(Target))
		{
			LOG_ERROR(TEXT("[MAI-HUD-017] [%s] Invalid Target provided!"), FunctionName);
			if constexpr (!std::is_void_v<ReturnType>)
				return ReturnType{};
			else return;
		}

		if (Target->Implements<UMounteaInventoryNotificationWidgetInterface>())
		{
			if constexpr (std::is_void_v<ReturnType>)
			{
				Function(Target, Forward<Args>(args)...);
				return;
			}
			return Function(Target, Forward<Args>(args)...);
		}

		LOG_ERROR(TEXT("[MAI-HUD-018] [%s] Target does not implement 'MounteaInventoryNotificationWidgetInterface'!"), FunctionName);
		if constexpr (!std::is_void_v<ReturnType>)
			return ReturnType{};
		else return;
	}

	/*************************************************************/
	/******************* BLUEPRINTABLE *******************/
	/*************************************************************/
	/**
	 * Adds a notification widget to a notification container.
	 *
	 * @param Container Notification container to update.
	 * @param NewNotification Notification widget to add.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification Container - Add Notification"))
	static void AddNotification(UObject* Container, UUserWidget* NewNotification);

	/**
	 * Removes a notification widget from a notification container.
	 *
	 * @param Container Notification container to update.
	 * @param Notification Notification widget to remove.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification Container - Remove Notification"))
	static void RemoveNotification(UObject* Container, UUserWidget* Notification);

	/**
	 * Clears all notifications from a notification container.
	 *
	 * @param Container Notification container to clear.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification Container - Clear Notifications"))
	static void ClearNotifications(UObject* Container);

	/**
	 * Updates notification container visibility.
	 *
	 * @param Container Notification container to update.
	 * @param bShowContainer Whether the container should be visible.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification Container - Set Visibility"))
	static void SetNotificationsContainerVisibility(UObject* Container, const bool bShowContainer);

	/**
	 * Initializes a notification widget from notification data.
	 *
	 * @param Notification Notification widget to initialize.
	 * @param NotificationData Data used to initialize the notification.
	 * @param Container Container that owns the notification.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification - Create Notification"))
	static void CreateNotification(UObject* Notification, const FInventoryNotificationData& NotificationData, const TScriptInterface<IMounteaInventoryNotificationContainerWidgetInterface>& Container);
	
	/**
	 * Expires a notification widget.
	 *
	 * @param Notification Notification widget to expire.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification - Expire Notification"))
	static void ExpireNotification(UObject* Notification);

	/**
	 * Deletes a notification widget.
	 *
	 * @param Notification Notification widget to delete.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|Notification",
		meta=(MounteaSetter),
		meta=(DisplayName="Notification - Delete Notification"))
	static void DeleteNotification(UObject* Notification);

	
};
