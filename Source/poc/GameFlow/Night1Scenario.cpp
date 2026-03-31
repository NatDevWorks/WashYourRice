#include "poc/GameFlow/Night1Scenario.h"
#include "poc/GameFlow/NightFlowSubsystem.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/InteractableZone.h"
#include "poc/JumpscareEnemy.h"
#include "poc/RadarEnemy.h"
#include "poc/StalkerEnemy.h"
#include "poc/StalkerSpawnPoint.h"

#include "CollisionShape.h"
#include "Components/AudioComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

static float GetDifficultySpawnScale(UWorld* World)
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

void UNight1Scenario::StartScenario()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	UElapsedTimeCounter* Counter = GetTimeCounter();

	if (!LocalWorld || !LocalPlayer || !Counter)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Missing World/Player/Counter; cannot start for Night %d."), GetScenarioNightNumber());
		return;
	}

	bFirstSpawnScheduled = false;
	bJumpscareFirstSpawnScheduled = false;
	bStalkerFirstSpawnScheduled = false;
	bRadarSpawnQueued = false;
	bJumpscareSpawnQueued = false;
	bStalkerSpawnQueued = false;
	ActiveRadarEnemy = nullptr;
	ActiveJumpscareEnemy = nullptr;
	ActiveStalkerEnemy = nullptr;
	ClearActiveStalkerThreat(true);

	LocalWorld->GetTimerManager().ClearTimer(RadarSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(RadarForcePuzzleTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(JumpscareSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(JumpscareApproachTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(StalkerSpawnTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(StalkerWarningTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(StalkerWarningAudioStopTimerHandle);
	StopStalkerWarningAudio();

	BindClock();
	BindResting();

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Started generic scenario logic for Night %d"), GetScenarioNightNumber());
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
		LocalWorld->GetTimerManager().ClearTimer(StalkerSpawnTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(StalkerWarningTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(StalkerWarningAudioStopTimerHandle);
	}

	StopStalkerWarningAudio();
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

	if (ActiveStalkerEnemy.IsValid())
	{
		ActiveStalkerEnemy->Destroy();
	}
	ActiveStalkerEnemy = nullptr;
	ClearActiveStalkerThreat(true);
	bStalkerFirstSpawnScheduled = false;

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Shutdown for Night %d"), GetScenarioNightNumber());

	Super::ShutdownScenario();
}

bool UNight1Scenario::HasBlockingThreat() const
{
	return ActiveStalkerWindowZone.IsValid() || ActiveStalkerEnemy.IsValid();
}

bool UNight1Scenario::IsStalkerThreatActiveAtZone(const AInteractableZone* Zone) const
{
	return Zone && ActiveStalkerWindowZone.Get() == Zone;
}

bool UNight1Scenario::IsStalkerWarningAtZone(const AInteractableZone* Zone) const
{
	UWorld* LocalWorld = GetWorldSafe();
	return Zone && ActiveStalkerWindowZone.Get() == Zone && LocalWorld && LocalWorld->GetTimerManager().IsTimerActive(StalkerWarningTimerHandle);
}

bool UNight1Scenario::TryBarricadeStalkerAtZone(AInteractableZone* Zone, ABryceCharacter* PlayerCharacter)
{
	UWorld* LocalWorld = GetWorldSafe();
	if (!LocalWorld || !PlayerCharacter || !Zone)
	{
		return false;
	}

	if (ActiveStalkerWindowZone.Get() != Zone)
	{
		return false;
	}

	if (!LocalWorld->GetTimerManager().IsTimerActive(StalkerWarningTimerHandle))
	{
		return false;
	}

	if (!PlayerCharacter->HasItem(PlayerCharacter->GetWoodenBoardsItemId(), 1))
	{
		return false;
	}

	LocalWorld->GetTimerManager().ClearTimer(StalkerWarningTimerHandle);
	StopStalkerWarningAudio();
	ClearActiveStalkerThreat(true);

	PlayerCharacter->ShowGameNotification(FText::FromString(TEXT("Window barricaded.")));
	ScheduleNextStalkerSpawn(false);
	return true;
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

	if (bStalkerSpawnQueued)
	{
		bStalkerSpawnQueued = false;
		BeginStalkerWarning();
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

	if (LocalPlayer->IsRadarNightEnabled(GetScenarioNightNumber()) &&
		!bFirstSpawnScheduled &&
		HasReachedStartTime(Hour24, Minute,
			LocalPlayer->GetRadarStartHourForNight(GetScenarioNightNumber()),
			LocalPlayer->GetRadarStartMinuteForNight(GetScenarioNightNumber())))
	{
		bFirstSpawnScheduled = true;
		ScheduleNextRadarSpawn(true);
	}

	if (LocalPlayer->IsJumpscareNightEnabled(GetScenarioNightNumber()) &&
		!bJumpscareFirstSpawnScheduled &&
		HasReachedStartTime(Hour24, Minute,
			LocalPlayer->GetJumpscareStartHourForNight(GetScenarioNightNumber()),
			LocalPlayer->GetJumpscareStartMinuteForNight(GetScenarioNightNumber())))
	{
		bJumpscareFirstSpawnScheduled = true;
		ScheduleNextJumpscareSpawn(true);
	}

	if (LocalPlayer->IsStalkerNightEnabled(GetScenarioNightNumber()) &&
		!bStalkerFirstSpawnScheduled &&
		HasReachedStartTime(Hour24, Minute,
			LocalPlayer->GetStalkerStartHourForNight(GetScenarioNightNumber()),
			LocalPlayer->GetStalkerStartMinuteForNight(GetScenarioNightNumber())))
	{
		bStalkerFirstSpawnScheduled = true;
		ScheduleNextStalkerSpawn(true);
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
	if (!LocalPlayer->IsRadarNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	const float MinMinutes = bFirst
		? LocalPlayer->GetRadarFirstSpawnDelayMinMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetRadarSpawnIntervalMinMinutesForNight(GetScenarioNightNumber());
	const float MaxMinutes = bFirst
		? LocalPlayer->GetRadarFirstSpawnDelayMaxMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetRadarSpawnIntervalMaxMinutesForNight(GetScenarioNightNumber());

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

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d next Radar spawn in %.2f in-game minutes (%.2f seconds)"), GetScenarioNightNumber(), DelayMinutes, DelaySeconds);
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

	if (!LocalPlayer->IsJumpscareNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	if (ActiveJumpscareEnemy.IsValid())
	{
		return;
	}

	const float MinMinutes = bFirst
		? LocalPlayer->GetJumpscareFirstSpawnDelayMinMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetJumpscareSpawnIntervalMinMinutesForNight(GetScenarioNightNumber());
	const float MaxMinutes = bFirst
		? LocalPlayer->GetJumpscareFirstSpawnDelayMaxMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetJumpscareSpawnIntervalMaxMinutesForNight(GetScenarioNightNumber());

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

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d next Jumpscare spawn in %.2f in-game minutes (%.2f seconds)"), GetScenarioNightNumber(), DelayMinutes, DelaySeconds);
}

void UNight1Scenario::ScheduleNextStalkerSpawn(bool bFirst)
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	UElapsedTimeCounter* Counter = GetTimeCounter();

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	if (!LocalPlayer->IsStalkerNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	if (ActiveStalkerEnemy.IsValid() || ActiveStalkerWindowZone.IsValid())
	{
		return;
	}

	const float MinMinutes = bFirst
		? LocalPlayer->GetStalkerFirstSpawnDelayMinMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetStalkerSpawnIntervalMinMinutesForNight(GetScenarioNightNumber());
	const float MaxMinutes = bFirst
		? LocalPlayer->GetStalkerFirstSpawnDelayMaxMinutesForNight(GetScenarioNightNumber())
		: LocalPlayer->GetStalkerSpawnIntervalMaxMinutesForNight(GetScenarioNightNumber());
	const float DelayMinutes = FMath::FRandRange(FMath::Max(0.f, MinMinutes), FMath::Max(MinMinutes, MaxMinutes));

	float DelaySeconds = DelayMinutes * 60.f;
	if (Counter)
	{
		DelaySeconds = Counter->InGameMinutesToRealTime(DelayMinutes);
	}

	LocalWorld->GetTimerManager().ClearTimer(StalkerSpawnTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(StalkerSpawnTimerHandle, this, &UNight1Scenario::BeginStalkerWarning, DelaySeconds, false);

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d next Stalker warning in %.2f in-game minutes (%.2f seconds)"), GetScenarioNightNumber(), DelayMinutes, DelaySeconds);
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

	if (LocalPlayer && LocalPlayer->IsResting())
	{
		bRadarSpawnQueued = true;
		UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d radar spawn queued (player resting)."), GetScenarioNightNumber());
		return;
	}

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}
	if (!LocalPlayer->IsRadarNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	if (ActiveRadarEnemy.IsValid())
	{
		return;
	}

	TSubclassOf<ARadarEnemy> EnemyClass = LocalPlayer->GetRadarEnemyClassForNight(GetScenarioNightNumber());
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] RadarEnemyClass is not set on BryceCharacter for Night %d."), GetScenarioNightNumber());
		ScheduleNextRadarSpawn(false);
		return;
	}

	const FVector Origin = LocalPlayer->GetActorLocation();
	const float MinDist = LocalPlayer->GetRadarSpawnMinDistanceForNight(GetScenarioNightNumber());
	const float MaxDist = LocalPlayer->GetRadarSpawnMaxDistanceForNight(GetScenarioNightNumber());
	const float CollisionRadius = LocalPlayer->GetRadarSpawnCollisionRadiusForNight(GetScenarioNightNumber());
	const int32 MaxAttempts = LocalPlayer->GetRadarSpawnMaxAttemptsForNight(GetScenarioNightNumber());

	FVector SpawnLocation = Origin;
	bool bFound = false;

	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		const float AngleRadians = FMath::FRandRange(0.0f, 2.0f * PI);
		const FVector Dir(FMath::Cos(AngleRadians), FMath::Sin(AngleRadians), 0.0f);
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
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Failed to find valid Radar spawn location for Night %d; retrying later."), GetScenarioNightNumber());
		ScheduleNextRadarSpawn(false);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ARadarEnemy* Enemy = LocalWorld->SpawnActor<ARadarEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Failed to spawn Radar enemy for Night %d."), GetScenarioNightNumber());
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
		FMath::Max(0.f, LocalPlayer->GetRadarForcePuzzleAfterSecondsForNight(GetScenarioNightNumber())),
		false
	);

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d radar enemy spawned at %s"), GetScenarioNightNumber(), *SpawnLocation.ToString());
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

	if (LocalPlayer && LocalPlayer->IsResting())
	{
		bJumpscareSpawnQueued = true;
		UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d jumpscare spawn queued (player resting)."), GetScenarioNightNumber());
		return;
	}

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	if (!LocalPlayer->IsJumpscareNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	if (ActiveJumpscareEnemy.IsValid())
	{
		return;
	}

	TSubclassOf<AJumpscareEnemy> EnemyClass = LocalPlayer->GetJumpscareEnemyClassForNight(GetScenarioNightNumber());
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] JumpscareEnemyClass is not set on BryceCharacter for Night %d."), GetScenarioNightNumber());
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	const FVector Origin = LocalPlayer->GetActorLocation();
	const float MinDist = LocalPlayer->GetJumpscareSpawnMinDistanceForNight(GetScenarioNightNumber());
	const float MaxDist = LocalPlayer->GetJumpscareSpawnMaxDistanceForNight(GetScenarioNightNumber());
	const float CollisionRadius = LocalPlayer->GetJumpscareSpawnCollisionRadiusForNight(GetScenarioNightNumber());
	const int32 MaxAttempts = LocalPlayer->GetJumpscareSpawnMaxAttemptsForNight(GetScenarioNightNumber());
	const AJumpscareEnemy* EnemyCDO = EnemyClass ? Cast<AJumpscareEnemy>(EnemyClass->GetDefaultObject()) : nullptr;
	const float SpawnClearanceRadius = FMath::Max(CollisionRadius, EnemyCDO ? EnemyCDO->GetSpawnClearanceRadius() : 0.0f);
	const float SpawnClearanceHalfHeight = FMath::Max(SpawnClearanceRadius, EnemyCDO ? EnemyCDO->GetSpawnClearanceHalfHeight() : SpawnClearanceRadius);

	FCollisionObjectQueryParams SpawnObjectTypes;
	SpawnObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	SpawnObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams SpawnQueryParams(SCENE_QUERY_STAT(JumpscareSpawn), false, LocalPlayer);

	FVector SpawnLocation = Origin;
	bool bFound = false;

	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		const float AngleRadians = FMath::FRandRange(0.0f, 2.0f * PI);
		const FVector Dir(FMath::Cos(AngleRadians), FMath::Sin(AngleRadians), 0.0f);
		const float Dist = FMath::FRandRange(FMath::Max(0.f, MinDist), FMath::Max(MinDist, MaxDist));
		const FVector Candidate = Origin + Dir * Dist;
		const FVector TraceStart(Candidate.X, Candidate.Y, Origin.Z + 250.0f);
		const FVector TraceEnd(Candidate.X, Candidate.Y, Origin.Z - 900.0f);

		FHitResult FloorHit;
		const bool bFoundFloor = LocalWorld->LineTraceSingleByObjectType(
			FloorHit,
			TraceStart,
			TraceEnd,
			SpawnObjectTypes,
			SpawnQueryParams
		);

		if (!bFoundFloor || !FloorHit.bBlockingHit)
		{
			continue;
		}

		const FVector SpawnFloorPoint = FloorHit.ImpactPoint;
		const FVector Center = SpawnFloorPoint + FVector(0.0f, 0.0f, SpawnClearanceHalfHeight + 2.0f);

		FHitResult CeilingHit;
		const bool bHasCeiling = LocalWorld->LineTraceSingleByObjectType(
			CeilingHit,
			Center,
			Center + FVector(0.0f, 0.0f, 800.0f),
			SpawnObjectTypes,
			SpawnQueryParams
		);

		if (!bHasCeiling || !CeilingHit.bBlockingHit)
		{
			continue;
		}

		const bool bOverlaps = LocalWorld->OverlapAnyTestByObjectType(
			Center,
			FQuat::Identity,
			SpawnObjectTypes,
			FCollisionShape::MakeCapsule(SpawnClearanceRadius, SpawnClearanceHalfHeight),
			SpawnQueryParams
		);

		const float Dist2D = FVector::Dist2D(Origin, SpawnFloorPoint);

		if (!bOverlaps && Dist2D >= MinDist && Dist2D <= MaxDist)
		{
			SpawnLocation = SpawnFloorPoint;
			bFound = true;
			break;
		}
	}

	if (!bFound)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Failed to find valid Jumpscare spawn location for Night %d; retrying later."), GetScenarioNightNumber());
		ScheduleNextJumpscareSpawn(false);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AJumpscareEnemy* Enemy = LocalWorld->SpawnActor<AJumpscareEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Failed to spawn Jumpscare enemy for Night %d."), GetScenarioNightNumber());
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
		FMath::Max(0.f, LocalPlayer->GetJumpscareBeginApproachAfterSecondsForNight(GetScenarioNightNumber())),
		false
	);

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d jumpscare enemy spawned at %s"), GetScenarioNightNumber(), *SpawnLocation.ToString());
}

void UNight1Scenario::BeginStalkerWarning()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();

	if (LocalPlayer && LocalPlayer->IsTutorialActive())
	{
		ScheduleNextStalkerSpawn(false);
		return;
	}

	if (LocalPlayer && LocalPlayer->IsResting())
	{
		bStalkerSpawnQueued = true;
		UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d stalker warning queued (player resting)."), GetScenarioNightNumber());
		return;
	}

	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	if (!LocalPlayer->IsStalkerNightEnabled(GetScenarioNightNumber()))
	{
		return;
	}

	if (ActiveStalkerEnemy.IsValid() || ActiveStalkerWindowZone.IsValid())
	{
		return;
	}

	AStalkerSpawnPoint* SpawnPoint = ChooseStalkerSpawnPoint();
	AInteractableZone* WindowZone = SpawnPoint ? SpawnPoint->GetLinkedWindowZone() : nullptr;
	if (!SpawnPoint || !WindowZone)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] No valid stalker spawn point/window zone found for Night %d."), GetScenarioNightNumber());
		ScheduleNextStalkerSpawn(false);
		return;
	}

	ActiveStalkerSpawnPoint = SpawnPoint;
	ActiveStalkerWindowZone = WindowZone;
	WindowZone->SetWindowBarricadeActive(true);

	PlayStalkerWarningAudio(SpawnPoint->GetActorLocation());

	LocalWorld->GetTimerManager().ClearTimer(StalkerWarningTimerHandle);
	LocalWorld->GetTimerManager().SetTimer(
		StalkerWarningTimerHandle,
		this,
		&UNight1Scenario::ResolveStalkerWarning,
		FMath::Max(0.1f, LocalPlayer->GetStalkerWarningDurationSecondsForNight(GetScenarioNightNumber())),
		false
	);

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d stalker warning started at %s"), GetScenarioNightNumber(), *SpawnPoint->GetActorLocation().ToString());
}

void UNight1Scenario::ResolveStalkerWarning()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	AStalkerSpawnPoint* SpawnPoint = ActiveStalkerSpawnPoint.Get();
	AInteractableZone* WindowZone = ActiveStalkerWindowZone.Get();

	StopStalkerWarningAudio();
	if (WindowZone)
	{
		WindowZone->SetWindowBarricadeActive(false);
	}

	if (!LocalWorld || !LocalPlayer || !SpawnPoint)
	{
		ClearActiveStalkerThreat(true);
		ScheduleNextStalkerSpawn(false);
		return;
	}

	if (ActiveStalkerEnemy.IsValid())
	{
		return;
	}

	TSubclassOf<AStalkerEnemy> EnemyClass = LocalPlayer->GetStalkerEnemyClassForNight(GetScenarioNightNumber());
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] StalkerEnemyClass is not set on BryceCharacter for Night %d."), GetScenarioNightNumber());
		ClearActiveStalkerThreat(true);
		ScheduleNextStalkerSpawn(false);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStalkerEnemy* Enemy = LocalWorld->SpawnActor<AStalkerEnemy>(EnemyClass, SpawnPoint->GetActorLocation(), SpawnPoint->GetActorRotation(), Params);
	if (!Enemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Failed to spawn stalker enemy for Night %d."), GetScenarioNightNumber());
		ClearActiveStalkerThreat(true);
		ScheduleNextStalkerSpawn(false);
		return;
	}

	ActiveStalkerEnemy = Enemy;
	Enemy->OnDestroyed.AddDynamic(this, &UNight1Scenario::HandleActiveStalkerEnemyDestroyed);
	LocalPlayer->ForceCloseNonPausedUIForEnemyAttack(true);
	Enemy->BeginApproach();

	UE_LOG(LogTemp, Log, TEXT("[NightScenario] Night %d stalker enemy spawned at %s"), GetScenarioNightNumber(), *SpawnPoint->GetActorLocation().ToString());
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

AStalkerSpawnPoint* UNight1Scenario::ChooseStalkerSpawnPoint() const
{
	UWorld* LocalWorld = GetWorldSafe();
	if (!LocalWorld)
	{
		return nullptr;
	}

	TArray<AStalkerSpawnPoint*> Candidates;
	for (TActorIterator<AStalkerSpawnPoint> It(LocalWorld); It; ++It)
	{
		AStalkerSpawnPoint* SpawnPoint = *It;
		if (!IsValid(SpawnPoint) || !SpawnPoint->IsEnabled() || !SpawnPoint->GetLinkedWindowZone())
		{
			continue;
		}
		Candidates.Add(SpawnPoint);
	}

	if (Candidates.Num() == 0)
	{
		return nullptr;
	}

	return Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
}

void UNight1Scenario::PlayStalkerWarningAudio(const FVector& Location)
{
	StopStalkerWarningAudio();

	ABryceCharacter* LocalPlayer = GetPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	TSubclassOf<AStalkerEnemy> EnemyClass = LocalPlayer->GetStalkerEnemyClassForNight(GetScenarioNightNumber());
	const AStalkerEnemy* EnemyCDO = EnemyClass ? Cast<AStalkerEnemy>(EnemyClass->GetDefaultObject()) : nullptr;
	if (!EnemyCDO || !EnemyCDO->WarningSound)
	{
		return;
	}

	UAudioComponent* SpawnedAudio = UGameplayStatics::SpawnSoundAtLocation(
		GetWorldSafe(),
		EnemyCDO->WarningSound,
		Location,
		FRotator::ZeroRotator,
		EnemyCDO->WarningSoundVolumeMultiplier,
		EnemyCDO->WarningSoundPitchMultiplier,
		0.0f,
		EnemyCDO->WarningSoundAttenuationSettings
	);

	ActiveStalkerWarningAudio = SpawnedAudio;

	if (SpawnedAudio && EnemyCDO->WarningSoundStopAfterSeconds > 0.f)
	{
		if (UWorld* LocalWorld = GetWorldSafe())
		{
			LocalWorld->GetTimerManager().SetTimer(
				StalkerWarningAudioStopTimerHandle,
				this,
				&UNight1Scenario::StopStalkerWarningAudio,
				EnemyCDO->WarningSoundStopAfterSeconds,
				false
			);
		}
	}
}

void UNight1Scenario::StopStalkerWarningAudio()
{
	if (UWorld* LocalWorld = GetWorldSafe())
	{
		LocalWorld->GetTimerManager().ClearTimer(StalkerWarningAudioStopTimerHandle);
	}

	if (UAudioComponent* AudioComp = ActiveStalkerWarningAudio.Get())
	{
		if (IsValid(AudioComp))
		{
			AudioComp->Stop();
		}
	}

	ActiveStalkerWarningAudio = nullptr;
}

void UNight1Scenario::ClearActiveStalkerThreat(bool bClearPointers)
{
	if (AInteractableZone* WindowZone = ActiveStalkerWindowZone.Get())
	{
		WindowZone->SetWindowBarricadeActive(false);
	}

	if (bClearPointers)
	{
		ActiveStalkerSpawnPoint = nullptr;
		ActiveStalkerWindowZone = nullptr;
	}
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

void UNight1Scenario::HandleActiveStalkerEnemyDestroyed(AActor* /*DestroyedActor*/)
{
	StopStalkerWarningAudio();
	ActiveStalkerEnemy = nullptr;
	ClearActiveStalkerThreat(true);
	ScheduleNextStalkerSpawn(false);
}