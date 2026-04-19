#include "poc/GameFlow/NightFlowSubsystem.h"

#include "poc/GameFlow/PocSaveGame.h"
#include "poc/GameFlow/NightScenarioBase.h"
#include "poc/GameFlow/Night1Scenario.h"
#include "poc/GameFlow/Night2Scenario.h"
#include "poc/GameFlow/Night3Scenario.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/Computer/ComputerProgressSubsystem.h"
#include "poc/InventoryComponent.h"

#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/PackageName.h"

const FString UNightFlowSubsystem::SaveSlot = TEXT("WYR_SaveSlot0");

namespace
{
	bool DoesNightMapPackageExist(const FName MapName)
	{
		if (MapName.IsNone())
		{
			return false;
		}

		const FString ShortName = MapName.ToString();
		FString UnusedFilename;
		return FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Maps/%s"), *ShortName), &UnusedFilename);
	}

	void EnsureNightOneStarterFlashlight(ABryceCharacter* Player)
	{
		if (!Player)
		{
			return;
		}

		UInventoryComponent* Inventory = Player->GetInventoryComponent();
		if (!Inventory)
		{
			return;
		}

		const FName BrokenFlashlightItemId = Player->GetBrokenFlashlightItemId();
		const FName WorkingFlashlightItemId = Player->GetFlashlightItemId();
		if (BrokenFlashlightItemId.IsNone() || WorkingFlashlightItemId.IsNone())
		{
			return;
		}

		if (!Inventory->Has(BrokenFlashlightItemId, 1) && !Inventory->Has(WorkingFlashlightItemId, 1))
		{
			Inventory->RegisterDisplayName(BrokenFlashlightItemId, Player->GetBrokenFlashlightDisplayName());
			Inventory->Add(BrokenFlashlightItemId, 1);
		}
	}

	bool HasCompletedNight(const UPocSaveGame* Save, int32 NightNumber)
	{
		if (!Save || NightNumber <= 0)
		{
			return false;
		}

		if (NightNumber == 1 && Save->bNight1Completed)
		{
			return true;
		}

		return Save->NextNightToPlay > NightNumber;
	}

	void ResetRuntimePuzzleStateForNight(const UPocSaveGame* Save, int32 ActiveNightNumber, UComputerProgressSubsystem* Prog)
	{
		if (!Prog)
		{
			return;
		}

		Prog->ResetPuzzleProgressOnly();
		Prog->bSumBatteryRewardGranted = HasCompletedNight(Save, 1);
		Prog->bTutorialCircuitRewardGranted = HasCompletedNight(Save, 1);
		Prog->bNight2WoodenBoardsRewardGranted = HasCompletedNight(Save, 2);
		Prog->bNight3RiceBowlRewardGranted = HasCompletedNight(Save, 3);
	}
}

bool UNightFlowSubsystem::HasBlockingEnemyThreat() const
{
	return ActiveScenario ? ActiveScenario->HasBlockingThreat() : false;
}

bool UNightFlowSubsystem::IsStalkerThreatActiveAtZone(const AInteractableZone* Zone) const
{
	return ActiveScenario ? ActiveScenario->IsStalkerThreatActiveAtZone(Zone) : false;
}

bool UNightFlowSubsystem::IsStalkerWarningAtZone(const AInteractableZone* Zone) const
{
	return ActiveScenario ? ActiveScenario->IsStalkerWarningAtZone(Zone) : false;
}

bool UNightFlowSubsystem::TryBarricadeActiveStalkerAtZone(AInteractableZone* Zone, ABryceCharacter* Player)
{
	return ActiveScenario ? ActiveScenario->TryBarricadeStalkerAtZone(Zone, Player) : false;
}

bool UNightFlowSubsystem::DevTriggerRiceSpillEvent()
{
	return ActiveScenario ? ActiveScenario->DebugTriggerRiceSpillEvent() : false;
}


void UNightFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	EnsureDefaultNightEntries();
	LoadOrCreateSave();
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UNightFlowSubsystem::HandlePostLoadMapWithWorld);

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Initialized. MaxImplemented=%d SaveLoaded=%s NextNight=%d"),
		GetMaxImplementedNight(),
		CurrentSave ? TEXT("true") : TEXT("false"),
		CurrentSave ? CurrentSave->NextNightToPlay : -1);
}

void UNightFlowSubsystem::Deinitialize()
{
	if (PostLoadMapHandle.IsValid())
	{
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
		PostLoadMapHandle.Reset();
	}
	
	if (ActiveScenario)
	{
		ActiveScenario->ShutdownScenario();
		ActiveScenario = nullptr;
	}

	Super::Deinitialize();
}

