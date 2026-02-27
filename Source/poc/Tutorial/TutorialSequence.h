#pragma once

#include "CoreMinimal.h"
#include "TutorialSequence.generated.h"

class ABryceCharacter;
class ARadarEnemy;

UCLASS()
class POC_API UTutorialSequence : public UObject
{
	GENERATED_BODY()

public:
	void Init(ABryceCharacter* InOwner);

	void ForceStart();
	void HandleWASDPressed();
	void HandleClickToMove();
	void HandleInventoryOpened();
	void HandleInventoryClosed();
	void HandlePuzzleAnswerValidated(bool bCorrect);
	void HandleInventoryChanged();
	void HandleItemCombined();

	bool IsActive() const { return bTutorialActive; }
	bool IsClickToMoveLocked() const { return bClickToMoveLockedByTutorial; }
	bool IsFullyLocked() const { return bFullyLockedByTutorial; }
	bool IsComputerLocked() const { return bComputerLockedByTutorial; }
	bool HasCompleted() const { return bTutorialCompleted; }

	void PauseGameSystems();
	void ResumeGameSystems();
	void HideGameNotification();

	virtual void BeginDestroy() override;

private:
	void StartSequence();
	void StartStepWASDPrompt();
	void StartStepUnlockClickMove();
	void StartStepInventoryPrompt();
	void StartBinaryEncounter();
	void ShowRadarEnemyDialogue();
	// void ShowCrypticMessagePrompt();
	void ShowSanityWarning();
	// void ShowBinaryTryItPrompt();
	// void ShowBinaryFigureItOut();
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
	void SpawnTutorialRadarEnemy();

	UPROPERTY()
	ABryceCharacter* Owner = nullptr;

	bool bClickToMoveLockedByTutorial = false;
	bool bFullyLockedByTutorial = false;
	bool bComputerLockedByTutorial = false;
	bool bTutorialActive = false;
	bool bTutorialCompleted = false;
	bool bWaitingForWASD = false;
	bool bWaitingForClickToMove = false;
	bool bWaitingForInventoryOpen = false;
	bool bWaitingForInventoryClose = false;
	bool bWaitingForItemCombine = false;
	bool bWaitingForFirstComputerPuzzle = false;
	bool bWaitingForCabledDriveCraft = false;
	bool bServerRackPlaceholderActive = false;
	bool bBedPlaceholderActive = false;

	UPROPERTY()
	ARadarEnemy* TutorialRadarEnemy = nullptr;

	float TutorialEnemySpawnDistance = 300.f;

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
