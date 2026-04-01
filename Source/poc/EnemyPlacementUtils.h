#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"


namespace EnemyPlacementUtils
{
	inline void ConfigureNonBlockingEnemyMesh(USkeletalMeshComponent* Mesh)
	{
		if (!Mesh)
		{
			return;
		}

		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
	}

	inline bool SnapActorToGround(AActor* Actor, UPrimitiveComponent* VisualComponent, float TraceUpDistance = 600.0f, float TraceDownDistance = 2000.0f, float GroundPadding = 1.0f)
	{
		if (!Actor)
		{
			return false;
		}

		UWorld* World = Actor->GetWorld();
		if (!World)
		{
			return false;
		}

		const FVector ActorLocation = Actor->GetActorLocation();

		FCollisionObjectQueryParams ObjectTypes;
		ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemySnapToGround), false, Actor);

		FHitResult FloorHit;
		const bool bHitFloor = World->LineTraceSingleByObjectType(
			FloorHit,
			ActorLocation + FVector(0.0f, 0.0f, TraceUpDistance),
			ActorLocation - FVector(0.0f, 0.0f, TraceDownDistance),
			ObjectTypes,
			QueryParams
		);

		if (!bHitFloor || !FloorHit.bBlockingHit)
		{
			return false;
		}

		FVector BoundsOrigin = ActorLocation;
		FVector BoundsExtent = FVector::ZeroVector;

		if (VisualComponent)
		{
			const FBoxSphereBounds VisualBounds = VisualComponent->CalcBounds(VisualComponent->GetComponentTransform());
			BoundsOrigin = VisualBounds.Origin;
			BoundsExtent = VisualBounds.BoxExtent;
		}

		if (BoundsExtent.Z <= KINDA_SMALL_NUMBER)
		{
			Actor->GetActorBounds(true, BoundsOrigin, BoundsExtent);
		}

		if (BoundsExtent.Z <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		const float BottomOffsetFromActor = ActorLocation.Z - (BoundsOrigin.Z - BoundsExtent.Z);
		const FVector NewLocation(
			ActorLocation.X,
			ActorLocation.Y,
			FloorHit.ImpactPoint.Z + BottomOffsetFromActor + GroundPadding
		);

		Actor->SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}
}
