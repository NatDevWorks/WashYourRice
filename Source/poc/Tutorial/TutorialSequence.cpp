#include "TutorialSequence.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/InventoryComponent.h"
#include "poc/RadarEnemy.h"
#include "poc/Notification/GameNotificationWidget.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UTutorialSequence::Init(ABryceCharacter* InOwner)
{
	Owner = InOwner;
}

void UTutorialSequence::ForceStart()
{
	StartSequence();
}

void UTutorialSequence::PauseGameSystems()
{
	if (!Owner) return;

	if (UElapsedTimeCounter* Counter = Owner->TimeCounter())
	{
		Counter->PauseCounter();
	}
}

void UTutorialSequence::ResumeGameSystems()
{
	if (!Owner) return;

	if (UElapsedTimeCounter* Counter = Owner->TimeCounter())
	{
		Counter->ResumeCounter();
	}
}

void UTutorialSequence::HideGameNotification()
{
	if (!Owner) return;
	if (UGameNotificationWidget* Notif = Owner->GetGameNotificationWidget())
	{
		Notif->Hide();
	}
}

void UTutorialSequence::StartSequence()
{
	bTutorialActive = true;
	bTutorialCompleted = false;
	bClickToMoveLockedByTutorial = true;
	bComputerLockedByTutorial = true;
	bFullyLockedByTutorial = true;
	bWaitingForWASD = false;
	bWaitingForClickToMove = false;
	bWaitingForInventoryOpen = false;
	bWaitingForInventoryClose = false;
	bWaitingForItemCombine = false;
	bWaitingForFirstComputerPuzzle = false;
	bWaitingForCabledDriveCraft = false;
	bServerRackPlaceholderActive = false;
	bBedPlaceholderActive = false;

	if (Owner)
	{
		Owner->HideSanityBar();
		PauseGameSystems();
	}

	if (Owner)
	{
		UInventoryComponent* Inventory = Owner->GetInventoryComponent();
		if (Inventory)
		{
			Inventory->RegisterDisplayName(CircuitItemId, CircuitDisplayName);
			Inventory->RegisterDisplayName(PlasticItemId, PlasticDisplayName);
			Inventory->RegisterDisplayName(HardDriveItemId, HardDriveDisplayName);
			Inventory->RegisterDisplayName(CabledHardDriveItemId, CabledHardDriveDisplayName);
			Inventory->RegisterRecipe(CircuitItemId, PlasticItemId, HardDriveItemId);
			Inventory->RegisterRecipe(HardDriveItemId, CableItemId, CabledHardDriveItemId);

			if (!Inventory->Has(CircuitItemId, 1))
			{
				Inventory->Add(CircuitItemId, 1);
			}
			if (!Inventory->Has(PlasticItemId, 1))
			{
				Inventory->Add(PlasticItemId, 1);
			}
		}
	}

	if (Owner)
	{
		Owner->ShowGameNotificationCentered(FText::FromString(TEXT("Tutorial")));
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::StartStepWASDPrompt,
			1.f,
			false
		);
	}
}

void UTutorialSequence::StartStepWASDPrompt()
{
	bFullyLockedByTutorial = false;
	bWaitingForWASD = true;

	if (Owner)
	{
		Owner->ShowGameNotification(FText::FromString(TEXT("To look around use wasd")));
	}
}

void UTutorialSequence::HandleWASDPressed()
{
	if (!bTutorialActive || !bWaitingForWASD) return;

	bWaitingForWASD = false;
	HideGameNotification();
	StartStepUnlockClickMove();
}

void UTutorialSequence::StartStepUnlockClickMove()
{
	bClickToMoveLockedByTutorial = false;
	bWaitingForClickToMove = true;

	if (Owner)
	{
		Owner->ShowGameNotification(FText::FromString(TEXT("To move, use your mouse to click a movement box.")));
	}
}

void UTutorialSequence::HandleClickToMove()
{
	if (!bTutorialActive || !bWaitingForClickToMove) return;

	bWaitingForClickToMove = false;
	HideGameNotification();
	StartStepInventoryPrompt();
}

void UTutorialSequence::StartStepInventoryPrompt()
{
	if (Owner)
	{
		Owner->ShowGameNotification(FText::FromString(
			TEXT("To use your inventory press I.")
		));
	}

	bWaitingForInventoryOpen = true;
}

void UTutorialSequence::HandleInventoryOpened()
{
	if (!bTutorialActive || !bWaitingForInventoryOpen)
	{
		return;
	}

	bWaitingForInventoryOpen = false;
	bWaitingForItemCombine = true;

	HideGameNotification();

	if (Owner)
	{
		Owner->ShowGameNotification(FText::FromString(
			TEXT("You can combine items to make new items, combine the plastic and the circuit. (1 circuit + 1 plastic = 1 hard-drive)")
		));
	}
}

void UTutorialSequence::HandleItemCombined()
{
	if (!bTutorialActive || !bWaitingForItemCombine)
	{
		return;
	}

	bWaitingForItemCombine = false;
	bWaitingForInventoryClose = true;

	HideGameNotification();
}

