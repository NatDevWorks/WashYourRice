#include "poc/GameFlow/Night1Scenario.h"
#include "poc/GameFlow/NightFlowSubsystem.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/InteractableZone.h"
#include "poc/ItemPickup.h"
#include "poc/JumpscareEnemy.h"
#include "poc/Audio/PocAudioUtils.h"
#include "poc/RadarEnemy.h"
#include "poc/StalkerEnemy.h"
#include "poc/StalkerSpawnPoint.h"

#include "CollisionQueryParams.h"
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
	BindComputerInterface();
	bRiceSpillEventActive = false;
	bRiceSpillEventCompleted = false;
	RiceSpillPickupTargetCount = 0;
	RiceSpillCountdownRemainingSeconds = 0;
	RiceSpillPickupsRemaining = 0;
	ActiveRiceSpillPickups.Reset();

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
		LocalWorld->GetTimerManager().ClearTimer(RiceSpillComputerUsageTimerHandle);
		LocalWorld->GetTimerManager().ClearTimer(RiceSpillCountdownTimerHandle);
	}

	StopStalkerWarningAudio();
	CleanupRiceSpillPickups();
	UnbindComputerInterface();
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
	return bRiceSpillEventActive || ActiveStalkerWindowZone.IsValid() || ActiveStalkerEnemy.IsValid();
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

bool UNight1Scenario::DebugTriggerRiceSpillEvent()
{
	if (!bEnableRiceSpillEvent)
	{
		return false;
	}

	StartRiceSpillEvent(true);
	return bRiceSpillEventActive;
}

