#pragma once

#include "CoreMinimal.h"
#include "poc/GameFlow/NightScenarioBase.h"
#include "Night1Scenario.generated.h"

class AActor;
class ARadarEnemy;
class AJumpscareEnemy;
class AStalkerEnemy;
class AStalkerSpawnPoint;
class AInteractableZone;
class AItemPickup;
class UAudioComponent;

UCLASS()
class POC_API UNight1Scenario : public UNightScenarioBase
{
	GENERATED_BODY()

public:
	virtual void StartScenario() override;
	virtual void ShutdownScenario() override;
	virtual bool HasBlockingThreat() const override;
	virtual bool IsStalkerThreatActiveAtZone(const AInteractableZone* Zone) const override;
	virtual bool IsStalkerWarningAtZone(const AInteractableZone* Zone) const override;
	virtual bool TryBarricadeStalkerAtZone(AInteractableZone* Zone, ABryceCharacter* Player) override;
	virtual bool DebugTriggerRiceSpillEvent() override;

private:
	void BindClock();
	void UnbindClock();
	void BindResting();
	void UnbindResting();
	void BindComputerInterface();
	void UnbindComputerInterface();
	void HandlePlayerRestingChanged(bool bIsResting);
	void SpawnRiceSpillPickups();
	void CleanupRiceSpillPickups();
	void CompleteRiceSpillEvent();
	void FailRiceSpillEvent();
	void ShowRiceSpillCountdownDialogue() const;

	void HandleNightTimeUpdated(float ElapsedSeconds, float Progress, int32 HourIndex, int32 Hour24);

	bool HasReachedStartTime(int32 Hour24, int32 Minute, int32 StartHour24, int32 StartMinute) const;

	void ScheduleNextRadarSpawn(bool bFirst);
	void SpawnRadarEnemy();
	void ForceOpenRadarPuzzle();

	UFUNCTION()
	void HandleActiveRadarEnemyDestroyed(AActor* DestroyedActor);

	bool bFirstSpawnScheduled = false;
	FTimerHandle RadarSpawnTimerHandle;
	FTimerHandle RadarForcePuzzleTimerHandle;

	TWeakObjectPtr<ARadarEnemy> ActiveRadarEnemy;

	// if a spawn timer fires while the player is resting, we queue the spawn until they wake up
	bool bRadarSpawnQueued = false;

	// jumpscare enemy
	void ScheduleNextJumpscareSpawn(bool bFirst);
	void SpawnJumpscareEnemy();
	void BeginJumpscareApproach();

	UFUNCTION()
	void HandleActiveJumpscareEnemyDestroyed(AActor* DestroyedActor);

	bool bJumpscareFirstSpawnScheduled = false;
	FTimerHandle JumpscareSpawnTimerHandle;
	FTimerHandle JumpscareApproachTimerHandle;
	TWeakObjectPtr<AJumpscareEnemy> ActiveJumpscareEnemy;
	bool bJumpscareSpawnQueued = false;

	// stalker enemy
	void ScheduleNextStalkerSpawn(bool bFirst);
	void BeginStalkerWarning();
	void ResolveStalkerWarning();
	void PlayStalkerWarningAudio(const FVector& Location);
	void StopStalkerWarningAudio();
	AStalkerSpawnPoint* ChooseStalkerSpawnPoint() const;
	void ClearActiveStalkerThreat(bool bClearPointers);

	UFUNCTION()
	void HandleActiveStalkerEnemyDestroyed(AActor* DestroyedActor);

	bool bStalkerFirstSpawnScheduled = false;
	bool bStalkerSpawnQueued = false;
	FTimerHandle StalkerSpawnTimerHandle;
	FTimerHandle StalkerWarningTimerHandle;
	FTimerHandle StalkerWarningAudioStopTimerHandle;
	TWeakObjectPtr<AStalkerSpawnPoint> ActiveStalkerSpawnPoint;
	TWeakObjectPtr<AInteractableZone> ActiveStalkerWindowZone;
	TWeakObjectPtr<AStalkerEnemy> ActiveStalkerEnemy;
	TWeakObjectPtr<UAudioComponent> ActiveStalkerWarningAudio;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	bool bEnableRiceSpillEvent = true;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill", meta=(ClampMin="0.0"))
	float RiceSpillComputerUsageThresholdSeconds = 120.0f;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill", meta=(ClampMin="1"))
	int32 RiceSpillCountdownSeconds = 30;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill", meta=(ClampMin="1"))
	int32 RiceSpillPickupCount = 3;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	TSubclassOf<AItemPickup> RiceSpillPickupClass;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	FName RiceSpillSpawnPointTag = TEXT("RiceSpillSpawn");

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	TArray<FVector> RiceSpillSpawnOffsets;

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	FName RiceSpillPickupItemId = TEXT("rice_spill");

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	FText RiceSpillPickupDisplayName = FText::FromString(TEXT("Rice Pile"));

	UFUNCTION()
	void HandleComputerInterfaceStateChanged(bool bIsOpen);

	UFUNCTION()
	void HandleRiceSpillComputerUsageExpired();

	UFUNCTION()
	void HandleRiceSpillCountdownTick();

	UFUNCTION()
	void HandleRicePickupCollected(AItemPickup* Pickup);

	FTimerHandle RiceSpillComputerUsageTimerHandle;
	FTimerHandle RiceSpillCountdownTimerHandle;
	TArray<TWeakObjectPtr<AItemPickup>> ActiveRiceSpillPickups;
	int32 RiceSpillPickupTargetCount = 0;
	int32 RiceSpillCountdownRemainingSeconds = 0;
	int32 RiceSpillPickupsRemaining = 0;
	bool bRiceSpillEventActive = false;
	bool bRiceSpillEventCompleted = false;
};