void UTutorialSequence::HandleInventoryClosed()
{
	if (!bTutorialActive || !bWaitingForInventoryClose)
	{
		return;
	}

	bWaitingForInventoryClose = false;
	if (Owner)
	{
		Owner->ShowDialogue(FText::FromString(TEXT("Everything seems normal, but I feel weird.")), 5.f, FLinearColor::White);
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::StartBinaryEncounter,
			5.5f,
			false
		);
	}
}

void UTutorialSequence::StartBinaryEncounter()
{
	if (!Owner) return;

	Owner->DimWorldLights(0.05f);
	bClickToMoveLockedByTutorial = true;
	bFullyLockedByTutorial = true;

	// Spawn enemy in front of current view (no 180° turn — we lock facing toward the enemy so we don't end up facing the wall)
	UWorld* World = Owner->GetWorld();
	if (!World) return;

	TSubclassOf<ARadarEnemy> EnemyClass = Owner->GetRadarEnemyNight1Class();
	if (EnemyClass)
	{
		FVector Forward = FRotationMatrix(Owner->GetControlRotation()).GetUnitAxis(EAxis::X);
		Forward.Z = 0.f;
		Forward.Normalize();
		FVector SpawnLoc = Owner->GetActorLocation() + Forward * TutorialEnemySpawnDistance;
		SpawnLoc.Z = Owner->GetActorLocation().Z;

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		TutorialRadarEnemy = World->SpawnActor<ARadarEnemy>(EnemyClass, SpawnLoc, FRotator::ZeroRotator, SpawnParams);
		if (TutorialRadarEnemy)
		{
			TutorialRadarEnemy->bCanBeClearedByFlashlight = false;
			TutorialRadarEnemy->FacePlayerNow();

			// Lock player to face the radar enemy so we don't accidentally face the wall (e.g. if he was already facing room center)
			FVector ToEnemy = TutorialRadarEnemy->GetActorLocation() - Owner->GetActorLocation();
			ToEnemy.Z = 0.f;
			if (!ToEnemy.IsNearlyZero())
			{
				Owner->SetFacingYaw(ToEnemy.Rotation().Yaw);
			}
		}
	}

	World->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::ShowRadarEnemyDialogue,
		1.25f,
		false
	);
}

void UTutorialSequence::ShowRadarEnemyDialogue()
{
	if (Owner)
	{
		Owner->ShowDialogue(
			FText::FromString(TEXT("Our algorithm has selected you to complete our tests. You have until nightfall to decode this message.")),
			8.5f,
			FLinearColor::Red
		);
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::ShowCrypticMessagePrompt,
			9.0f,
			false
		);
	}
}

void UTutorialSequence::ShowCrypticMessagePrompt()
{
	if (Owner)
	{
		Owner->ShowGameNotification(FText::FromString(TEXT("Decode the message:  01010100 01001000 01000101 00100000 01001011 01000101 01011001")));
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::ShowSanityWarning,
			4.0f,
			false
		);
	}
}

void UTutorialSequence::ShowSanityWarning()
{
	if (Owner)
	{
		Owner->ShowDialogue(
			FText::FromString(TEXT("If you fail, you lose your sanity.")),
			6.f,
			FLinearColor::Red
		);
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::ShowBinaryTryItPrompt,
			7.0f,
			false
		);
	}
}

void UTutorialSequence::ShowBinaryTryItPrompt()
{
	if (Owner)
	{
		Owner->ShowSanityBar();
		Owner->ShowDialogue(FText::FromString(TEXT("Give it a try.")), 3.0f, FLinearColor::Red);
		Owner->ApplySanityDelta(-25.f);
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::ShowBinaryFigureItOut,
			4.0f,
			false
		);
	}
}

void UTutorialSequence::ShowBinaryFigureItOut()
{
	if (Owner)
	{
		Owner->ShowDialogue(FText::FromString(TEXT("Figure it out.")), 3.0f, FLinearColor::Red);
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::EndBinaryEncounterAndPromptComputer,
			3.5f,
			false
		);
	}
}

void UTutorialSequence::EndBinaryEncounterAndPromptComputer()
{
	if (!Owner) return;

	if (TutorialRadarEnemy && IsValid(TutorialRadarEnemy))
	{
		TutorialRadarEnemy->Destroy();
	}
	TutorialRadarEnemy = nullptr;

	Owner->DimWorldLights(6.6666665f);
	bFullyLockedByTutorial = false;
	bClickToMoveLockedByTutorial = false;
	bComputerLockedByTutorial = false;
	bWaitingForFirstComputerPuzzle = true;

	Owner->ShowGameNotification(FText::FromString(TEXT("Go to the computer and press E.")));
}

void UTutorialSequence::ShowNight1Notification()
{
	if (Owner)
	{
		Owner->ShowGameNotificationCentered(FText::FromString(TEXT("Night 1")));
	}

	if (Owner && Owner->GetWorld())
	{
		Owner->GetWorld()->GetTimerManager().SetTimer(
			StepTimerHandle,
			this,
			&UTutorialSequence::UnlockAfterEndSequence,
			4.5f,
			false
		);
	}
}