void UNightFlowSubsystem::BeginNewGameFlow()
{
	UE_LOG(LogTemp, Log, TEXT("[NightFlow] BeginNewGameFlow"));
	ClearReturnToTitleTimer();
	ClearLoadingAdvanceTimer();
	DeleteSaveOnDisk();
	LoadOrCreateSave();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Prog = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			Prog->ResetAllRuntimeState();
		}
	}

	PendingStartMode = ENightStartMode::NewGame;
	PendingNightNumber = 1;
	PendingDifficulty = EGameDifficulty::Normal;
	bPendingIntroStory = true;
	LoadingAdvanceRecoveryCount = 0;
}

void UNightFlowSubsystem::BeginContinueFlow()
{
	UE_LOG(LogTemp, Log, TEXT("[NightFlow] BeginContinueFlow"));
	ClearReturnToTitleTimer();
	ClearLoadingAdvanceTimer();

	LoadOrCreateSave();

	PendingStartMode = ENightStartMode::ContinueGame;
	PendingNightNumber = (CurrentSave ? CurrentSave->NextNightToPlay : 1);
	PendingDifficulty = EGameDifficulty::Normal;
	bPendingIntroStory = false;
	LoadingAdvanceRecoveryCount = 0;
}

void UNightFlowSubsystem::QueueStartNightFromTitle(int32 NightNumber, EGameDifficulty Difficulty)
{
	ClearReturnToTitleTimer();
	ClearLoadingAdvanceTimer();

	PendingNightNumber = NightNumber;
	PendingDifficulty = Difficulty;
	if (PendingStartMode == ENightStartMode::None)
	{
		PendingStartMode = ENightStartMode::NewGame;
	}

	FlowState = ENightFlowState::Loading;
	LoadingAdvanceRecoveryCount = 0;

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Queued start: Night=%d Mode=%d Difficulty=%d"), PendingNightNumber, (int32)PendingStartMode, (int32)PendingDifficulty);
}

void UNightFlowSubsystem::ContinueFromStoryScene()
{
	if (PendingStartMode == ENightStartMode::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightFlow] ContinueFromStoryScene ignored because no night start is pending."));
		return;
	}

	bPendingIntroStory = false;
	FlowState = ENightFlowState::Loading;
	LoadingAdvanceRecoveryCount = 0;
	bFastAdvanceNextLoading = false;

	if (UWorld* World = GetWorld())
	{
		UE_LOG(LogTemp, Log, TEXT("[NightFlow] Story scene complete. Returning to LoadingScreen before Night %d."), PendingNightNumber);
		UGameplayStatics::OpenLevel(World, LoadingMapName);
	}
}

bool UNightFlowSubsystem::BeginEndingCutsceneFlow(FName EndingMapName)
{
	UWorld* World = GetWorld();
	if (!World || EndingMapName.IsNone())
	{
		return false;
	}

	if (FlowState == ENightFlowState::InNight && ActiveNightNumber > 0)
	{
		if (UElapsedTimeCounter* Counter = World->GetSubsystem<UElapsedTimeCounter>())
		{
			UnbindNightCompletion(Counter);
			Counter->SetEnabledForNight(false);
		}

		if (CurrentSave)
		{
			if (ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
			{
				CaptureRuntimeToSave(Player, true);
			}
			MarkNightCompletedInSave(ActiveNightNumber);
			WriteSaveToDisk();
		}
	}

	ClearReturnToTitleTimer();
	ClearLoadingAdvanceTimer();
	PendingStartMode = ENightStartMode::None;
	PendingNightNumber = 1;
	PendingDifficulty = EGameDifficulty::Normal;
	bPendingIntroStory = false;
	LoadingAdvanceRecoveryCount = 0;
	bFastAdvanceNextLoading = false;
	FlowState = ENightFlowState::Transition;

	if (ActiveScenario)
	{
		ActiveScenario->ShutdownScenario();
		ActiveScenario = nullptr;
	}

	const FString OpenOptions = FString::Printf(TEXT("game=/Script/poc.StorySceneGameMode"));
	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Opening ending cutscene map: %s"), *EndingMapName.ToString());
	UGameplayStatics::OpenLevel(World, EndingMapName, true, OpenOptions);
	return true;
}

void UNightFlowSubsystem::AbortToTitle(UWorld* World)
{
	if (!World)
	{
		World = GetWorld();
	}
	if (!World)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] AbortToTitle"));

	ClearReturnToTitleTimer();
	ClearLoadingAdvanceTimer();

	// clear pending starts to avoid loops
	PendingStartMode = ENightStartMode::None;
	PendingNightNumber = 1;
	PendingDifficulty = EGameDifficulty::Normal;
	bPendingIntroStory = false;
	bStartWithTutorial = false;
	LoadingAdvanceRecoveryCount = 0;
	bFastAdvanceNextLoading = false;

	ActiveNightNumber = 0;
	ActiveDifficulty = EGameDifficulty::Normal;
	FlowState = ENightFlowState::Transition;

	if (ActiveScenario)
	{
		ActiveScenario->ShutdownScenario();
		ActiveScenario = nullptr;
	}

	UGameplayStatics::OpenLevel(World, TitleMapName);
}

