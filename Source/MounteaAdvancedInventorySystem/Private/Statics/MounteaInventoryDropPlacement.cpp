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

#include "Statics/MounteaInventoryDropPlacement.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"

FBox FMounteaInventoryDropPlacement::BuildTemplateBounds(UClass* ActorClass, const FQuat& Rotation,
	const FVector& MinimumExtent, TArray<const UPrimitiveComponent*>& PrimitiveTemplates, TArray<FBox>& TemplateBounds)
{
	PrimitiveTemplates.Reset();
	AActor::GetActorClassDefaultComponents<UPrimitiveComponent>(ActorClass, PrimitiveTemplates);

	// SCS templates do not have live attachment links. Resolve their authored parents before calculating bounds.
	TMap<const USceneComponent*, const USceneComponent*> templateParents;
	TMap<const USceneComponent*, FName> templateSockets;
	TMap<FName, const USceneComponent*> namedTemplates;
	TArray<const USceneComponent*> sceneTemplates;
	AActor::GetActorClassDefaultComponents<USceneComponent>(ActorClass, sceneTemplates);

	for (const USceneComponent* component : sceneTemplates)
	{
		namedTemplates.Add(component->GetFName(), component);
	}

	TArray<const USCS_Node*> constructionNodes;
	UBlueprintGeneratedClass* blueprintClass = Cast<UBlueprintGeneratedClass>(ActorClass);

	for (UClass* currentClass = ActorClass; currentClass; currentClass = currentClass->GetSuperClass())
	{
		const UBlueprintGeneratedClass* currentBlueprint = Cast<UBlueprintGeneratedClass>(currentClass);

		if (!currentBlueprint || !currentBlueprint->SimpleConstructionScript)
			continue;

		for (const USCS_Node* node : currentBlueprint->SimpleConstructionScript->GetAllNodes())
		{
			constructionNodes.Add(node);
			const USceneComponent* component = Cast<USceneComponent>(node->GetActualComponentTemplate(blueprintClass));

			if (component)
				namedTemplates.Add(node->GetVariableName(), component);
		}
	}

	// Parent names and child nodes are runtime data; GetParentComponentTemplate is editor-only.
	for (const USCS_Node* node : constructionNodes)
	{
		const USceneComponent* component = Cast<USceneComponent>(node->GetActualComponentTemplate(blueprintClass));

		if (!component)
			continue;

		if (const USceneComponent* const* parent = namedTemplates.Find(node->ParentComponentOrVariableName))
		{
			templateParents.Add(component, *parent);
			templateSockets.Add(component, node->AttachToName);
		}

		for (const USCS_Node* childNode : node->GetChildNodes())
		{
			const USceneComponent* childComponent = Cast<USceneComponent>(childNode->GetActualComponentTemplate(blueprintClass));

			if (childComponent)
			{
				templateParents.Add(childComponent, component);
				templateSockets.Add(childComponent, childNode->AttachToName);
			}
		}
	}

	TemplateBounds.Reset();
	TemplateBounds.Reserve(PrimitiveTemplates.Num());
	FBox clearanceBounds(-MinimumExtent, MinimumExtent);

	for (const UPrimitiveComponent* primitive : PrimitiveTemplates)
	{
		FTransform componentTransform = FTransform::Identity;
		const USceneComponent* component = primitive;
		TSet<const USceneComponent*> visited;

		while (component && !visited.Contains(component))
		{
			visited.Add(component);
			componentTransform = componentTransform * component->GetRelativeTransform();
			const USceneComponent* const* authoredParent = templateParents.Find(component);
			const USceneComponent* parent = authoredParent ? *authoredParent : component->GetAttachParent();
			const FName* authoredSocket = templateSockets.Find(component);
			const FName socket = authoredSocket ? *authoredSocket : component->GetAttachSocketName();

			if (parent && !socket.IsNone())
				componentTransform = componentTransform * parent->GetSocketTransform(socket, RTS_Component);

			component = parent;
		}

		const FBox bounds = primitive->CalcBounds(componentTransform * FTransform(Rotation)).GetBox();
		TemplateBounds.Add(bounds);

		if (bounds.IsValid)
			clearanceBounds += bounds;
	}
	return clearanceBounds;
}

void FMounteaInventoryDropPlacement::BuildGridOffsets(double Spacing, TArray<FVector>& GridOffsets)
{
	GridOffsets.Reserve(64);

	for (int32 x = 0; x < 8; ++x)
	{
		for (int32 y = 0; y < 8; ++y)
		{
			GridOffsets.Add(FVector((x - 3.5) * Spacing, (y - 3.5) * Spacing, 0.0));
		}
	}

	GridOffsets.Sort([](const FVector& Left, const FVector& Right)
	{
		const double leftDistance = Left.SizeSquared();
		const double rightDistance = Right.SizeSquared();

		if (leftDistance != rightDistance)
			return leftDistance < rightDistance;

		if (Left.X != Right.X)
			return Left.X < Right.X;

		return Left.Y < Right.Y;
	});
}

