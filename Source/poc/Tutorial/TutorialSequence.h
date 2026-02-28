#pragma once

#include "CoreMinimal.h"
#include "TutorialSequence.generated.h"

class ABryceCharacter;
class ARadarEnemy;

UENUM()
enum class ETutorialStep : uint8
{
	Inactive = 0,
	Starting,
	WaitingForWASD,
	WaitingForClickToMove,
	WaitingForInventoryOpen,
	WaitingForItemCombine,
	WaitingForInventoryClose,
	TransitionToBinary,
	BinaryEncounterIntro,
	BinaryEncounterDialogue,
	BinaryEncounterSanityWarning,
	WaitingForComputerPuzzle,
	WaitingForCabledDriveCraft,
	ServerRackPlaceholder,
	PostServerDialogue,
	BedRestPrompt,
	BedRestPlaceholder,
	BedRecoveryTip,
	Night1Notification,
	Completed
};

UCLASS()
class POC_API UTutorialSequence : public UObject
{
	GENERATED_BODY()

public:
	void Init(ABryceCharacter* InOwner);

	void ForceStart();

	bool IsActive() const;
	bool IsClickToMoveLocked() const;
	bool IsFullyLocked() const;
	bool IsComputerLocked() const;
	bool HasCompleted() const;

	ETutorialStep GetCurrentStep() const { return CurrentStep; }

	void PauseGameSystems();
	void ResumeGameSystems();
	void HideGameNotification();

	virtual void BeginDestroy() override;

private:
	void HandleWASDPressed();
	void HandleClickToMove();
	void HandleInventoryOpened();
	void HandleInventoryClosed();
	void HandleComputerUIOpened();
	void HandlePuzzleAnswerValidated(bool bCorrect);
	void HandleInventoryChanged();

	void StartSequence();
	void StartStepWASDPrompt();
	void StartStepUnlockClickMove();
	void StartStepInventoryPrompt();
	void StartBinaryEncounter();
	void ShowRadarEnemyDialogue();
	void ShowSanityWarning();
	void EndBinaryEncounterAndPromptComputer();
	void BeginServerRackPlaceholder();
	void CompleteServerRackPlaceholder();
	void ShowPostServerBinaryDialogue();
	void BeginBedRestPrompt();
	void BeginBedRestPlaceholder();
	void CompleteBedRestPlaceholder();
	void ShowBedRecoveryTip();
	void ShowNight1Notification();
	void UnlockAfterEndSequence();

	void ShowTutorialPrompt(const FText& Text, float DisplayDuration = 5.f) const;
	FVector ResolveTutorialEnemySpawnLocation() const;
	void FaceOwnerTowardTutorialEnemy() const;
	void SpawnTutorialRadarEnemy(bool bUseBinaryEncounterLocation = false);

	UPROPERTY()
	ABryceCharacter* Owner = nullptr;

	ETutorialStep CurrentStep = ETutorialStep::Inactive;

	UPROPERTY()
	ARadarEnemy* TutorialRadarEnemy = nullptr;

	float TutorialEnemySpawnDistance = 300.f;

	FVector TutorialBinaryEncounterEnemySpawnLocation = FVector(520.f, -50.f, 55.f);

	FName CircuitItemId = TEXT("circuit");
	FName PlasticItemId = TEXT("plastic");
	FName HardDriveItemId = TEXT("hard_drive");
	FName CableItemId = TEXT("cable");
	FName CabledHardDriveItemId = TEXT("cabled_hard_drive");
	FText CircuitDisplayName = FText::FromString(TEXT("Circuit"));
	FText PlasticDisplayName = FText::FromString(TEXT("Plastic"));
	FText HardDriveDisplayName = FText::FromString(TEXT("Hard-drive"));
	FText CabledHardDriveDisplayName = FText::FromString(TEXT("Cabled hard-drive"));
	FTimerHandle StepTimerHandle;
};
