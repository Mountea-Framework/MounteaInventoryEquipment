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

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Actors/ItemPreview/MounteaAdvancedInventoryItemPreviewRenderer.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/World.h"
#include "Misc/ScopeExit.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaItemPreviewRotationTest, "Mountea.InventorySystem.ItemPreview.ViewRelativeRotation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaItemPreviewRotationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper testWorld;
	if (!TestTrue(TEXT("Create preview world"), testWorld.CreateTestWorld(EWorldType::GamePreview)))
		return false;

	ON_SCOPE_EXIT
	{
		testWorld.ForwardErrorMessages(this);
		testWorld.DestroyTestWorld(true);
	};

	auto* renderer = testWorld.GetTestWorld()->SpawnActor<AMounteaAdvancedInventoryItemPreviewRenderer>();
	if (!TestNotNull(TEXT("Spawn item preview renderer"), renderer))
		return false;

	auto* pivot = renderer->PreviewPivotComponent.Get();
	auto* camera = renderer->SceneCaptureComponent.Get();
	renderer->SetCameraRotation(90.f, 0.f);
	const FQuat initial = pivot->GetComponentQuat();

	// At a quarter turn, the item's local right axis is perpendicular to screen right.
	renderer->AddViewRotation(0.f, 30.f);
	const FQuat tilt = pivot->GetComponentQuat() * initial.Inverse();
	TestTrue(TEXT("Vertical movement uses screen right after yaw"), tilt.Equals(FRotator(30, 0, 0).Quaternion(), 1.e-5));

	camera->SetWorldRotation(FRotator(-15, 35, 20));
	const FQuat view = camera->GetComponentQuat();
	const auto checkMovement = [&](float yaw, float pitch, const TCHAR* description)
	{
		const FQuat before = view.Inverse() * pivot->GetComponentQuat();
		renderer->AddViewRotation(yaw, pitch);
		const FQuat after = view.Inverse() * pivot->GetComponentQuat();
		TestTrue(description, (after * before.Inverse()).Equals(FRotator(pitch, yaw, 0).Quaternion(), 1.e-5));
	};

	checkMovement(25.f, 0.f, TEXT("Horizontal movement follows the tilted camera's up axis"));
	checkMovement(0.f, -15.f, TEXT("Vertical movement follows the tilted camera's right axis"));
	checkMovement(0.f, 15.f, TEXT("Reversing vertical input undoes the same rotation"));
	checkMovement(-25.f, 0.f, TEXT("Reversing horizontal input undoes the same rotation"));
	TestTrue(TEXT("Reversing the sequence preserves orientation"), pivot->GetComponentQuat().Equals(tilt * initial, 1.e-5));
	return true;
}

#endif