bool UNightFlowSubsystem::HasSaveOnDisk() const
{
	return UGameplayStatics::DoesSaveGameExist(SaveSlot, SaveUserIndex);
}

int32 UNightFlowSubsystem::GetMaxImplementedNight() const
{
	int32 MaxNight = 0;
	for (const FNightScenarioEntry& Entry : ImplementedNights)
	{
		if (Entry.ScenarioClass && Entry.NightNumber > MaxNight)
		{
			MaxNight = Entry.NightNumber;
		}
	}
	return FMath::Max(1, MaxNight);
}

bool UNightFlowSubsystem::CanContinueGame() const
{
	return CurrentSave && CurrentSave->NextNightToPlay >= 1;
}

int32 UNightFlowSubsystem::GetSavedNextNightToPlay() const
{
	return CurrentSave ? CurrentSave->NextNightToPlay : 1;
}

void UNightFlowSubsystem::HandlePostLoadMapWithWorld(UWorld* LoadedWorld)
{
	if (!LoadedWorld)
	{
		return;
	}

	const FString MapName = GetCleanMapName(LoadedWorld);
	if (UElapsedTimeCounter* Counter = LoadedWorld->GetSubsystem<UElapsedTimeCounter>())
	{
		Counter->SetEnabledForNight(ResolveNightNumberFromMap(MapName) > 0);
	}

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Map loaded: %s (Flow=%d PendingMode=%d PendingNight=%d)"), *MapName, (int32)FlowState, (int32)PendingStartMode, PendingNightNumber);

	if (MapName == TitleMapName.ToString())
	{
		ClearReturnToTitleTimer();
		ClearLoadingAdvanceTimer();
		
		const bool bReturnedToTitleWithPendingStart = (PendingStartMode != ENightStartMode::None);

		FlowState = ENightFlowState::Title;
		ActiveNightNumber = 0;
		ActiveDifficulty = EGameDifficulty::Normal;

		if (ActiveScenario)
		{
			ActiveScenario->ShutdownScenario();
			ActiveScenario = nullptr;
		}
		
		if (bReturnedToTitleWithPendingStart && LoadingAdvanceRecoveryCount < 1)
		{
			LoadingAdvanceRecoveryCount++;
			bFastAdvanceNextLoading = true;
			UE_LOG(LogTemp, Warning, TEXT("[NightFlow] Returned to TitleScreen while a night start is pending. Retrying travel to LoadingScreen..."));

			const TWeakObjectPtr<UWorld> WeakTitleWorld = LoadedWorld;
			const FName TargetLoadingMap = LoadingMapName;
			FTimerHandle Tmp;
			LoadedWorld->GetTimerManager().SetTimer(Tmp, [WeakTitleWorld, TargetLoadingMap]()
			{
				if (UWorld* W = WeakTitleWorld.Get())
				{
					UGameplayStatics::OpenLevel(W, TargetLoadingMap);
				}
			}, 0.1f, false);
		}
		return;
	}

	if (MapName == LoadingMapName.ToString())
	{
		ClearReturnToTitleTimer();

		FlowState = ENightFlowState::Loading;

		const float EffectiveDelaySeconds = bFastAdvanceNextLoading ? RecoveryLoadingToNightDelaySeconds : LoadingToNightDelaySeconds;
		bFastAdvanceNextLoading = false;

		if (PendingStartMode != ENightStartMode::None && EffectiveDelaySeconds >= 0.f)
		{

			ClearLoadingAdvanceTimer();
			LoadingAdvanceWorld = LoadedWorld;

			const TWeakObjectPtr<UWorld> WeakLoadingWorld = LoadedWorld;
			const bool bGoToStoryScene = ShouldEnterIntroStoryBeforeNight();
			const FName TargetMap = bGoToStoryScene ? StorySceneMapName : ResolveNightMapName(PendingNightNumber);
			const int32 TargetNightNumber = PendingNightNumber;
			const int32 TargetMode = (int32)PendingStartMode;

			if (TargetMap.IsNone())
			{
				UE_LOG(LogTemp, Error, TEXT("[NightFlow] No map registered for pending destination (Night %d Story=%s)"), PendingNightNumber, bGoToStoryScene ? TEXT("true") : TEXT("false"));
				return;
			}

			LoadedWorld->GetTimerManager().SetTimer(LoadingAdvanceTimer, [this, WeakLoadingWorld, TargetMap, TargetNightNumber, TargetMode, bGoToStoryScene]()
			{
				UWorld* W = WeakLoadingWorld.Get();
				if (!W)
				{
					UE_LOG(LogTemp, Warning, TEXT("[NightFlow] Loading advance fired but Loading world is gone."));
					return;
				}
				
				ClearReturnToTitleTimer();
				if (bGoToStoryScene)
				{
					const FString OpenOptions = FString::Printf(TEXT("game=/Script/poc.StorySceneGameMode"));
					UE_LOG(LogTemp, Log, TEXT("[NightFlow] Auto-advancing Loading -> StoryScene (Map=%s PendingNight=%d Mode=%d)"), *TargetMap.ToString(), TargetNightNumber, TargetMode);
					UGameplayStatics::OpenLevel(W, TargetMap, true, OpenOptions);
					return;
				}

				UE_LOG(LogTemp, Log, TEXT("[NightFlow] Auto-advancing Loading -> Night (Map=%s PendingNight=%d Mode=%d)"), *TargetMap.ToString(), TargetNightNumber, TargetMode);
				UGameplayStatics::OpenLevel(W, TargetMap);
			}, EffectiveDelaySeconds, false);
		}
		return;
	}

	if (MapName == StorySceneMapName.ToString())
	{
		ClearReturnToTitleTimer();
		ClearLoadingAdvanceTimer();
		FlowState = ENightFlowState::Story;
		UE_LOG(LogTemp, Log, TEXT("[NightFlow] Entered StoryScene map. PendingNight=%d Mode=%d"), PendingNightNumber, (int32)PendingStartMode);
		return;
	}

	const int32 LoadedNightNumber = ResolveNightNumberFromMap(MapName);
	if (LoadedNightNumber > 0)
	{
		// case a: queue from start
		if (PendingStartMode != ENightStartMode::None)
		{
			StartNightIfReady(LoadedWorld, PendingStartMode, PendingNightNumber, PendingDifficulty);

			// clear pending
			PendingStartMode = ENightStartMode::None;
			PendingNightNumber = 1;
			PendingDifficulty = EGameDifficulty::Normal;
			return;
		}

		// case b: reloading night from active session
		if (FlowState == ENightFlowState::InNight && ActiveNightNumber > 0)
		{
			StartNightIfReady(LoadedWorld, ENightStartMode::RestartNight, ActiveNightNumber, ActiveDifficulty);
			return;
		}

		// case c: editor stuff
		UE_LOG(LogTemp, Log, TEXT("[NightFlow] Direct-opened night map %s. Starting Night %d in Normal difficulty."), *MapName, LoadedNightNumber);
		StartNightIfReady(LoadedWorld, ENightStartMode::RestartNight, LoadedNightNumber, EGameDifficulty::Normal);
		return;
	}
}

