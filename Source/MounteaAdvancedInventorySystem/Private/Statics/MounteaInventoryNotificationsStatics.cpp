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

#include "Definitions/MounteaInventoryJsonKeys.h"

#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationContainerWidgetInterface.h"
#include "Dom/JsonObject.h"
#include "Components/Image.h"
#include "Settings/MounteaAdvancedInventoryThemeConfig.h"
#include "Statics/MounteaInventoryUIStatics.h"
#include "Helpers/MounteaJsonObject.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventoryGlobalConfig.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"

FInventoryNotificationData UMounteaInventoryNotificationsStatics::CreateNotificationFromPayload(const FString& Type, UMounteaJsonObject* Payload)
{
	return BuildNotificationData(Type, Payload);
}

void UMounteaInventoryNotificationsStatics::GetNotificationAppearance(const FInventoryNotificationData& Data,
	EInventoryNotificationCategory& Category, FLinearColor& BackgroundColor, bool& bShowProgressBar, bool& bCanBeClosed)
{
	Category = EInventoryNotificationCategory::EINC_Info;
	BackgroundColor = FLinearColor(0.1f, 0.1f, 0.1f, 0.9f);
	bShowProgressBar = false;
	bCanBeClosed = true;

	if (!IsValid(Data.Payload))
		return;

	int32 severity;
	FString color;
	bool flag;

	if (Data.Payload->GetIntField(FMounteaNotificationBasePayloadJson::Severity, severity) && severity >= 0 && severity < static_cast<int32>(EInventoryNotificationCategory::Default))
		Category = static_cast<EInventoryNotificationCategory>(severity);

	if (Data.Payload->GetStringField(FMounteaNotificationBasePayloadJson::BackgroundColor, color))
		BackgroundColor.InitFromString(color);

	if (Data.Payload->GetBoolField(FMounteaNotificationBasePayloadJson::ShowProgressBar, flag))
		bShowProgressBar = flag;

	if (Data.Payload->GetBoolField(FMounteaNotificationBasePayloadJson::CanBeClosed, flag))
		bCanBeClosed = flag;
}

void UMounteaInventoryNotificationsStatics::ApplyNotificationIcon(UImage* Image, const FInventoryNotificationData& Data,
	UUserWidget* OwnerWidget, bool bUseCategoryIcon)
{
	if (!IsValid(Image))
		return;

	UTexture2D* texture = nullptr;

	if (IsValid(Data.Payload) && bUseCategoryIcon)
	{
		FString categoryId;
		FString subCategoryId;
		Data.Payload->GetStringField(FMounteaNotificationItemContextJson::CategoryId, categoryId);
		Data.Payload->GetStringField(FMounteaNotificationItemContextJson::SubCategoryId, subCategoryId);
		const auto* theme = UMounteaInventoryBaseUIStatics::GetWidgetTheme(OwnerWidget);

		if (!theme)
			theme = UMounteaInventoryUIStatics::GetThemeConfig();

		const auto* category = theme ? theme->CategoryIcons.Find(categoryId) : nullptr;

		if (category)
		{
			const auto* child = category->SubCategories.Find(subCategoryId);

			if (child)
				texture = child->LoadSynchronous();

			if (!texture)
				texture = category->Icon.LoadSynchronous();
		}
	}
	else if (IsValid(Data.Payload))
	{
		FString thumbnail;

		if (Data.Payload->GetStringField(FMounteaNotificationItemContextJson::Thumbnail, thumbnail) && !thumbnail.IsEmpty())
			texture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(thumbnail)).LoadSynchronous();
	}

	if (texture)
	{
		Image->SetBrushFromTexture(texture, false);
		return;
	}

	// The presenter applies the card theme before initialization, so its original brush is the configured fallback.
	if (!IsValid(Image->GetBrush().GetResourceObject()))
		Image->SetVisibility(ESlateVisibility::Collapsed);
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
			LOG_WARNING(TEXT("[MAI-HUD-001] Notification '%s' payload: %s"), *Type, *FString::Join(errors, TEXT(", ")))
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