void UNight1Scenario::StartRiceSpillEvent(bool bResetForDebug)
{
	ABryceCharacter* LocalPlayer = GetPlayer();
	UWorld* LocalWorld = GetWorldSafe();
	if (!LocalPlayer || !LocalWorld || !bEnableRiceSpillEvent)
	{
		return;
	}

	if (bRiceSpillEventActive && !bResetForDebug)
	{
		return;
	}

	if (bRiceSpillEventCompleted && !bResetForDebug)
	{
		return;
	}

	LocalWorld->GetTimerManager().ClearTimer(RiceSpillComputerUsageTimerHandle);
	LocalWorld->GetTimerManager().ClearTimer(RiceSpillCountdownTimerHandle);

	if (bResetForDebug)
	{
		CleanupRiceSpillPickups();
		bRiceSpillEventCompleted = false;
	}

	bRiceSpillEventActive = true;
	LocalPlayer->OnRequestForceCloseComputer.Broadcast();

	SpawnRiceSpillPickups();
	if (RiceSpillPickupsRemaining <= 0)
	{
		FailRiceSpillEvent();
		return;
	}

	RiceSpillCountdownRemainingSeconds = FMath::Max(1, RiceSpillCountdownSeconds);
	LocalPlayer->ShowGameNotificationCentered(FText::FromString(TEXT("Rice spilled! Clean it up.")));
	ShowRiceSpillCountdownDialogue();
	LocalWorld->GetTimerManager().SetTimer(
		RiceSpillCountdownTimerHandle,
		this,
		&UNight1Scenario::HandleRiceSpillCountdownTick,
		1.0f,
		true
	);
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

void UNight1Scenario::BindComputerInterface()
{
	if (ABryceCharacter* LocalPlayer = GetPlayer())
	{
		LocalPlayer->OnComputerInterfaceStateChanged.AddUObject(this, &UNight1Scenario::HandleComputerInterfaceStateChanged);
	}
}

void UNight1Scenario::UnbindComputerInterface()
{
	if (ABryceCharacter* LocalPlayer = GetPlayer())
	{
		LocalPlayer->OnComputerInterfaceStateChanged.RemoveAll(this);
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

void UNight1Scenario::HandleComputerInterfaceStateChanged(bool bIsOpen)
{
	UWorld* LocalWorld = GetWorldSafe();
	if (!LocalWorld || !bEnableRiceSpillEvent || bRiceSpillEventActive || bRiceSpillEventCompleted)
	{
		return;
	}

	LocalWorld->GetTimerManager().ClearTimer(RiceSpillComputerUsageTimerHandle);
	if (bIsOpen)
	{
		LocalWorld->GetTimerManager().SetTimer(
			RiceSpillComputerUsageTimerHandle,
			this,
			&UNight1Scenario::HandleRiceSpillComputerUsageExpired,
			FMath::Max(0.1f, RiceSpillComputerUsageThresholdSeconds),
			false
		);
	}
}

void UNight1Scenario::HandleRiceSpillComputerUsageExpired()
{
	StartRiceSpillEvent(false);
}

void UNight1Scenario::HandleRiceSpillCountdownTick()
{
	if (!bRiceSpillEventActive)
	{
		return;
	}

	--RiceSpillCountdownRemainingSeconds;
	if (RiceSpillCountdownRemainingSeconds <= 0)
	{
		FailRiceSpillEvent();
		return;
	}

	ShowRiceSpillCountdownDialogue();
}

void UNight1Scenario::SpawnRiceSpillPickups()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	if (!LocalWorld || !LocalPlayer)
	{
		return;
	}

	CleanupRiceSpillPickups();

	TSubclassOf<AItemPickup> PickupClass = LocalPlayer->GetRiceSpillPickupClassOverride();
	if (!PickupClass)
	{
		PickupClass = RiceSpillPickupClass;
	}
	if (!PickupClass)
	{
		PickupClass = AItemPickup::StaticClass();
	}

	TArray<FVector> BaseSpawnCenters;
	if (!RiceSpillSpawnPointTag.IsNone())
	{
		TArray<AActor*> TaggedSpawnActors;
		UGameplayStatics::GetAllActorsWithTag(LocalWorld, RiceSpillSpawnPointTag, TaggedSpawnActors);
		for (AActor* TaggedActor : TaggedSpawnActors)
		{
			if (IsValid(TaggedActor))
			{
				BaseSpawnCenters.Add(TaggedActor->GetActorLocation());
			}
		}
	}

	if (BaseSpawnCenters.Num() == 0)
	{
		BaseSpawnCenters = RiceSpillLevelSpawnCenters;
	}

	if (BaseSpawnCenters.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightScenario] Rice spill spawn failed because no level-space spawn centers were configured."));
		return;
	}

	for (int32 Index = BaseSpawnCenters.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		if (Index != SwapIndex)
		{
			BaseSpawnCenters.Swap(Index, SwapIndex);
		}
	}

	RiceSpillPickupTargetCount = 0;
	RiceSpillPickupsRemaining = 0;
	for (int32 Index = 0; Index < FMath::Max(1, RiceSpillPickupCount); ++Index)
	{
		const FVector BaseCenter = BaseSpawnCenters[Index % BaseSpawnCenters.Num()];
		FVector SpawnLocation = BaseCenter;

		if (RiceSpillSpawnJitterRadius > 0.0f)
		{
			const FVector JitterDir = FMath::VRand();
			const FVector2D Jitter2D(JitterDir.X, JitterDir.Y);
			const FVector2D SafeJitterDir = Jitter2D.GetSafeNormal();
			const FVector2D Jitter = SafeJitterDir * FMath::FRandRange(0.0f, RiceSpillSpawnJitterRadius);
			SpawnLocation.X += Jitter.X;
			SpawnLocation.Y += Jitter.Y;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		AItemPickup* SpawnedPickup = LocalWorld->SpawnActor<AItemPickup>(PickupClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
		if (!SpawnedPickup)
		{
			continue;
		}

		SpawnedPickup->ItemId = LocalPlayer->GetRiceSpillItemId();
		SpawnedPickup->DisplayName = LocalPlayer->GetRiceSpillDisplayName();
		SpawnedPickup->bGrantInventoryItemOnPickup = false;
		SpawnedPickup->OnCollected.AddDynamic(this, &UNight1Scenario::HandleRicePickupCollected);
		ActiveRiceSpillPickups.Add(SpawnedPickup);
		++RiceSpillPickupTargetCount;
		++RiceSpillPickupsRemaining;
	}
}

void UNight1Scenario::CleanupRiceSpillPickups()
{
	for (TWeakObjectPtr<AItemPickup>& Pickup : ActiveRiceSpillPickups)
	{
		if (Pickup.IsValid())
		{
			Pickup->OnCollected.RemoveAll(this);
			Pickup->Destroy();
		}
	}

	ActiveRiceSpillPickups.Reset();
	RiceSpillPickupTargetCount = 0;
	RiceSpillPickupsRemaining = 0;
}

void UNight1Scenario::HandleRicePickupCollected(AItemPickup* Pickup)
{
	if (!bRiceSpillEventActive)
	{
		return;
	}

	if (Pickup)
	{
		Pickup->OnCollected.RemoveAll(this);
		ActiveRiceSpillPickups.RemoveAll([Pickup](const TWeakObjectPtr<AItemPickup>& Entry)
		{
			return !Entry.IsValid() || Entry.Get() == Pickup;
		});
	}
	else
	{
		ActiveRiceSpillPickups.RemoveAll([](const TWeakObjectPtr<AItemPickup>& Entry)
		{
			return !Entry.IsValid();
		});
	}

	RiceSpillPickupsRemaining = FMath::Max(0, RiceSpillPickupsRemaining - 1);
	if (RiceSpillPickupsRemaining <= 0)
	{
		CompleteRiceSpillEvent();
		return;
	}

	ShowRiceSpillCountdownDialogue();
}

void UNight1Scenario::CompleteRiceSpillEvent()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(RiceSpillCountdownTimerHandle);
	}

	bRiceSpillEventActive = false;
	bRiceSpillEventCompleted = true;
	CleanupRiceSpillPickups();

	if (LocalPlayer)
	{
		LocalPlayer->ShowGameNotificationCentered(FText::FromString(TEXT("Rice cleaned up.")));
		LocalPlayer->ShowDialogue(FText::FromString(TEXT("Rice cleaned up. Back to work.")), 2.0f, FLinearColor::Green);
	}
}

void UNight1Scenario::FailRiceSpillEvent()
{
	UWorld* LocalWorld = GetWorldSafe();
	ABryceCharacter* LocalPlayer = GetPlayer();
	if (LocalWorld)
	{
		LocalWorld->GetTimerManager().ClearTimer(RiceSpillCountdownTimerHandle);
	}

	bRiceSpillEventActive = false;
	CleanupRiceSpillPickups();

	if (LocalPlayer)
	{
		LocalPlayer->TriggerGameOverForReason(EGameOverReason::RiceSpill);
	}
}

void UNight1Scenario::ShowRiceSpillCountdownDialogue() const
{
	if (ABryceCharacter* LocalPlayer = GetPlayer())
	{
		LocalPlayer->ShowDialogue(BuildRiceSpillStatusText(), 1.1f, FLinearColor::Red);
	}
}

FText UNight1Scenario::BuildRiceSpillStatusText() const
{
	return FText::FromString(FString::Printf(
		TEXT("Rice cleanup: %d/%d | %ds left"),
		FMath::Max(0, RiceSpillPickupTargetCount - RiceSpillPickupsRemaining),
		FMath::Max(0, RiceSpillPickupTargetCount),
		FMath::Max(0, RiceSpillCountdownRemainingSeconds)));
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
	LocalPlayer->ShowMutedAudioEnemySpawnNotification();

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
	LocalPlayer->ShowMutedAudioEnemySpawnNotification();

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
	LocalPlayer->ShowMutedAudioEnemySpawnNotification();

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
	if (!EnemyCDO || !EnemyCDO->WarningSound || PocAudioUtils::IsMasterVolumeMuted())
	{
		return;
	}

	UAudioComponent* SpawnedAudio = UGameplayStatics::SpawnSoundAtLocation(
		GetWorldSafe(),
		EnemyCDO->WarningSound,
		Location,
		FRotator::ZeroRotator,
		PocAudioUtils::ScaleByMasterVolume(EnemyCDO->WarningSoundVolumeMultiplier),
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