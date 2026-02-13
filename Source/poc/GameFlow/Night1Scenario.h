#pragma once

#include "CoreMinimal.h"
#include "poc/GameFlow/NightScenarioBase.h"
#include "Night1Scenario.generated.h"

class AActor;
class ARadarEnemy;

UCLASS()
class POC_API UNight1Scenario : public UNightScenarioBase
{
	GENERATED_BODY()

public:
	virtual void StartScenario() override;
	virtual void ShutdownScenario() override;

private:
	void BindClock();
	void UnbindClock();
	void HandleNightTimeUpdated(float ElapsedSeconds, float Progress, int32 HourIndex, int32 Hour24);

	bool HasReachedStartTime(int32 Hour24, int32 Minute) const;

	void ScheduleNextRadarSpawn(bool bFirst);
	void SpawnRadarEnemy();
	void ForceOpenRadarPuzzle();

	UFUNCTION()
	void HandleActiveRadarEnemyDestroyed(AActor* DestroyedActor);

	bool bFirstSpawnScheduled = false;
	FTimerHandle RadarSpawnTimerHandle;
	FTimerHandle RadarForcePuzzleTimerHandle;

	TWeakObjectPtr<ARadarEnemy> ActiveRadarEnemy;
};
