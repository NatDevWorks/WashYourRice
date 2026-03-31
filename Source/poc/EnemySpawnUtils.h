#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"

class AActor;
class UWorld;

namespace EnemySpawnUtils
{
	inline FCollisionObjectQueryParams MakeSpawnObjectTypes()
	{
		FCollisionObjectQueryParams ObjectTypes;
		ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
		return ObjectTypes;
	}

	inline bool ProjectPointToFloor(const UWorld* World, const AActor* ActorToIgnore, const FVector& DesiredLocation, FVector& OutFloorPoint, float TraceUp = 250.0f, float TraceDown = 1200.0f)
	{
		if (!World)
		{
			return false;
		}

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyProjectPointToFloor), false, ActorToIgnore);
		const FCollisionObjectQueryParams ObjectTypes = MakeSpawnObjectTypes();
		const FVector TraceStart(DesiredLocation.X, DesiredLocation.Y, DesiredLocation.Z + TraceUp);
		const FVector TraceEnd(DesiredLocation.X, DesiredLocation.Y, DesiredLocation.Z - TraceDown);

		FHitResult FloorHit;
		const bool bFoundFloor = World->LineTraceSingleByObjectType(FloorHit, TraceStart, TraceEnd, ObjectTypes, QueryParams);
		if (!bFoundFloor || !FloorHit.bBlockingHit)
		{
			return false;
		}

		OutFloorPoint = FloorHit.ImpactPoint;
		return true;
	}
}
