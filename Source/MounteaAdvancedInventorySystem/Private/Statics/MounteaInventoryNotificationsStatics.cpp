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


#include "Statics/MounteaInventoryNotificationsStatics.h"

#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationContainerWidgetInterface.h"
#include "Dom/JsonObject.h"
#include "Helpers/MounteaJsonObject.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"

FInventoryNotificationData UMounteaInventoryNotificationsStatics::CreateNotificationFromPayload(const FString& Type, UMounteaJsonObject* Payload)
{
	return BuildNotificationData(Type, Payload);
}

FString UMounteaInventoryNotificationsStatics::GetNotificationPayloadDefinitionKey(const FString& Type)
{
	const auto* config = UMounteaInventoryBaseUIStatics::GetGlobalUIConfig();
	const auto* entry = config ? config->FindNotificationConfig(Type) : nullptr;

	if (!entry || entry->PayloadDefinitionKey.IsEmpty())
		return FString();

	const auto* definitions = UMounteaAdvancedInventoryJsonStatics::GetGlobalJsonConfig();

	if (definitions && definitions->JsonObjectDefinitions.Contains(entry->PayloadDefinitionKey))
		return entry->PayloadDefinitionKey;

	return FString();
}

FInventoryNotificationData UMounteaInventoryNotificationsStatics::BuildNotificationData(const FString& Type,
	UMounteaJsonObject* Payload, const FFormatNamedArguments& LocalizedArguments)
{
	FInventoryNotificationData data;
	const auto* config = UMounteaInventoryBaseUIStatics::GetGlobalUIConfig();
	const auto* entry = config ? config->FindNotificationConfig(Type) : nullptr;

	if (!entry || !entry->bIsEnabled)
	{
		data.bIsSuppressed = true;
		return data;
	}

	data.Payload = Payload;
	FFormatNamedArguments arguments = LocalizedArguments;

	if (IsValid(Payload))
	{
		const auto object = Payload->GetSharedJsonObject();

		if (object.IsValid())
		{
			for (const auto& field : object->Values)
			{
				if (!field.Value.IsValid() || arguments.Contains(field.Key))
					continue;

				switch (field.Value->Type)
				{
					case EJson::Number:
						arguments.Add(field.Key, field.Value->AsNumber());
						break;
					case EJson::Boolean:
						arguments.Add(field.Key, FText::AsCultureInvariant(field.Value->AsBool() ? TEXT("true") : TEXT("false")));
						break;
					case EJson::String:
						arguments.Add(field.Key, FText::FromString(field.Value->AsString()));
						break;
					default:
						break;
				}
			}
		}
	}

	if (IsValid(Payload) && !entry->PayloadDefinitionKey.IsEmpty())
	{
		TArray<FString> errors;

		if (!UMounteaAdvancedInventoryJsonStatics::ValidateJsonObjectAgainstDefinitionKey(Payload, entry->PayloadDefinitionKey, errors))
			LOG_WARNING(TEXT("Notification '%s' payload: %s"), *Type, *FString::Join(errors, TEXT(", ")))
	}

	auto format = [&arguments](const FText& Pattern)
	{
		if (!Pattern.ToString().Contains(TEXT("{")))
			return Pattern;

		return FText::Format(Pattern, arguments);
	};

	data.Text = format(entry->Text);
	data.SubText = format(entry->SubText);
	data.ExpireDuration = entry->ExpireDuration;
	data.bFireAndForget = entry->bFireAndForget;
	data.WidgetClassOverride = entry->NotificationWidgetClassOverride;
	return data;
}


void UMounteaInventoryNotificationsStatics::CreateNotification(
	UObject* Notification,	const FInventoryNotificationData& NotificationData, const TScriptInterface<IMounteaInventoryNotificationContainerWidgetInterface>& Container)
{
	if (!IsValid(Notification))
		return;

	if (Notification->Implements<UMounteaInventoryNotificationWidgetInterface>())
		return IMounteaInventoryNotificationWidgetInterface::Execute_CreateNotification(Notification, NotificationData, Container);
}

void UMounteaInventoryNotificationsStatics::ExpireNotification(UObject* Notification)
{
	if (!IsValid(Notification))
		return;

	if (Notification->Implements<UMounteaInventoryNotificationWidgetInterface>())
		return IMounteaInventoryNotificationWidgetInterface::Execute_ExpireNotification(Notification);
}

void UMounteaInventoryNotificationsStatics::DeleteNotification(UObject* Notification)
{
	if (!IsValid(Notification))
		return;

	if (Notification->Implements<UMounteaInventoryNotificationWidgetInterface>())
		return IMounteaInventoryNotificationWidgetInterface::Execute_DeleteNotification(Notification);
}

void UMounteaInventoryNotificationsStatics::AddNotification(UObject* Container, UUserWidget* NewNotification)
{
	if (!IsValid(Container))
		return;

	if (Container->Implements<UMounteaInventoryNotificationContainerWidgetInterface>())
		return IMounteaInventoryNotificationContainerWidgetInterface::Execute_AddNotification(Container, NewNotification);
}

void UMounteaInventoryNotificationsStatics::RemoveNotification(UObject* Container, UUserWidget* Notification)
{
	if (!IsValid(Container))
		return;

	if (Container->Implements<UMounteaInventoryNotificationContainerWidgetInterface>())
		return IMounteaInventoryNotificationContainerWidgetInterface::Execute_RemoveNotification(Container, Notification);
}

void UMounteaInventoryNotificationsStatics::ClearNotifications(UObject* Container)
{
	if (!IsValid(Container))
		return;

	if (Container->Implements<UMounteaInventoryNotificationContainerWidgetInterface>())
		return IMounteaInventoryNotificationContainerWidgetInterface::Execute_ClearNotifications(Container);
}

void UMounteaInventoryNotificationsStatics::SetNotificationsContainerVisibility(UObject* Container,
	const bool bShowContainer)
{
	if (!IsValid(Container))
		return;

	if (Container->Implements<UMounteaInventoryNotificationContainerWidgetInterface>())
		return IMounteaInventoryNotificationContainerWidgetInterface::Execute_SetNotificationsContainerVisibility(Container, bShowContainer);
}