bool FMounteaInventoryDropPlacement::IsActorPlacementClear(AActor* Actor,
	const UMounteaInventoryDropConfig* Config, const FVector& MinimumExtent)
{
	// Construction scripts and engine collision adjustments can change the preflight footprint or location.
	UWorld* world = Actor->GetWorld();
	FCollisionQueryParams queryParams(SCENE_QUERY_STAT(MounteaInventoryDropPlacement), false, Actor);
	TArray<AActor*> childActors;
	Actor->GetAllChildActors(childActors, true);
	queryParams.AddIgnoredActors(childActors);
	FBox actualBounds = Actor->GetComponentsBoundingBox(true, true);
	const FVector actualLocation = Actor->GetActorLocation();
	actualBounds += FBox(actualLocation - MinimumExtent, actualLocation + MinimumExtent);

	if (world->OverlapBlockingTestByChannel(actualBounds.GetCenter(), FQuat::Identity,
		Config->PlacementCollisionChannel, FCollisionShape::MakeBox(actualBounds.GetExtent()), queryParams) ||
		world->EncroachingBlockingGeometry(Actor, actualLocation, Actor->GetActorRotation()))
		return false;

	TArray<UPrimitiveComponent*> primitives;
	Actor->GetComponents<UPrimitiveComponent>(primitives, true);

	for (const UPrimitiveComponent* primitive : primitives)
	{
		if (!primitive->IsCollisionEnabled())
			continue;

		const FBox bounds = primitive->CalcBounds(primitive->GetComponentTransform()).GetBox();

		if (world->OverlapBlockingTestByChannel(bounds.GetCenter(), FQuat::Identity,
			primitive->GetCollisionObjectType(), FCollisionShape::MakeBox(bounds.GetExtent().ComponentMax(FVector(1.0))),
			queryParams, FCollisionResponseParams(primitive->GetCollisionResponseToChannels())))
			return false;
	}

	return true;
}

AActor* FMounteaInventoryDropPlacement::SpawnActor(AActor* InventoryOwner, UClass* ActorClass,
	const UMounteaInventoryDropConfig* Config)
{
	if (!IsValid(InventoryOwner) || !IsValid(ActorClass) || !IsValid(Config) ||
		!ActorClass->IsChildOf(AActor::StaticClass()) || ActorClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
		return nullptr;

	UWorld* world = InventoryOwner->GetWorld();

	if (!world || Config->SpawnOffset.ContainsNaN() || Config->MinimumClearanceExtent.ContainsNaN() ||
		!FMath::IsFinite(Config->GridSpacing) || Config->PlacementCollisionChannel >= ECC_MAX)
		return nullptr;

	const FQuat rotation = InventoryOwner->GetActorQuat();
	const FVector desiredLocation = InventoryOwner->GetActorLocation() + rotation.RotateVector(Config->SpawnOffset);
	const FVector minimumExtent = Config->MinimumClearanceExtent.GetAbs().ComponentMax(FVector(1.0));
	TArray<const UPrimitiveComponent*> primitiveTemplates;
	TArray<FBox> templateBounds;
	const FBox clearanceBounds = BuildTemplateBounds(ActorClass, rotation, minimumExtent, primitiveTemplates, templateBounds);

	const FVector clearanceExtent = clearanceBounds.GetExtent().ComponentMax(minimumExtent);
	const double spacing = FMath::Max3(static_cast<double>(Config->GridSpacing),
		clearanceExtent.X * 2.0 + 2.0, clearanceExtent.Y * 2.0 + 2.0);
	TArray<FVector> gridOffsets;

	FCollisionQueryParams queryParams(SCENE_QUERY_STAT(MounteaInventoryDropPlacement), false);
	const auto isClear = [&](const FVector& Location)
	{
		if (world->OverlapBlockingTestByChannel(Location + clearanceBounds.GetCenter(), FQuat::Identity,
			Config->PlacementCollisionChannel, FCollisionShape::MakeBox(clearanceExtent), queryParams))
			return false;

		// The placement channel is an additional constraint; actors must also fit their own blocking responses.
		for (int32 index = 0; index < primitiveTemplates.Num(); ++index)
		{
			const UPrimitiveComponent* primitive = primitiveTemplates[index];
			const FBox& bounds = templateBounds[index];

			if (!primitive->IsCollisionEnabled() || !bounds.IsValid)
				continue;

			if (world->OverlapBlockingTestByChannel(Location + bounds.GetCenter(), FQuat::Identity,
				primitive->GetCollisionObjectType(), FCollisionShape::MakeBox(bounds.GetExtent().ComponentMax(FVector(1.0))),
				queryParams, FCollisionResponseParams(primitive->GetCollisionResponseToChannels())))
				return false;
		}

		return true;
	};

	FActorSpawnParameters spawnParameters;
	spawnParameters.Owner = InventoryOwner;
	spawnParameters.SpawnCollisionHandlingOverride = Config->SpawnCollisionHandling;

	for (int32 index = -1; index < 64; ++index)
	{
		if (index == 0)
			BuildGridOffsets(spacing, gridOffsets);

		const FVector location = index < 0 ? desiredLocation : desiredLocation + gridOffsets[index];

		if (!isClear(location))
			continue;

		AActor* actor = world->SpawnActor<AActor>(ActorClass, FTransform(rotation, location), spawnParameters);

		if (!IsValid(actor))
			continue;

		if (!actor->GetRootComponent())
		{
			USceneComponent* root = NewObject<USceneComponent>(actor);
			root->SetMobility(EComponentMobility::Movable);
			actor->AddInstanceComponent(root);
			actor->SetRootComponent(root);
			root->SetWorldTransform(FTransform(rotation, location));
			root->RegisterComponent();
		}

		if (!IsActorPlacementClear(actor, Config, minimumExtent))
		{
			actor->Destroy();
			continue;
		}

		return actor;
	}

	return nullptr;
}
