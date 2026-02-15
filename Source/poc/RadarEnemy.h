#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RadarEnemy.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class UBoxComponent;
class UPrimitiveComponent;

UCLASS()
class POC_API ARadarEnemy : public AActor
{
	GENERATED_BODY()

public:
	ARadarEnemy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USkeletalMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* InteractBox;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight")
	bool bCanBeClearedByFlashlight = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight", meta=(ClampMin="0.0"))
	float FlashlightClearTimeSeconds = 1.0f;

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void ClearByFlashlight();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bFacePlayerOnSpawn = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bOnlyYaw = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	float FacingYawOffsetDegrees = 0.0f;

	UFUNCTION(BlueprintCallable, Category="Facing")
	void FacePlayerNow();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnInteractBoxOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
};
