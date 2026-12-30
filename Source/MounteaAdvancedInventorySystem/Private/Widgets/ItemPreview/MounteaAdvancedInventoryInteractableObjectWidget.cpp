// MounteaAdvancedInventoryInteractableObjectWidget.cpp

#include "Widgets/ItemPreview/MounteaAdvancedInventoryInteractableObjectWidget.h"

#include "AssetDefinitionAssetInfo.h"
#include "Actors/ItemPreview/MounteaAdvancedInventoryItemPreviewRenderer.h"
#include "Actors/ItemPreview/MounteaAdvancedInventoryPreviewEnvironment.h"
#include "Components/Image.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Settings/TemplatesConfig/MounteaAdvancedInventoryInteractiveWidgetConfig.h"
#include "Settings/TemplatesConfig/MounteaAdvancedInventoryPreviewEnvironmentSettings.h"
#include "Statics/MounteaInventoryStatics.h"
#include "Statics/MounteaInventoryUIStatics.h"

void UMounteaAdvancedInventoryInteractableObjectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(false);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::CleanUpPreviewScene()
{
	if (!PreviewScene.IsValid())
		return;
	
	if(RendererActor)
		PreviewScene->GetWorld()->DestroyActor( RendererActor );
	if(EnvironmentActor)
		PreviewScene->GetWorld()->DestroyActor( EnvironmentActor );
	if (PreviewRenderTarget)
		PreviewRenderTarget->MarkAsGarbage();
	
	EnvironmentActor = nullptr;
	RendererActor = nullptr;
	PreviewRenderTarget	= nullptr;
	
	PreviewScene.Reset();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::NativeDestruct()
{
	Super::NativeDestruct();
	CleanUpPreviewScene();
}

bool UMounteaAdvancedInventoryInteractableObjectWidget::InitializeInteractableWidget()
{
	auto templateConfig = UMounteaInventoryUIStatics::GetUITemplateConfig(TEXT("InteractivePreview"));
	if (!templateConfig) return false;

	auto interactiveConfig = Cast<UMounteaAdvancedInventoryInteractiveWidgetConfig>(templateConfig);
	if (!interactiveConfig) return false;
	
	UTextureRenderTarget2D* templateRT = interactiveConfig->DefaultRenderTarget.LoadSynchronous();
	if (!templateRT) return false;

	PreviewRenderTarget = DuplicateObject<UTextureRenderTarget2D>(templateRT, this, TEXT("PreviewRT"));
	PreviewRenderTarget->UpdateResourceImmediate(true);
	
	const auto previewMaterial = interactiveConfig->DefaultRenderTargetMaterial.LoadSynchronous();
	if (!previewMaterial) return false;
	
	ControlSettings = interactiveConfig->PreviewCameraControlSettings;

	if (!EnvironmentActorClass)
		EnvironmentActorClass = interactiveConfig->EnvironmentActor.LoadSynchronous();
	if (!EnvironmentActorClass)
		EnvironmentActorClass = AMounteaAdvancedInventoryPreviewEnvironment::StaticClass();
	
	if (!RendererActorClass)
		RendererActorClass = interactiveConfig->RendererActor.LoadSynchronous();
	if (!RendererActorClass)
		RendererActorClass = AMounteaAdvancedInventoryItemPreviewRenderer::StaticClass();

	PreviewRenderTarget->ClearColor = FLinearColor::Transparent;

	PreviewMaterialInstance = UMaterialInstanceDynamic::Create(previewMaterial, this);
	PreviewMaterialInstance->SetTextureParameterValue(TEXT("SceneCapture"), PreviewRenderTarget);
	
	PreviewScene = MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues()
		.SetLightBrightness(EnvironmentActorClass ? 0.0f : 3.0f)
		.SetSkyBrightness(EnvironmentActorClass ? 0.0f : 1.0f)
	);
	UWorld* previewWorld = PreviewScene->GetWorld();
	
	if (EnvironmentActorClass)
		EnvironmentActor = previewWorld->SpawnActor<AMounteaAdvancedInventoryPreviewEnvironment>(EnvironmentActorClass);
	
	const auto environmentalSettings = interactiveConfig->EnvironmentSettings.LoadSynchronous();
	if (EnvironmentActor && environmentalSettings)
		EnvironmentActor->InitializeFromSettings(interactiveConfig->EnvironmentSettings.LoadSynchronous());
	
	RendererActor = previewWorld->SpawnActor<AMounteaAdvancedInventoryItemPreviewRenderer>(RendererActorClass);
	if (!IsValid(RendererActor))
	{
		CleanUpPreviewScene();
		return false;
	}
	
	PreviewScene->UpdateCaptureContents();
	
	RendererActor->SetRenderTarget(PreviewRenderTarget);
	PreviewImage->SetBrushFromMaterial(PreviewMaterialInstance);

	if (ControlSettings.bAutoStartTick)
		StartPreview();
	
	return true;
}