FString UNightFlowSubsystem::GetCleanMapName(UWorld* World) const
{
	if (!World)
	{
		return FString();
	}

	FString Name = World->GetMapName();

	// PIE prefixes
	Name.RemoveFromStart(TEXT("UEDPIE_0_"));
	Name.RemoveFromStart(TEXT("UEDPIE_1_"));
	Name.RemoveFromStart(TEXT("UEDPIE_2_"));
	Name.RemoveFromStart(TEXT("UEDPIE_3_"));
	
	int32 SlashIndex = INDEX_NONE;
	if (Name.FindLastChar('/', SlashIndex))
	{
		Name = Name.Mid(SlashIndex + 1);
	}
	return Name;
}

void UNightFlowSubsystem::StartNightIfReady(UWorld* World, ENightStartMode StartMode, int32 NightNumber, EGameDifficulty Difficulty)
{
	if (!World)
	{
		return;
	}

	const int32 MaxNight = GetMaxImplementedNight();
	if (NightNumber < 1 || NightNumber > MaxNight)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightFlow] Requested Night %d but MaxImplementedNight=%d."), NightNumber, MaxNight);
		return;
	}

	if (StartMode == ENightStartMode::ContinueGame && CurrentSave && CurrentSave->NextNightToPlay > MaxNight)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightFlow] Continue requested but NextNightToPlay=%d and that night isn't implemented yet (Max=%d)."), CurrentSave->NextNightToPlay, MaxNight);
		return;
	}

	ActiveNightNumber = NightNumber;
	ActiveDifficulty = Difficulty;
	FlowState = ENightFlowState::InNight;
	
	TryAttachToPlayerAndStartScenario(World);

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Starting Night %d (Mode=%d Difficulty=%d)"), NightNumber, (int32)StartMode, (int32)Difficulty);
}

