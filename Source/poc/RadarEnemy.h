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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight")
	bool bCanBeClearedByFlashlight = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight", meta=(ClampMin="0.0"))
	float FlashlightClearTimeSeconds = 1.0f;

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void ClearByFlashlight();
};
