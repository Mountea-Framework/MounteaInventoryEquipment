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

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/Widgets/Notification/MounteaInventoryNotificationContainerWidgetInterface.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Helpers/MounteaJsonObject.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Settings/MounteaAdvancedInventoryThemeConfig.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"
#include "Statics/MounteaInventoryNotificationsStatics.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

class FMounteaNotificationCardLifecycle : public IAutomationLatentCommand
{
public:
	explicit FMounteaNotificationCardLifecycle(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (Stage == 0)
		{
			if (!GEditor || GEditor->PlayWorld)
			{
				Test->AddError(TEXT("Notification card smoke test requires an idle editor."));
				return true;
			}
			Settings.Reset(DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage()));
			Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone);
			Settings->SetRunUnderOneProcess(true);
			Settings->SetPlayNumberOfClients(1);
			Settings->bAutoCompileBlueprintsOnLaunch = false;
			FRequestPlaySessionParams request;
			request.EditorPlaySettings = Settings.Get();
			request.GlobalMapOverride = TEXT("/Engine/Maps/Entry");
			request.GameModeOverride = AGameModeBase::StaticClass();
			request.bAllowOnlineSubsystem = false;
			GEditor->RequestPlaySession(request);
			Deadline = FPlatformTime::Seconds() + 45.0;
			Stage = 1;
			return false;
		}

		if (Stage == 5)
			return !GEditor->PlayWorld || FPlatformTime::Seconds() > Deadline;

		if (FPlatformTime::Seconds() > Deadline)
		{
			Test->AddError(TEXT("Timed out validating the notification card lifecycle."));
			return Finish();
		}

		UWorld* world = GEditor->PlayWorld;
		auto* player = world ? world->GetFirstPlayerController() : nullptr;
		if (!player || !player->GetLocalPlayer())
			return false;

		if (Stage == 1)
		{
			const auto cardClass = LoadClass<UUserWidget>(nullptr,
				TEXT("/MounteaAdvancedInventorySystem/WBP/V3/Notifications/WBP_V3_NotificationCard.WBP_V3_NotificationCard_C"));
			const auto containerClass = LoadClass<UUserWidget>(nullptr,
				TEXT("/MounteaAdvancedInventorySystem/WBP/NotificationSystem/WBP_NotificationsContainer.WBP_NotificationsContainer_C"));
			if (!Test->TestNotNull(TEXT("Load saved V3 notification card"), cardClass) ||
				!Test->TestNotNull(TEXT("Load saved notification container"), containerClass))
				return Finish();

			Container.Reset(CreateWidget<UUserWidget>(player, containerClass));
			Timed.Reset(CreateWidget<UUserWidget>(player, cardClass));
			Persistent.Reset(CreateWidget<UUserWidget>(player, cardClass));
			if (!Test->TestNotNull(TEXT("Create notification container"), Container.Get()) ||
				!Test->TestNotNull(TEXT("Create timed notification card"), Timed.Get()) ||
				!Test->TestNotNull(TEXT("Create persistent notification card"), Persistent.Get()))
				return Finish();

			Theme.Reset(NewObject<UMounteaAdvancedInventoryThemeConfig>());
			ParentTexture.Reset(UTexture2D::CreateTransient(8, 8));
			ChildTexture.Reset(UTexture2D::CreateTransient(8, 8));
			FMounteaThemeCategoryIcons icons;
			icons.Icon = ParentTexture.Get();
			icons.SubCategories.Add(TEXT("Child"), ChildTexture.Get());
			Theme->CategoryIcons.Add(TEXT("NotificationTest"), icons);
			UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(Timed.Get(), Theme.Get());
			UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(Persistent.Get(), Theme.Get());
			Container->AddToViewport();
			UMounteaInventoryNotificationsStatics::SetNotificationsContainerVisibility(Container.Get(), true);
			FInventoryNotificationData data;
			data.Text = FText::FromString(TEXT("Timed notification smoke"));
			data.SubText = FText::FromString(TEXT("Captured subject without an inventory"));
			data.bFireAndForget = true;
			data.ExpireDuration = 1.5f;
			auto* payload = NewObject<UMounteaJsonObject>();
			payload->SetStringField(TEXT("categoryId"), TEXT("NotificationTest"), payload);
			payload->SetStringField(TEXT("subCategoryId"), TEXT("Child"), payload);
			data.Payload = payload;
			UMounteaInventoryNotificationsStatics::CreateNotification(Timed.Get(), data, Container.Get());
			UMounteaInventoryNotificationsStatics::AddNotification(Container.Get(), Timed.Get());
			data.Text = FText::FromString(TEXT("Persistent notification smoke"));
			data.bFireAndForget = false;
			data.ExpireDuration = 0.1f;
			UMounteaInventoryNotificationsStatics::CreateNotification(Persistent.Get(), data, Container.Get());
			UMounteaInventoryNotificationsStatics::AddNotification(Container.Get(), Persistent.Get());
			StartedAt = world->GetTimeSeconds();
			Stage = 2;
			return false;
		}

		const float elapsed = world->GetTimeSeconds() - StartedAt;
		if (Stage == 2 && elapsed >= 0.7f)
		{
			Test->TestTrue(TEXT("Container is displayed in the PIE viewport"), Container->IsInViewport());
			Test->TestTrue(TEXT("Timed card has a live Slate widget"), Timed->GetCachedWidget().IsValid());
			Test->TestNotNull(TEXT("Timed card is attached to the displayed container"), Timed->GetParent());
			Test->TestNotNull(TEXT("Persistent card is attached to the displayed container"), Persistent->GetParent());
			Test->TestTrue(TEXT("Timed card starts its one expiry timer"), HasActiveTimer(Timed.Get(), world));
			Test->TestFalse(TEXT("Persistent card never starts an expiry timer"), HasActiveTimer(Persistent.Get(), world));
			auto* image = Cast<UImage>(Timed->WidgetTree->FindWidget(TEXT("ImageIcon_ItemThumbnail")));
			if (Test->TestNotNull(TEXT("Saved V3 category image exists"), image))
				Test->TestEqual(TEXT("Payload selects the child glyph from the owning card theme"), image->GetBrush().GetResourceObject(), static_cast<UObject*>(ChildTexture.Get()));
			bool foundText = false;
			TArray<UWidget*> widgets;
			Timed->WidgetTree->GetAllWidgets(widgets);
			for (auto* widget : widgets)
			{
				const auto* text = Cast<UTextBlock>(widget);
				foundText |= text && text->GetText().ToString() == TEXT("Timed notification smoke");
			}
			Test->TestTrue(TEXT("Saved Blueprint displays the supplied primary text"), foundText);
			Stage = 3;
		}

		if (Stage == 3 && elapsed >= 3.0f)
		{
			Test->TestNull(TEXT("Timed card expires and is removed after its exit animation"), Timed->GetParent());
			Test->TestNotNull(TEXT("Persistent card survives beyond its unused expiry duration"), Persistent->GetParent());
			UMounteaInventoryNotificationsStatics::ExpireNotification(Persistent.Get());
			Stage = 4;
		}

		if (Stage == 4 && elapsed >= 4.5f)
		{
			Test->TestNull(TEXT("Persistent card supports explicit dismissal"), Persistent->GetParent());
			return Finish();
		}
		return false;
	}