void UNightFlowSubsystem::TryAttachToPlayerAndStartScenario(UWorld* World)
{
	if (!World)
	{
		return;
	}

	PlayerPollWorld = World;
	World->GetTimerManager().ClearTimer(PlayerPollTimer);
	if (ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		if (UElapsedTimeCounter* Counter = World->GetSubsystem<UElapsedTimeCounter>())
		{
			StartScenarioForNight(World, Player, Counter);
			return;
		}
	}
	World->GetTimerManager().SetTimer(PlayerPollTimer, [this]()
	{
		UWorld* W = PlayerPollWorld.Get();
		if (!W)
		{
			return;
		}

		ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(W, 0));
		UElapsedTimeCounter* Counter = W->GetSubsystem<UElapsedTimeCounter>();
		if (Player && Counter)
		{
			W->GetTimerManager().ClearTimer(PlayerPollTimer);
			StartScenarioForNight(W, Player, Counter);
		}
	}, 0.1f, true);
}

void UNightFlowSubsystem::StartScenarioForNight(UWorld* World, ABryceCharacter* Player, UElapsedTimeCounter* Counter)
{
	if (!World || !Player || !Counter)
	{
		return;
	}
	
	Counter->SetEnabledForNight(true);
	Counter->ResetCounter(true);

	UnbindNightCompletion(Counter);
	BindNightCompletion(World, Counter);
	ApplySaveToRuntime(World, Player);
	// request the tutorial BEFORE notifying the player so OnNightStarted can start it
	if (bStartWithTutorial)
	{
		Player->bTutorialRequested = true;
		bStartWithTutorial = false;
	}

	Player->OnNightStarted(ActiveNightNumber);

	// only show the night start banner if we are not in the tutorial sequence.
	if (!Player->IsTutorialActive())
	{
		Player->ShowDialogue(FText::FromString(FString::Printf(TEXT("Night %d - 12:00 AM"), ActiveNightNumber)), 2.0f, FLinearColor::White);
	}

	
	if (ActiveScenario)
	{
		ActiveScenario->ShutdownScenario();
		ActiveScenario = nullptr;
	}

	TSubclassOf<UNightScenarioBase> ScenarioClass = ResolveScenarioClass(ActiveNightNumber);
	if (!ScenarioClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[NightFlow] No scenario class for Night %d. Did you forget to register it in ImplementedNights?"), ActiveNightNumber);
		return;
	}

	ActiveScenario = NewObject<UNightScenarioBase>(this, ScenarioClass);
	if (!ActiveScenario)
	{
		UE_LOG(LogTemp, Error, TEXT("[NightFlow] Failed to instantiate scenario for Night %d"), ActiveNightNumber);
		return;
	}

	ActiveScenario->InitializeScenario(World, Player, Counter, ActiveNightNumber);
	ActiveScenario->StartScenario();

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Scenario started for Night %d (%s)"), ActiveNightNumber, *GetNameSafe(ScenarioClass.Get()));
}

void UNightFlowSubsystem::BindNightCompletion(UWorld* World, UElapsedTimeCounter* Counter)
{
	if (!World || !Counter)
	{
		return;
	}

	Counter->OnNightCompleted.AddUObject(this, &UNightFlowSubsystem::HandleNightCompleted);
}

void UNightFlowSubsystem::UnbindNightCompletion(UElapsedTimeCounter* Counter)
{
	if (Counter)
	{
		Counter->OnNightCompleted.RemoveAll(this);
	}
}

void UNightFlowSubsystem::HandleNightCompleted()
{
	UWorld* World = GetWorld();
	if (!World || FlowState != ENightFlowState::InNight || ActiveNightNumber <= 0)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Night failed because the timer expired: %d"), ActiveNightNumber);

	if (ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		Player->TriggerGameOverForReason(EGameOverReason::TimeRanOut);
	}
}

void UNightFlowSubsystem::SaveRuntimeProgressCheckpoint(ABryceCharacter* Player)
{
	LoadOrCreateSave();
	if (!CurrentSave)
	{
		return;
	}

	ABryceCharacter* RuntimePlayer = Player;
	if (!RuntimePlayer)
	{
		if (UWorld* World = GetWorld())
		{
			RuntimePlayer = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
		}
	}

	if (RuntimePlayer)
	{
		CaptureRuntimeToSave(RuntimePlayer, false);
		WriteSaveToDisk();
	}
}

