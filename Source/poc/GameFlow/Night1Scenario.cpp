#include "poc/GameFlow/Night1Scenario.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/RadarEnemy.h"

#include "CollisionShape.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UNight1Scenario::StartScenario()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	UElapsedTimeCounter* Counter = GetTimeCounter();

	if (!LocalWorld || !LocalPlayer || !Counter)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] Missing World/Player/Counter; cannot start."));
		return;
	}
	
	bFirstSpawnScheduled = false;
	ActiveRadarEnemy = nullptr;
	LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);

	BindClock();

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Started"));
}

void UNight1Scenario::ShutdownScenario()
{
	UWorld* LocalWorld = GetWorldSafe();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
	}

	UnbindClock();

	if (ActiveRadarEnemy.IsValid())
	{
		ActiveRadarEnemy->Destroy();
	}
	ActiveRadarEnemy = nullptr;
	bFirstSpawnScheduled = false;

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Shutdown"));

	Super::ShutdownScenario();
}

void UNight1Scenario::BindClock()
{
	if (UElapsedTimeCounter* Counter = GetTimeCounter())
	{
		Counter->OnNightTimeUpdated.AddUObject(this, &UNight1Scenario::HandleNightTimeUpdated);
	}
}

void UNight1Scenario::UnbindClock()
{
	if (UElapsedTimeCounter* Counter = GetTimeCounter())
	{
		Counter->OnNightTimeUpdated.RemoveAll(this);
	}
}

bool UNight1Scenario::HasReachedStartTime(int32 Hour24, int32 Minute) const
{
	const ABryceCharacter* LocalPlayer = GetPlayer();
	if (!LocalPlayer)
	{
		return false;
	}

	const int32 StartHour24 = LocalPlayer->GetRadarNight1StartHour();
	const int32 StartMinute = LocalPlayer->GetRadarNight1StartMinute();

	if (Hour24 > StartHour24) return true;
	if (Hour24 < StartHour24) return false;
	return Minute >= StartMinute;
}

void UNight1Scenario::HandleNightTimeUpdated(float /*ElapsedSeconds*/, float /*Progress*/, int32 /*HourIndex*/, int32 Hour24)
{
	UElapsedTimeCounter* Counter = GetTimeCounter();
	const int32 Minute = Counter ? Counter->GetCurrentMinute() : 0;

	if (!bFirstSpawnScheduled && HasReachedStartTime(Hour24, Minute))
	{
		bFirstSpawnScheduled = true;
		ScheduleNextRadarSpawn(true);
	}
}

void UNight1Scenario::ScheduleNextRadarSpawn(bool bFirst)
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	UElapsedTimeCounter* Counter = GetTimeCounter();

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}
	
	if (ActiveRadarEnemy.IsValid())
	{
		return;
	}

	const float MinMinutes = bFirst ? LocalPlayer->GetRadarNight1FirstSpawnDelayMinMinutes() : LocalPlayer->GetRadarNight1SpawnIntervalMinMinutes();
	const float MaxMinutes = bFirst ? LocalPlayer->GetRadarNight1FirstSpawnDelayMaxMinutes() : LocalPlayer->GetRadarNight1SpawnIntervalMaxMinutes();
	const float DelayMinutes = FMath::FRandRange(FMath::Max(0.f, MinMinutes), FMath::Max(MinMinutes, MaxMinutes));

	float DelaySeconds = DelayMinutes * 60.f;
	if (Counter)
	{
		DelaySeconds = Counter->InGameMinutesToRealTime(DelayMinutes);
	}

	LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(RadarSpawnTimerHandle, this, &UNight1Scenario::SpawnRadarEnemy, DelaySeconds, false);

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Next Radar spawn in %.2f in-game minutes (%.2f seconds)"), DelayMinutes, DelaySeconds);
}

void UNight1Scenario::SpawnRadarEnemy()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();

<<<<<<< HEAD
=======
	if (LocalPlayer && LocalPlayer->IsTutorialActive())
	{
		ScheduleNextRadarSpawn(false);
		return;
	}

>>>>>>> tutorial-safety
	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}
	
	if (ActiveRadarEnemy.IsValid())
	{
		return;
	}
	TSubclassOf<ARadarEnemy> EnemyClass = LocalPlayer->GetRadarEnemyNight1Class();
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] RadarEnemyClass is not set on BryceCharacter."));
		ScheduleNextRadarSpawn(false);
		return;
	}

	const FVector Origin = LocalPlayer->GetActorLocation();
	const float MinDist = LocalPlayer->GetRadarSpawnMinDistance();
	const float MaxDist = LocalPlayer->GetRadarSpawnMaxDistance();
	const float CollisionRadius = LocalPlayer->GetRadarSpawnCollisionRadius();
	const int32 MaxAttempts = LocalPlayer->GetRadarSpawnMaxAttempts();

	FVector SpawnLocation = Origin;
	bool bFound = false;

	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		const FVector Dir = FMath::VRand();
		const float Dist = FMath::FRandRange(FMath::Max(0.f, MinDist), FMath::Max(MinDist, MaxDist));
		const FVector Candidate = Origin + Dir * Dist;

		const FVector Center(Candidate.X, Candidate.Y, Origin.Z);

		const bool bOverlaps = LocalWorld->OverlapAnyTestByChannel(
			Center,
			FQuat::Identity,
			ECC_WorldStatic,
			FCollisionShape::MakeSphere(CollisionRadius)
		);

		if (!bOverlaps)
		{
			SpawnLocation = Center;
			bFound = true;
			break;
		}
	}

	if (!bFound)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] Failed to find valid Radar spawn location; retrying later."));
		ScheduleNextRadarSpawn(false);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ARadarEnemy* Enemy = LocalWorld->SpawnActor<ARadarEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] Failed to spawn Radar enemy."));
		ScheduleNextRadarSpawn(false);
		return;
	}

	ActiveRadarEnemy = Enemy;
	Enemy->OnDestroyed.AddDynamic(this, &UNight1Scenario::HandleActiveRadarEnemyDestroyed);
	
	LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(
		RadarForcePuzzleTimerHandle,
		this,
		&UNight1Scenario::ForceOpenRadarPuzzle,
		FMath::Max(0.f, LocalPlayer->GetRadarNight1ForcePuzzleAfterSeconds()),
		false
	);

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Radar enemy spawned at %s"), *SpawnLocation.ToString());
}

void UNight1Scenario::ForceOpenRadarPuzzle()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	ARadarEnemy* Enemy = ActiveRadarEnemy.Get();
	if (!Enemy)
	{
		return;
	}

	LocalPlayer->ForceOpenRadarPuzzle(Enemy);
}

void UNight1Scenario::HandleActiveRadarEnemyDestroyed(AActor* /*DestroyedActor*/)
{
	UWorld* LocalWorld = GetWorldSafe();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
	}

	ActiveRadarEnemy = nullptr;
	ScheduleNextRadarSpawn(false);
}
