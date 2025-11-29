#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RadarEnemy.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

UCLASS()
class POC_API ARadarEnemy : public AActor
{
	GENERATED_BODY()

public:
	ARadarEnemy();

	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* InteractBox;
};
