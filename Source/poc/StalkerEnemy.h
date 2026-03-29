#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StalkerEnemy.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
class USoundAttenuation;

UCLASS()
class POC_API AStalkerEnemy : public AActor
{
	GENERATED_BODY()

public:
	AStalkerEnemy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USkeletalMeshComponent* Mesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* InteractBox = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bFacePlayerOnSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bOnlyYaw = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	float FacingYawOffsetDegrees = 0.0f;

	UFUNCTION(BlueprintCallable, Category="Facing")
	void FacePlayerNow();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float ApproachSpeed = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float TriggerDistance = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach")
	bool bKeepFacingPlayerWhileApproaching = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float MaxApproachDurationSeconds = 30.0f;

	UFUNCTION(BlueprintCallable, Category="Approach")
	void BeginApproach();

	UFUNCTION(BlueprintPure, Category="Approach")
	bool IsApproaching() const { return bApproaching; }

	/** Used by the scenario during the warning phase before the model is visible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Warning")
	USoundBase* WarningSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Warning", meta=(ClampMin="0.0"))
	float WarningSoundVolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Warning", meta=(ClampMin="0.0"))
	float WarningSoundPitchMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Warning")
	USoundAttenuation* WarningSoundAttenuationSettings = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Warning")
	float WarningSoundStopAfterSeconds = -1.0f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnInteractBoxOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	void TriggerGameOver();

	bool bApproaching = false;
	bool bTriggered = false;
	float ApproachElapsedSeconds = 0.0f;
};
