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

private:
	void BindClock();
	void UnbindClock();
	void BindResting();
	void UnbindResting();
	void HandlePlayerRestingChanged(bool bIsResting);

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
	TObjectPtr<UAudioComponent> ActiveStalkerWarningAudio = nullptr;
};
