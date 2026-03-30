#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "JumpscareEnemy.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
class UAudioComponent;
class USoundAttenuation;

UCLASS()
class POC_API AJumpscareEnemy : public AActor
{
	GENERATED_BODY()

public:
	AJumpscareEnemy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USkeletalMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* InteractBox;

	// same flashlight func as radarenemy
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight")
	bool bCanBeClearedByFlashlight = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flashlight", meta=(ClampMin="0.0"))
	float FlashlightClearTimeSeconds = 1.0f;

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void ClearByFlashlight();

	// face stuff
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bFacePlayerOnSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	bool bOnlyYaw = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facing")
	float FacingYawOffsetDegrees = 0.0f;

	UFUNCTION(BlueprintCallable, Category="Facing")
	void FacePlayerNow();

	// approach stuff
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float ApproachSpeed = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float TriggerDistance = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach")
	bool bKeepFacingPlayerWhileApproaching = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Approach", meta=(ClampMin="0.0"))
	float MaxApproachDurationSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Jumpscare")
	FText JumpscareText = FText::FromString(TEXT("JUMPSCARE!"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Jumpscare", meta=(ClampMin="0.0"))
	float JumpscareDisplaySeconds = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Jumpscare", meta=(ClampMin="0.0", ClampMax="1.0"))
	float JumpscareSanityDrainFraction = 0.2f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn", meta=(ClampMin="0.0"))
	float SpawnClearanceRadius = 140.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn", meta=(ClampMin="0.0"))
	float SpawnClearanceHalfHeight = 110.0f;

	UFUNCTION(BlueprintCallable, Category="Approach")
	void BeginApproach();

	UFUNCTION(BlueprintCallable, Category="Approach")
	bool IsApproaching() const { return bApproaching; }

	UFUNCTION(BlueprintPure, Category="Spawn")
	float GetSpawnClearanceRadius() const { return SpawnClearanceRadius; }

	UFUNCTION(BlueprintPure, Category="Spawn")
	float GetSpawnClearanceHalfHeight() const { return SpawnClearanceHalfHeight; }

	// audio
	/** spawn sound */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	USoundBase* SpawnSound = nullptr;

	/** volume */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn", meta=(ClampMin="0.0"))
	float SpawnSoundVolumeMultiplier = 1.0f;

	/** pitch */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn", meta=(ClampMin="0.0"))
	float SpawnSoundPitchMultiplier = 1.0f;

	/** attenuation asset used for the one-shot spawn sound */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	USoundAttenuation* SpawnSoundAttenuationSettings = nullptr;

	/** if > 0, forcibly stop the spawn sound after this many seconds. if <= 0, let it play out naturally */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spawn")
	float SpawnSoundStopAfterSeconds = -1.0f;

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
	void PlaySpawnAudio();
	void StopSpawnAudio();

	UPROPERTY(Transient)
	UAudioComponent* SpawnAudioComponent = nullptr;
	FTimerHandle SpawnAudioStopTimerHandle;

	void TriggerJumpscare();

	bool bApproaching = false;
	bool bTriggered = false;
	float ApproachElapsedSeconds = 0.0f;
};