void UNightFlowSubsystem::CompleteActiveNightFromObjective()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// only allow once
	if (FlowState != ENightFlowState::InNight || ActiveNightNumber <= 0)
	{
		return;
	}

	// prevent the regular 6:00 AM completion callback from also firing
	if (UElapsedTimeCounter* Counter = World->GetSubsystem<UElapsedTimeCounter>())
	{
		UnbindNightCompletion(Counter);
		Counter->SetEnabledForNight(false);
	}

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Objective completed night early: %d"), ActiveNightNumber);
	CompleteAndAdvanceActiveNight(2.0f);
}

void UNightFlowSubsystem::ClearReturnToTitleTimer()
{
	if (UWorld* W = ReturnToTitleWorld.Get())
	{
		W->GetTimerManager().ClearTimer(ReturnToTitleTimer);
	}
	ReturnToTitleWorld.Reset();
}

void UNightFlowSubsystem::ClearLoadingAdvanceTimer()
{
	if (UWorld* W = LoadingAdvanceWorld.Get())
	{
		W->GetTimerManager().ClearTimer(LoadingAdvanceTimer);
	}
	LoadingAdvanceWorld.Reset();
}

void UNightFlowSubsystem::DeleteSaveOnDisk()
{
	UGameplayStatics::DeleteGameInSlot(SaveSlot, SaveUserIndex);
	CurrentSave = nullptr;
}

void UNightFlowSubsystem::LoadOrCreateSave()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlot, SaveUserIndex))
	{
		if (USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(SaveSlot, SaveUserIndex))
		{
			CurrentSave = Cast<UPocSaveGame>(Loaded);
		}
	}

	if (!CurrentSave)
	{
		CurrentSave = Cast<UPocSaveGame>(UGameplayStatics::CreateSaveGameObject(UPocSaveGame::StaticClass()));
		WriteSaveToDisk();
	}


	if (CurrentSave)
	{
		if (!CurrentSave->bSumBatteryRewardGranted && CurrentSave->bBatteryRewardGranted)
		{
			CurrentSave->bSumBatteryRewardGranted = true;
		}

		if (!CurrentSave->NightComputerSaveDataByNight.Contains(1)
			&& (CurrentSave->PuzzleProgress != 1 || CurrentSave->Night1PuzzleBinaryCodes.Num() > 0))
		{
			FNightComputerSaveData MigratedNight1;
			MigratedNight1.PuzzleProgress = CurrentSave->PuzzleProgress;
			MigratedNight1.PuzzleBinaryCodes = CurrentSave->Night1PuzzleBinaryCodes;
			CurrentSave->NightComputerSaveDataByNight.Add(1, MigratedNight1);
		}

		if (CurrentSave->bNight1Completed && CurrentSave->NextNightToPlay < 2)
		{
			CurrentSave->NextNightToPlay = 2;
		}

		CurrentSave->NextNightToPlay = FMath::Max(1, CurrentSave->NextNightToPlay);

	}
}

void UNightFlowSubsystem::WriteSaveToDisk()
{
	if (!CurrentSave)
	{
		return;
	}

	UGameplayStatics::SaveGameToSlot(CurrentSave, SaveSlot, SaveUserIndex);
}

void UNightFlowSubsystem::ApplySaveToRuntime(UWorld* World, ABryceCharacter* Player)
{
	if (!World || !Player || !CurrentSave)
	{
		return;
	}

	if (UInventoryComponent* Inventory = Player->GetInventoryComponent())
	{
		if (CurrentSave->bHasPersistentInventorySnapshot)
		{
			Inventory->SetItems(CurrentSave->InventoryItems);
		}
		else
		{
			Inventory->ClearAll();
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Prog = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			ResetRuntimePuzzleStateForNight(CurrentSave, ActiveNightNumber, Prog);
		}
	}

	CurrentSave->NightComputerSaveDataByNight.FindOrAdd(ActiveNightNumber) = FNightComputerSaveData();
	if (ActiveNightNumber == 1)
	{
		CurrentSave->PuzzleProgress = 1;
		CurrentSave->Night1PuzzleBinaryCodes.Empty();
	}
	WriteSaveToDisk();

	if (ActiveNightNumber == 1)
	{
		EnsureNightOneStarterFlashlight(Player);
	}
}