void UTutorialSequence::UnlockAfterEndSequence()
{
	bTutorialActive = false;
	bTutorialCompleted = true;
	bClickToMoveLockedByTutorial = false;
	bFullyLockedByTutorial = false;
	bComputerLockedByTutorial = false;
	bWaitingForWASD = false;
	bWaitingForClickToMove = false;
	bWaitingForInventoryOpen = false;
	bWaitingForInventoryClose = false;
	bWaitingForItemCombine = false;
	bWaitingForFirstComputerPuzzle = false;
	bWaitingForCabledDriveCraft = false;
	bServerRackPlaceholderActive = false;
	bBedPlaceholderActive = false;

	ResumeGameSystems();
	if (Owner)
	{
		if (UElapsedTimeCounter* Counter = Owner->TimeCounter())
		{
			Counter->StartCounter();
		}
	}
}

void UTutorialSequence::HandlePuzzleAnswerValidated(bool bCorrect)
{
	if (!bTutorialActive || !bWaitingForFirstComputerPuzzle || !bCorrect || !Owner)
	{
		return;
	}

	if (!Owner->HasItem(CableItemId, 1))
	{
		return;
	}

	bWaitingForFirstComputerPuzzle = false;
	bWaitingForCabledDriveCraft = true;
	Owner->ShowGameNotification(FText::FromString(TEXT("Combine the hard-drive and cable. Then connect it to the server-rack.")));
}

void UTutorialSequence::HandleInventoryChanged()
{
	if (!bTutorialActive || !Owner) return;

	if (bWaitingForItemCombine && Owner->HasItem(HardDriveItemId, 1))
	{
		HandleItemCombined();
		return;
	}

	if (bWaitingForCabledDriveCraft && !bServerRackPlaceholderActive && Owner->HasItem(CabledHardDriveItemId, 1))
	{
		BeginServerRackPlaceholder();
	}
}

void UTutorialSequence::BeginServerRackPlaceholder()
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}

	bWaitingForCabledDriveCraft = false;
	bServerRackPlaceholderActive = true;
	Owner->ShowGameNotification(FText::FromString(TEXT("...Connecting cabled hard-drive to server-rack...")));

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::CompleteServerRackPlaceholder,
		3.0f,
		false
	);
}

void UTutorialSequence::CompleteServerRackPlaceholder()
{
	bServerRackPlaceholderActive = false;
	ShowPostServerBinaryDialogue();
}

void UTutorialSequence::ShowPostServerBinaryDialogue()
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}

	if (TSubclassOf<ARadarEnemy> EnemyClass = Owner->GetRadarEnemyNight1Class())
	{
		FVector Forward = FRotationMatrix(Owner->GetControlRotation()).GetUnitAxis(EAxis::X);
		Forward.Z = 0.f;
		Forward.Normalize();
		const FVector SpawnLoc = Owner->GetActorLocation() + Forward * TutorialEnemySpawnDistance;

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		TutorialRadarEnemy = Owner->GetWorld()->SpawnActor<ARadarEnemy>(EnemyClass, SpawnLoc, FRotator::ZeroRotator, SpawnParams);
		if (TutorialRadarEnemy)
		{
			TutorialRadarEnemy->bCanBeClearedByFlashlight = false;
			TutorialRadarEnemy->FacePlayerNow();
		}
	}

	Owner->ShowDialogue(
		FText::FromString(TEXT("Good, you've passed the first test... the remainder will not be easy....")),
		8.0f,
		FLinearColor::Red
	);
	Owner->ApplySanityDelta(-50.f);

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::BeginBedRestPrompt,
		8.5f,
		false
	);
}

void UTutorialSequence::BeginBedRestPrompt()
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}

	if (TutorialRadarEnemy && IsValid(TutorialRadarEnemy))
	{
		TutorialRadarEnemy->Destroy();
	}
	TutorialRadarEnemy = nullptr;

	Owner->ShowGameNotification(FText::FromString(TEXT("Rest in bed to recover sanity.")));
	bBedPlaceholderActive = true;

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::BeginBedRestPlaceholder,
		3.0f,
		false
	);
}

void UTutorialSequence::BeginBedRestPlaceholder()
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}

	Owner->ShowGameNotificationCentered(FText::FromString(TEXT("Resting...")));
	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::CompleteBedRestPlaceholder,
		2.5f,
		false
	);
}

void UTutorialSequence::CompleteBedRestPlaceholder()
{
	bBedPlaceholderActive = false;
	ShowBedRecoveryTip();
}

void UTutorialSequence::ShowBedRecoveryTip()
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}

	Owner->ShowGameNotification(
		FText::FromString(TEXT("You can always recover your sanity by resting in bed, but that will cost you time. Goodluck"))
	);

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::ShowNight1Notification,
		4.5f,
		false
	);
}

void UTutorialSequence::BeginDestroy()
{
	if (Owner)
	{
		if (UWorld* World = Owner->GetWorld())
		{
			World->GetTimerManager().ClearTimer(StepTimerHandle);
		}
	}

	Super::BeginDestroy();
}