private:
	bool HasActiveTimer(UUserWidget* Card, UWorld* World) const
	{
		const auto* property = FindFProperty<FStructProperty>(Card->GetClass(), TEXT("ExpirationTimerHandle"));
		if (!property)
		{
			Test->AddError(TEXT("Saved V3 card has no expiration timer handle."));
			return false;
		}
		return World->GetTimerManager().IsTimerActive(*property->ContainerPtrToValuePtr<FTimerHandle>(Card));
	}

	bool Finish()
	{
		if (Container.IsValid())
			Container->RemoveFromParent();
		Timed.Reset();
		Persistent.Reset();
		Container.Reset();
		Theme.Reset();
		ParentTexture.Reset();
		ChildTexture.Reset();
		GEditor->RequestEndPlayMap();
		Deadline = FPlatformTime::Seconds() + 15.0;
		Stage = 5;
		return false;
	}

	FAutomationTestBase* Test;
	TStrongObjectPtr<ULevelEditorPlaySettings> Settings;
	TStrongObjectPtr<UUserWidget> Container;
	TStrongObjectPtr<UUserWidget> Timed;
	TStrongObjectPtr<UUserWidget> Persistent;
	TStrongObjectPtr<UMounteaAdvancedInventoryThemeConfig> Theme;
	TStrongObjectPtr<UTexture2D> ParentTexture;
	TStrongObjectPtr<UTexture2D> ChildTexture;
	int32 Stage = 0;
	double Deadline = 0.0;
	float StartedAt = 0.0f;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaV3NotificationCardTest, "Mountea.InventorySystemEditor.Notification.V3CardLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaV3NotificationCardTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FMounteaNotificationCardLifecycle(this));
	return true;
}

#endif
