#include "poc/GameFlow/Night1Scenario.h"
#include "poc/GameFlow/NightFlowSubsystem.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/RadarEnemy.h"
#include "poc/JumpscareEnemy.h"

#include "CollisionShape.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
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
	bJumpscareFirstSpawnScheduled = false;
	bRadarSpawnQueued = false;
	bJumpscareSpawnQueued = false;
	ActiveRadarEnemy = nullptr;
	ActiveJumpscareEnemy = nullptr;
	LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(JumpscareSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(JumpscareApproachTimerHandle);

	BindClock();
	BindResting();

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Started"));
}

float GetDifficultySpawnScale(UWorld* World)
{
	if (!World)
	{
		return 1.0f;
	}

	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			switch (Flow->GetActiveDifficulty())
			{
			case EGameDifficulty::Easy:
				return 1.25f;

			case EGameDifficulty::Hard:
				return 0.75f;

			case EGameDifficulty::Normal:
			default:
				return 1.0f;
			}
		}
	}

	return 1.0f;
}

void UNight1Scenario::ShutdownScenario()
{
	UWorld* LocalWorld = GetWorldSafe();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(JumpscareSpawnTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(JumpscareApproachTimerHandle);
	}

	UnbindResting();
	UnbindClock();

	if (ActiveRadarEnemy.IsValid())
	{
		ActiveRadarEnemy->Destroy();
	}
	ActiveRadarEnemy = nullptr;
	bFirstSpawnScheduled = false;

	if (ActiveJumpscareEnemy.IsValid())
	{
		ActiveJumpscareEnemy->Destroy();
	}
	ActiveJumpscareEnemy = nullptr;
	bJumpscareFirstSpawnScheduled = false;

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

void UNight1Scenario::BindResting()
{
	if (ABryceCharacter* LocalPlayer = GetPlayer())
	{
		LocalPlayer->OnRestingStateChanged.AddUObject(this, &UNight1Scenario::HandlePlayerRestingChanged);
	}
}

void UNight1Scenario::UnbindResting()
{
	if (ABryceCharacter* LocalPlayer = GetPlayer())
	{
		LocalPlayer->OnRestingStateChanged.RemoveAll(this);
	}
}

void UNight1Scenario::HandlePlayerRestingChanged(bool bIsResting)
{
	// queue enemy when done resting
	if (bIsResting)
	{
		return;
	}

	if (bRadarSpawnQueued)
	{
		bRadarSpawnQueued = false;
		SpawnRadarEnemy();
	}

	if (bJumpscareSpawnQueued)
	{
		bJumpscareSpawnQueued = false;
		SpawnJumpscareEnemy();
	}
}

bool UNight1Scenario::HasReachedStartTime(int32 Hour24, int32 Minute, int32 StartHour24, int32 StartMinute) const
{
	if (Hour24 > StartHour24) return true;
	if (Hour24 < StartHour24) return false;
	return Minute >= StartMinute;
}

void UNight1Scenario::HandleNightTimeUpdated(float /*ElapsedSeconds*/, float /*Progress*/, int32 /*HourIndex*/, int32 Hour24)
{
	UElapsedTimeCounter* Counter = GetTimeCounter();
	const int32 Minute = Counter ? Counter->GetCurrentMinute() : 0;
	ABryceCharacter* LocalPlayer = GetPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	if (LocalPlayer->IsRadarNight1Enabled() && !bFirstSpawnScheduled && HasReachedStartTime(Hour24, Minute, LocalPlayer->GetRadarNight1StartHour(), LocalPlayer->GetRadarNight1StartMinute()))
	{
		bFirstSpawnScheduled = true;
		ScheduleNextRadarSpawn(true);
	}

	if (LocalPlayer->IsJumpscareNight1Enabled() && !bJumpscareFirstSpawnScheduled && HasReachedStartTime(Hour24, Minute, LocalPlayer->GetJumpscareNight1StartHour(), LocalPlayer->GetJumpscareNight1StartMinute()))
	{
		bJumpscareFirstSpawnScheduled = true;
		ScheduleNextJumpscareSpawn(true);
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
	if (!LocalPlayer->IsRadarNight1Enabled())
	{
		return;
	}

	const float MinMinutes = bFirst ? LocalPlayer->GetRadarNight1FirstSpawnDelayMinMinutes() : LocalPlayer->GetRadarNight1SpawnIntervalMinMinutes();
	const float MaxMinutes = bFirst ? LocalPlayer->GetRadarNight1FirstSpawnDelayMaxMinutes() : LocalPlayer->GetRadarNight1SpawnIntervalMaxMinutes();
	
	const float DifficultyScale = GetDifficultySpawnScale(LocalWorld);
	const float ScaledMinMinutes = FMath::Max(0.f, MinMinutes) * DifficultyScale;
	const float ScaledMaxMinutes = FMath::Max(MinMinutes, MaxMinutes) * DifficultyScale;
	const float DelayMinutes = FMath::FRandRange(ScaledMinMinutes, FMath::Max(ScaledMinMinutes, ScaledMaxMinutes));

	float DelaySeconds = DelayMinutes * 60.f;
	if (Counter)
	{
		DelaySeconds = Counter->InGameMinutesToRealTime(DelayMinutes);
	}

	LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(RadarSpawnTimerHandle, this, &UNight1Scenario::SpawnRadarEnemy, DelaySeconds, false);

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Next Radar spawn in %.2f in-game minutes (%.2f seconds)"), DelayMinutes, DelaySeconds);
}

void UNight1Scenario::ScheduleNextJumpscareSpawn(bool bFirst)
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	UElapsedTimeCounter* Counter = GetTimeCounter();

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	if (!LocalPlayer->IsJumpscareNight1Enabled())
	{
		return;
	}

	if (ActiveJumpscareEnemy.IsValid())
	{
		return;
	}

	const float MinMinutes = bFirst ? LocalPlayer->GetJumpscareNight1FirstSpawnDelayMinMinutes() : LocalPlayer->GetJumpscareNight1SpawnIntervalMinMinutes();
	const float MaxMinutes = bFirst ? LocalPlayer->GetJumpscareNight1FirstSpawnDelayMaxMinutes() : LocalPlayer->GetJumpscareNight1SpawnIntervalMaxMinutes();
	
	const float DifficultyScale = GetDifficultySpawnScale(LocalWorld);
	const float ScaledMinMinutes = FMath::Max(0.f, MinMinutes) * DifficultyScale;
	const float ScaledMaxMinutes = FMath::Max(MinMinutes, MaxMinutes) * DifficultyScale;
	const float DelayMinutes = FMath::FRandRange(ScaledMinMinutes, FMath::Max(ScaledMinMinutes, ScaledMaxMinutes));

	float DelaySeconds = DelayMinutes * 60.f;
	if (Counter)
	{
		DelaySeconds = Counter->InGameMinutesToRealTime(DelayMinutes);
	}

	LocalWorld->GetTimerManager().ClearTimer(JumpscareSpawnTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(JumpscareSpawnTimerHandle, this, &UNight1Scenario::SpawnJumpscareEnemy, DelaySeconds, false);

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Next Jumpscare spawn in %.2f in-game minutes (%.2f seconds)"), DelayMinutes, DelaySeconds);
}

void UNight1Scenario::SpawnRadarEnemy()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();


	if (LocalPlayer && LocalPlayer->IsTutorialActive())
	{
		ScheduleNextRadarSpawn(false);
		return;
	}

	// dont spawn when resting
	if (LocalPlayer && LocalPlayer->IsResting())
	{
		bRadarSpawnQueued = true;
		UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Radar spawn queued (player resting)."));
		return;
	}


	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}
	if (!LocalPlayer->IsRadarNight1Enabled())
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

void UNight1Scenario::SpawnJumpscareEnemy()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();

	if (LocalPlayer && LocalPlayer->IsTutorialActive())
	{
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	// dont spawn enemy when resting
	if (LocalPlayer && LocalPlayer->IsResting())
	{
		bJumpscareSpawnQueued = true;
		UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Jumpscare spawn queued (player resting)."));
		return;
	}

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	if (!LocalPlayer->IsJumpscareNight1Enabled())
	{
		return;
	}

	if (ActiveJumpscareEnemy.IsValid())
	{
		return;
	}

	TSubclassOf<AJumpscareEnemy> EnemyClass = LocalPlayer->GetJumpscareEnemyNight1Class();
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] JumpscareEnemyClass is not set on BryceCharacter."));
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	const FVector Origin = LocalPlayer->GetActorLocation();
	const float MinDist = LocalPlayer->GetJumpscareSpawnMinDistance();
	const float MaxDist = LocalPlayer->GetJumpscareSpawnMaxDistance();
	const float CollisionRadius = LocalPlayer->GetJumpscareSpawnCollisionRadius();
	const int32 MaxAttempts = LocalPlayer->GetJumpscareSpawnMaxAttempts();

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
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] Failed to find valid Jumpscare spawn location; retrying later."));
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AJumpscareEnemy* Enemy = LocalWorld->SpawnActor<AJumpscareEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Night1Scenario] Failed to spawn Jumpscare enemy."));
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	ActiveJumpscareEnemy = Enemy;
	Enemy->OnDestroyed.AddDynamic(this, &UNight1Scenario::HandleActiveJumpscareEnemyDestroyed);

	LocalWorld->GetTimerManager().ClearTimer(JumpscareApproachTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(
		JumpscareApproachTimerHandle,
		this,
		&UNight1Scenario::BeginJumpscareApproach,
		FMath::Max(0.f, LocalPlayer->GetJumpscareNight1BeginApproachAfterSeconds()),
		false
	);

	UE_LOG(LogTemp, Log, TEXT("[Night1Scenario] Jumpscare enemy spawned at %s"), *SpawnLocation.ToString());
}

void UNight1Scenario::BeginJumpscareApproach()
{
	AJumpscareEnemy* Enemy = ActiveJumpscareEnemy.Get();
	if (!Enemy)
	{
		return;
	}
	Enemy->BeginApproach();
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

void UNight1Scenario::HandleActiveJumpscareEnemyDestroyed(AActor* /*DestroyedActor*/)
{
	UWorld* LocalWorld = GetWorldSafe();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(JumpscareApproachTimerHandle);
	}

	ActiveJumpscareEnemy = nullptr;
	ScheduleNextJumpscareSpawn(false);
}
