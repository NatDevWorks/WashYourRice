#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "RadarEnemy.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
class UAudioComponent;
class USoundAttenuation;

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

	// audio
	/** spawn sound */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	USoundBase* SpawnSound = nullptr;

	/** volume multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn", meta=(ClampMin="0.0"))
	float SpawnSoundVolumeMultiplier = 1.0f;

	/** pitch */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn", meta=(ClampMin="0.0"))
	float SpawnSoundPitchMultiplier = 1.0f;

	/** attenuation asset used for the one-shot spawn sound */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	USoundAttenuation* SpawnSoundAttenuationSettings = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	float SpawnSoundStopAfterSeconds = -1.0f;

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

private:
	void PlaySpawnAudio();
	void StopSpawnAudio();

	UPROPERTY(Transient)
	UAudioComponent* SpawnAudioComponent = nullptr;

	FTimerHandle SpawnAudioStopTimerHandle;
};