void UMounteaAdvancedInventoryInteractableObjectWidget::SetPreviewMesh(UStaticMesh* StaticMesh) const
{
	if (RendererActor)
		RendererActor->SetStaticMesh(StaticMesh);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::SetPreviewSkeletalMesh(USkeletalMesh* SkeletalMesh) const
{
	if (RendererActor)
		RendererActor->SetSkeletalMesh(SkeletalMesh);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ClearPreview() const
{
	if (RendererActor)
		RendererActor->ClearMesh();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::StartPreview()
{
	if (!PreviewScene.IsValid() || !IsValid(RendererActor))
	{
		LOG_ERROR(TEXT("[MAI-PRV-001] Preview scene or renderer actor is invalid!"));
		return;
	}
	const UWorld* contextWorld = GetWorld();
	if (!contextWorld) return;
	
	if (FMath::IsNearlyZero(LastInteractionTime))
		LastInteractionTime = GetWorld()->GetTimeSeconds();
		
	if (!contextWorld->GetTimerManager().IsTimerActive(TimerHandle_PreviewTick) && !FMath::IsNearlyEqual(ControlSettings.PreviewTickFrequency, 0.f, KINDA_SMALL_NUMBER))
	{
		const float interval = 1.f / ControlSettings.PreviewTickFrequency;
		contextWorld->GetTimerManager().SetTimer(
			TimerHandle_PreviewTick,
			this,
			&UMounteaAdvancedInventoryInteractableObjectWidget::TickPreview,
			interval,
			true
		);

		FVector4 currentValues;
		this->RendererActor->GetCurrentValues(currentValues);
		this->CurrentZoom = currentValues.X;
		this->CurrentCameraHeight = currentValues.Y;
		this->CurrentYaw = currentValues.Z;
		this->CurrentPitch = currentValues.W;
	}
}

void UMounteaAdvancedInventoryInteractableObjectWidget::PausePreview()
{
	if (const UWorld* contextWorld = GetWorld())
		contextWorld->GetTimerManager().ClearTimer(TimerHandle_PreviewTick);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::TickPreview()
{
	if (!PreviewScene || !RendererActor)
		return;
	
	const float currentTime = GetWorld()->GetTimeSeconds();
	if ((currentTime - LastInteractionTime) > ControlSettings.IdleThreshold)
	{
		PausePreview();
		return;
	}
	
	PreviewScene->UpdateCaptureContents();
	RendererActor->CaptureScene();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::UpdateLastInteractionAndStartPreview()
{
	if (const UWorld* contextWorld = GetWorld())
	{
		LastInteractionTime = contextWorld->GetTimeSeconds();
		StartPreview();
	}
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ResetCameraToDefaults()
{
	if (!RendererActor)
		return;
	
	if (RendererActor)
	{
		RendererActor->ResetToDefaults();
		RendererActor->CaptureScene();
	}

	FVector4 currentValues;
	this->RendererActor->GetCurrentValues(currentValues);
	this->CurrentZoom = currentValues.X;
	this->CurrentCameraHeight = currentValues.Y;
	this->CurrentYaw = currentValues.Z;
	this->CurrentPitch = currentValues.W;
	this->ViewPitch = this->CurrentPitch;

	OnPreviewReset();
}

bool UMounteaAdvancedInventoryInteractableObjectWidget::CanConsumeNativeInput() const
{
	return IsValid(RendererActor);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessRotationInput(const FVector2f& Delta)
{
	this->ApplyViewRotation(Delta * this->ControlSettings.CameraRotationSensitivity);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ApplyViewRotation(const FVector2f& DeltaDegrees)
{
	if (!this->RendererActor || !this->ControlSettings.bAllowRotation)
		return;

	const float pitchLimit = FMath::Min(this->ControlSettings.RotationLimits.Y, AMounteaAdvancedInventoryItemPreviewRenderer::MaxPreviewPitch);
	const float nextPitch = FMath::Clamp(this->ViewPitch - DeltaDegrees.Y, -pitchLimit, pitchLimit);
	const FRotator rotation = this->RendererActor->AddViewRotation(DeltaDegrees.X, nextPitch - this->ViewPitch);
	this->ViewPitch = nextPitch;
	this->CurrentYaw = rotation.Yaw;
	this->CurrentPitch = rotation.Pitch;

	this->UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessHeightInput(const FVector2f& Delta)
{
	if (!RendererActor || !ControlSettings.bAllowHeightAdjustment) return;
	
	const float heightSensitivity = ControlSettings.CameraHeightSensitivity;
	const float heightIncrement = (Delta.Y > 0) ? heightSensitivity : -heightSensitivity;
	
	CurrentCameraHeight = FMath::Clamp(CurrentCameraHeight + heightIncrement, -ControlSettings.HeightLimit, ControlSettings.HeightLimit);
	RendererActor->SetCameraHeight(CurrentCameraHeight);
	UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessZoomInput(const float Delta)
{
	if (!RendererActor || !ControlSettings.bAllowZoom) return;
	
	const float zoomRange = (ControlSettings.ZoomLimits.Y + ControlSettings.ZoomLimits.X) / 2;
	const float stepPerUnit = zoomRange / 10.0f;
	const float zoomDelta = Delta * stepPerUnit;
	
	CurrentZoom = FMath::Clamp(CurrentZoom + zoomDelta, ControlSettings.ZoomLimits.X, ControlSettings.ZoomLimits.Y);
	
	RendererActor->SetCameraDistance(CurrentZoom);
	UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessAnalogRotation(const FVector2f& AnalogInput, const float DeltaTime)
{
	const float adjustedSpeed = this->ControlSettings.RotationLimits.Y / FMath::Max(this->CurrentZoom, SMALL_NUMBER);
	this->ApplyViewRotation(AnalogInput * (adjustedSpeed * DeltaTime));
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessAnalogHeight(const float AnalogInput, const float DeltaTime)
{
	if (!RendererActor || !ControlSettings.bAllowHeightAdjustment) return;
	
	const float heightSpeed = ControlSettings.HeightLimit * (ControlSettings.ZoomLimits.Y - ControlSettings.ZoomLimits.X);
	const float adjustedSpeed = heightSpeed / FMath::Max(CurrentZoom, SMALL_NUMBER);
	
	CurrentCameraHeight = FMath::Clamp(CurrentCameraHeight + AnalogInput * adjustedSpeed * DeltaTime, -ControlSettings.HeightLimit, ControlSettings.HeightLimit);
	RendererActor->SetCameraHeight(CurrentCameraHeight);
	UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::ProcessAnalogZoom(const float AnalogInput, const float DeltaTime)
{
	if (!RendererActor || !ControlSettings.bAllowZoom) return;
	
	const float zoomRange = ControlSettings.ZoomLimits.Y - ControlSettings.ZoomLimits.X;
	const float unitsToTraverseFullRange = 10.0f;
	const float stepPerUnit = zoomRange / unitsToTraverseFullRange;
	const float zoomDelta = AnalogInput * stepPerUnit * DeltaTime * 10.0f;
	
	CurrentZoom = FMath::Clamp(CurrentZoom - zoomDelta, ControlSettings.ZoomLimits.X, ControlSettings.ZoomLimits.Y);
	
	RendererActor->SetCameraDistance(CurrentZoom);
	UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::SetCameraRotationAbsolute(const float YawNormalized, const float PitchNormalized)
{
	if (!this->RendererActor)
		return;

	const float rotationLimit = this->ControlSettings.RotationLimits.Y;
	const float pitchLimit = AMounteaAdvancedInventoryItemPreviewRenderer::MaxPreviewPitch;
	this->CurrentYaw = FMath::Lerp(-rotationLimit, rotationLimit, YawNormalized);
	this->CurrentPitch = FMath::Clamp(FMath::Lerp(-rotationLimit, rotationLimit, PitchNormalized), -pitchLimit, pitchLimit);
	this->ViewPitch = this->CurrentPitch;

	this->RendererActor->SetCameraRotation(this->CurrentYaw, this->CurrentPitch);
	this->UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::SetCameraHeightAbsolute(const float HeightNormalized)
{
	if (!RendererActor) return;
	
	CurrentCameraHeight = FMath::Lerp(-ControlSettings.HeightLimit, ControlSettings.HeightLimit, HeightNormalized);
	RendererActor->SetCameraHeight(CurrentCameraHeight);
	UpdateLastInteractionAndStartPreview();
}

void UMounteaAdvancedInventoryInteractableObjectWidget::SetCameraZoomAbsolute(const float ZoomNormalized)
{
	if (!RendererActor) return;
	
	CurrentZoom = FMath::Lerp(ControlSettings.ZoomLimits.X, ControlSettings.ZoomLimits.Y, ZoomNormalized);
	RendererActor->SetCameraDistance(CurrentZoom);
	UpdateLastInteractionAndStartPreview();
}

FReply UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnMouseMove(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (!CanConsumeNativeInput()) return FReply::Unhandled();
	
	const FVector2f currentMousePos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2f mouseDelta = currentMousePos - LastMousePosition;
	
	if (bIsMousePressed)
	{
		ProcessRotationInput(mouseDelta);
		LastMousePosition = currentMousePos;
		return FReply::Handled();
	}
	else if (bIsMiddleMousePressed)
	{
		ProcessHeightInput(mouseDelta);
		LastMousePosition = currentMousePos;
		return FReply::Handled();
	}
	
	LastMousePosition = currentMousePos;
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (!CanConsumeNativeInput()) return FReply::Unhandled();
	
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsMousePressed = true;
		UpdateLastInteractionAndStartPreview();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	else if (InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
	{
		bIsMiddleMousePressed = true;
		UpdateLastInteractionAndStartPreview();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnMouseButtonUp(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (!CanConsumeNativeInput()) return FReply::Unhandled();
	
	if (bIsMousePressed && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsMousePressed = false;
		UpdateLastInteractionAndStartPreview();
		return FReply::Handled().ReleaseMouseCapture();
	}
	else if (bIsMiddleMousePressed && InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
	{
		bIsMiddleMousePressed = false;
		UpdateLastInteractionAndStartPreview();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnMouseWheel(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (!CanConsumeNativeInput()) return FReply::Unhandled();
	
	ProcessZoomInput(InMouseEvent.GetWheelDelta());
	return FReply::Handled();
}

FReply UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnFocusReceived(const FGeometry& InGeometry,
	const FFocusEvent& InFocusEvent)
{
	StartPreview();
	return Super::NativeOnFocusReceived(InGeometry, InFocusEvent);
}

void UMounteaAdvancedInventoryInteractableObjectWidget::NativeOnFocusLost(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnFocusLost(InFocusEvent);
	PausePreview();
}