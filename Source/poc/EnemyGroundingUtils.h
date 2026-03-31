#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

class AActor;

namespace EnemyGroundingUtils
{
	inline bool SnapActorVisualToFloor(
		AActor* Actor,
		USceneComponent* RootComponent,
		UPrimitiveComponent* VisualComponent,
		float ExtraLift = 0.0f,
		float TraceUpDistance = 200.0f,
		float TraceDownDistance = 1200.0f)
	{
		if (!Actor || !VisualComponent)
		{
			return false;
		}

		UWorld* World = Actor->GetWorld();
		if (!World)
		{
			return false;
		}

		VisualComponent->UpdateBounds();
		const FBoxSphereBounds Bounds = VisualComponent->Bounds;
		if (!Bounds.BoxExtent.IsNearlyZero())
		{
			const FVector RootLocation = RootComponent ? RootComponent->GetComponentLocation() : Actor->GetActorLocation();

			FCollisionObjectQueryParams ObjectTypes;
			ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
			ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

			FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyGroundSnap), false, Actor);

			const float VisualTopZ = Bounds.Origin.Z + Bounds.BoxExtent.Z;
			FVector TraceStart = RootLocation;
			TraceStart.Z = FMath::Max(RootLocation.Z + TraceUpDistance, VisualTopZ + 50.0f);

			FVector TraceEnd = RootLocation;
			TraceEnd.Z = RootLocation.Z - TraceDownDistance;

			FHitResult FloorHit;
			const bool bHitFloor = World->LineTraceSingleByObjectType(FloorHit, TraceStart, TraceEnd, ObjectTypes, QueryParams);
			if (!bHitFloor || !FloorHit.bBlockingHit)
			{
				return false;
			}

			const float VisualBottomZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
			const float DesiredBottomZ = FloorHit.ImpactPoint.Z + ExtraLift;
			const float DeltaZ = DesiredBottomZ - VisualBottomZ;

			if (FMath::Abs(DeltaZ) > 0.5f && FMath::Abs(DeltaZ) <= 500.0f)
			{
				Actor->AddActorWorldOffset(FVector(0.0f, 0.0f, DeltaZ), false, nullptr, ETeleportType::TeleportPhysics);
			}

			return true;
		}

		return false;
	}
}