void UNightFlowSubsystem::CaptureRuntimeToSave(ABryceCharacter* Player, bool bCapturePersistentCarryoverState)
{
	if (!CurrentSave || !Player)
	{
		return;
	}

	if (!bCapturePersistentCarryoverState)
	{
		return;
	}

	if (UInventoryComponent* Inventory = Player->GetInventoryComponent())
	{
		CurrentSave->InventoryItems = Inventory->GetItems();
		CurrentSave->bHasPersistentInventorySnapshot = true;
	}
	else
	{
		CurrentSave->InventoryItems.Empty();
		CurrentSave->bHasPersistentInventorySnapshot = false;
	}
}

void UNightFlowSubsystem::MarkNightCompletedInSave(int32 NightNumber)
{
	if (!CurrentSave)
	{
		return;
	}

	switch (NightNumber)
	{
	case 1:
		CurrentSave->bNight1Completed = true;
		break;
	default:
		break;
	}

	CurrentSave->NextNightToPlay = FMath::Max(CurrentSave->NextNightToPlay, NightNumber + 1);
}

void UNightFlowSubsystem::CompleteAndAdvanceActiveNight(float DelayBeforeTravelSeconds)
{
	UWorld* World = GetWorld();
	if (!World || FlowState != ENightFlowState::InNight || ActiveNightNumber <= 0)
	{
		return;
	}

	const int32 CompletedNightNumber = ActiveNightNumber;
	const int32 NextNightNumber = CompletedNightNumber + 1;
	const bool bHasNextImplementedNight = (ResolveScenarioClass(NextNightNumber) != nullptr) && !ResolveNightMapName(NextNightNumber).IsNone();

	UE_LOG(LogTemp, Log, TEXT("[NightFlow] Night completed successfully: %d"), CompletedNightNumber);

	if (CurrentSave)
	{
		if (ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			CaptureRuntimeToSave(Player, true);
		}

		MarkNightCompletedInSave(CompletedNightNumber);
		if (bHasNextImplementedNight)
		{
			CurrentSave->NightComputerSaveDataByNight.Remove(NextNightNumber);
			CurrentSave->NightComputerSaveDataByNight.Add(NextNightNumber, FNightComputerSaveData());
		}
		WriteSaveToDisk();
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Prog = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			const bool bKeepBatteryReward = Prog->bSumBatteryRewardGranted;
			const bool bKeepTutorialReward = Prog->bTutorialCircuitRewardGranted;
			const bool bKeepNight2BoardsReward = Prog->bNight2WoodenBoardsRewardGranted;
			const bool bKeepNight3RiceReward = Prog->bNight3RiceBowlRewardGranted;
			Prog->ResetPuzzleProgressOnly();
			Prog->bSumBatteryRewardGranted = bKeepBatteryReward;
			Prog->bTutorialCircuitRewardGranted = bKeepTutorialReward;
			Prog->bNight2WoodenBoardsRewardGranted = bKeepNight2BoardsReward;
			Prog->bNight3RiceBowlRewardGranted = bKeepNight3RiceReward;
		}
	}

	if (ActiveScenario)
	{
		ActiveScenario->ShutdownScenario();
		ActiveScenario = nullptr;
	}

	FlowState = ENightFlowState::Transition;

	if (ABryceCharacter* Player = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		Player->ShowDialogue(FText::FromString(FString::Printf(TEXT("Night %d complete!"), CompletedNightNumber)), 2.0f, FLinearColor::Green);
	}

	ClearReturnToTitleTimer();
	ReturnToTitleWorld = World;
	World->GetTimerManager().ClearTimer(ReturnToTitleTimer);
	const TWeakObjectPtr<UWorld> WeakReturnWorld = World;

	if (bHasNextImplementedNight)
	{
		PendingStartMode = ENightStartMode::ContinueGame;
		PendingNightNumber = NextNightNumber;
		PendingDifficulty = ActiveDifficulty;
		bPendingIntroStory = false;
		LoadingAdvanceRecoveryCount = 0;
		bFastAdvanceNextLoading = false;

		World->GetTimerManager().SetTimer(ReturnToTitleTimer, [this, WeakReturnWorld]()
		{
			if (UWorld* W = WeakReturnWorld.Get())
			{
				UE_LOG(LogTemp, Log, TEXT("[NightFlow] Advancing to next night via LoadingScreen..."));
				UGameplayStatics::OpenLevel(W, LoadingMapName);
			}
		}, FMath::Max(0.f, DelayBeforeTravelSeconds), false);
		return;
	}

	PendingStartMode = ENightStartMode::None;
	PendingNightNumber = 1;
	PendingDifficulty = EGameDifficulty::Normal;
	bPendingIntroStory = false;

	World->GetTimerManager().SetTimer(ReturnToTitleTimer, [this, WeakReturnWorld]()
	{
		if (UWorld* W = WeakReturnWorld.Get())
		{
			UE_LOG(LogTemp, Log, TEXT("[NightFlow] Returning to TitleScreen after final implemented night..."));
			UGameplayStatics::OpenLevel(W, TitleMapName);
		}
	}, FMath::Max(0.f, DelayBeforeTravelSeconds), false);
}

