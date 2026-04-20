#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NightFlowSubsystem.generated.h"

class ABryceCharacter;
class UElapsedTimeCounter;
class UNightScenarioBase;
class UPocSaveGame;
class AInteractableZone;

UENUM(BlueprintType)
enum class EGameDifficulty : uint8
{
	Easy,
	Normal,
	Hard
};

UENUM(BlueprintType)
enum class ENightFlowState : uint8
{
	Title,
	Loading,
	Story,
	InNight,
	Transition
};

UENUM()
enum class ENightStartMode : uint8
{
	None,
	NewGame,
	ContinueGame,
	RestartNight
};

USTRUCT(BlueprintType)
struct FNightScenarioEntry
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	int32 NightNumber = 1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	TSubclassOf<UNightScenarioBase> ScenarioClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	FName MapName = NAME_None;
};

/**
 * Global game-flow + night state machine. Persists across map loads.
 *
 * Responsibilities:
 *  - TitleScreen: new game resets save; difficulty selects queue a night start.
 *  - LoadingScreen: sits while delay happens.
 *  - Night map: starts the night clock, spins up the active night scenario.
 *  - Night completion: saves progress and advances to the next implemented night.
 */
UCLASS()
class POC_API UNightFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// UGameInstanceSubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void BeginNewGameFlow();
	void BeginContinueFlow();
	void QueueStartNightFromTitle(int32 NightNumber, EGameDifficulty Difficulty);
	void ContinueFromStoryScene();

	/**
	 * Force-return to the title screen from anywhere (tutorial, pause menu, etc.).
	 * This is a "hard" abort: it clears pending starts and cancels flow timers.
	 */
	void AbortToTitle(UWorld* World);

	ENightFlowState GetFlowState() const { return FlowState; }
	int32 GetActiveNightNumber() const { return ActiveNightNumber; }
	
	EGameDifficulty GetActiveDifficulty() const { return ActiveDifficulty; }

	bool bStartWithTutorial = false;
	
	UPocSaveGame* GetSave() const { return CurrentSave; }
	bool HasSaveOnDisk() const;
	
	UFUNCTION(BlueprintCallable, Category="Flow")
	bool CanContinueGame() const;

	UFUNCTION(BlueprintCallable, Category="Flow")
	int32 GetSavedNextNightToPlay() const;

	UFUNCTION(BlueprintCallable, Category="Flow")
	int32 GetMaxImplementedNight() const;
	
	UFUNCTION(BlueprintCallable, Category="Flow")
	void CompleteActiveNightFromObjective();

	UFUNCTION(BlueprintCallable, Category="Flow")
	bool BeginEndingCutsceneFlow(FName EndingMapName);

	void SaveRuntimeProgressCheckpoint(ABryceCharacter* Player = nullptr);

	bool HasBlockingEnemyThreat() const;
	bool IsStalkerThreatActiveAtZone(const AInteractableZone* Zone) const;
	bool IsStalkerWarningAtZone(const AInteractableZone* Zone) const;
	bool TryBarricadeActiveStalkerAtZone(AInteractableZone* Zone, ABryceCharacter* Player);
	bool DevTriggerRiceSpillEvent();

private:
	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	FName TitleMapName = "TitleScreen";

	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	FName NightMapName = "MainMap"; // legacy Night 1 fallback

	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	FName LoadingMapName = "LoadingScreen";

	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	FName StorySceneMapName = "StoryScene";
	
	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	float LoadingToNightDelaySeconds = 2.9f;
	UPROPERTY(EditDefaultsOnly, Category="Flow|Maps")
	float RecoveryLoadingToNightDelaySeconds = 0.1f;
	UPROPERTY(EditDefaultsOnly, Category="Flow|Nights")
	TArray<FNightScenarioEntry> ImplementedNights;
	ENightFlowState FlowState = ENightFlowState::Title;
	ENightStartMode PendingStartMode = ENightStartMode::None;
	EGameDifficulty PendingDifficulty = EGameDifficulty::Normal;
	int32 PendingNightNumber = 1;
	bool bPendingIntroStory = false;
	int32 ActiveNightNumber = 0;
	EGameDifficulty ActiveDifficulty = EGameDifficulty::Normal;

	UPROPERTY()
	TObjectPtr<UNightScenarioBase> ActiveScenario;

	UPROPERTY()
	TObjectPtr<UPocSaveGame> CurrentSave;

	FDelegateHandle PostLoadMapHandle;
	
	void HandlePostLoadMapWithWorld(UWorld* LoadedWorld);
	FString GetCleanMapName(UWorld* World) const;
	
	void StartNightIfReady(UWorld* World, ENightStartMode StartMode, int32 NightNumber, EGameDifficulty Difficulty);
	void TryAttachToPlayerAndStartScenario(UWorld* World);
	void StartScenarioForNight(UWorld* World, ABryceCharacter* Player, UElapsedTimeCounter* Counter);

	FTimerHandle PlayerPollTimer;
	TWeakObjectPtr<UWorld> PlayerPollWorld;
	
	FTimerHandle LoadingAdvanceTimer;
	TWeakObjectPtr<UWorld> LoadingAdvanceWorld;
	int32 LoadingAdvanceRecoveryCount = 0;
	bool bFastAdvanceNextLoading = false;
	
	TWeakObjectPtr<UWorld> ReturnToTitleWorld;

	// Night completion
	void BindNightCompletion(UWorld* World, UElapsedTimeCounter* Counter);
	void UnbindNightCompletion(UElapsedTimeCounter* Counter);
	void HandleNightCompleted();
	FTimerHandle ReturnToTitleTimer;
	void ClearReturnToTitleTimer();
	void ClearLoadingAdvanceTimer();

	// Saving
	static const FString SaveSlot;
	static const int32 SaveUserIndex = 0;
	void DeleteSaveOnDisk();
	void LoadOrCreateSave();
	void WriteSaveToDisk();
	void ApplySaveToRuntime(UWorld* World, ABryceCharacter* Player);
	void CaptureRuntimeToSave(ABryceCharacter* Player, bool bCapturePersistentCarryoverState);
	void MarkNightCompletedInSave(int32 NightNumber);
	void CompleteAndAdvanceActiveNight(float DelayBeforeTravelSeconds);
	bool ShouldEnterIntroStoryBeforeNight() const;
	FName ResolveNightMapName(int32 NightNumber) const;
	int32 ResolveNightNumberFromMap(const FString& MapName) const;

	// Scenario helpers
	void EnsureDefaultNightEntries();
	TSubclassOf<UNightScenarioBase> ResolveScenarioClass(int32 NightNumber) const;
};