bool UNightFlowSubsystem::ShouldEnterIntroStoryBeforeNight() const
{
	return bPendingIntroStory
		&& !bStartWithTutorial
		&& PendingStartMode == ENightStartMode::NewGame
		&& PendingNightNumber == 1
		&& !StorySceneMapName.IsNone();
}

FName UNightFlowSubsystem::ResolveNightMapName(int32 NightNumber) const
{
	for (const FNightScenarioEntry& Entry : ImplementedNights)
	{
		if (Entry.NightNumber == NightNumber)
		{
			if (NightNumber == 3)
			{
				const FName PreferredNight3Map = TEXT("Night3");
				const FName LegacyNight3Map = TEXT("Night3Map");
				if (DoesNightMapPackageExist(PreferredNight3Map))
				{
					return PreferredNight3Map;
				}
				if (DoesNightMapPackageExist(LegacyNight3Map))
				{
					return LegacyNight3Map;
				}
			}

			if (!Entry.MapName.IsNone())
			{
				return Entry.MapName;
			}
			if (NightNumber == 1)
			{
				return NightMapName;
			}
		}
	}

	if (NightNumber == 1)
	{
		return NightMapName;
	}

	return NAME_None;
}

int32 UNightFlowSubsystem::ResolveNightNumberFromMap(const FString& MapName) const
{
	for (const FNightScenarioEntry& Entry : ImplementedNights)
	{
		const FName EntryMapName = !Entry.MapName.IsNone() ? Entry.MapName : (Entry.NightNumber == 1 ? NightMapName : NAME_None);
		if (!EntryMapName.IsNone() && MapName == EntryMapName.ToString())
		{
			return Entry.NightNumber;
		}
		if (Entry.NightNumber == 3 && (MapName == TEXT("Night3") || MapName == TEXT("Night3Map")))
		{
			return 3;
		}
	}
	return 0;
}

void UNightFlowSubsystem::EnsureDefaultNightEntries()
{
	if (ImplementedNights.Num() == 0)
	{
		FNightScenarioEntry Night1Entry;
		Night1Entry.NightNumber = 1;
		Night1Entry.ScenarioClass = UNight1Scenario::StaticClass();
		Night1Entry.MapName = NightMapName;
		ImplementedNights.Add(Night1Entry);

		FNightScenarioEntry Night2Entry;
		Night2Entry.NightNumber = 2;
		Night2Entry.ScenarioClass = UNight2Scenario::StaticClass();
		Night2Entry.MapName = TEXT("Night2Map");
		ImplementedNights.Add(Night2Entry);

		FNightScenarioEntry Night3Entry;
		Night3Entry.NightNumber = 3;
		Night3Entry.ScenarioClass = UNight3Scenario::StaticClass();
		Night3Entry.MapName = TEXT("Night3");
		ImplementedNights.Add(Night3Entry);
		return;
	}

	for (FNightScenarioEntry& Entry : ImplementedNights)
	{
		if (Entry.NightNumber == 1 && !Entry.ScenarioClass)
		{
			Entry.ScenarioClass = UNight1Scenario::StaticClass();
		}
		if (Entry.NightNumber == 1 && Entry.MapName.IsNone())
		{
			Entry.MapName = NightMapName;
		}
		if (Entry.NightNumber == 2 && !Entry.ScenarioClass)
		{
			Entry.ScenarioClass = UNight2Scenario::StaticClass();
		}
		if (Entry.NightNumber == 2 && Entry.MapName.IsNone())
		{
			Entry.MapName = TEXT("Night2Map");
		}
		if (Entry.NightNumber == 3 && !Entry.ScenarioClass)
		{
			Entry.ScenarioClass = UNight3Scenario::StaticClass();
		}
		if (Entry.NightNumber == 3 && Entry.MapName.IsNone())
		{
			Entry.MapName = TEXT("Night3");
		}
	}
}

TSubclassOf<UNightScenarioBase> UNightFlowSubsystem::ResolveScenarioClass(int32 NightNumber) const
{
	for (const FNightScenarioEntry& Entry : ImplementedNights)
	{
		if (Entry.NightNumber == NightNumber && Entry.ScenarioClass)
		{
			return Entry.ScenarioClass;
		}
	}
	return nullptr;
}
