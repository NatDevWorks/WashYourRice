#include "TutorialSequence.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/InventoryComponent.h"
#include "poc/RadarEnemy.h"
#include "poc/Notification/GameNotificationWidget.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

// ---------------------------------------------------------------------
// Init & lifecycle
// ---------------------------------------------------------------------

void UTutorialSequence::Init(ABryceCharacter* InOwner)
{
	Owner = InOwner;
	if (!Owner) return;

	Owner->OnPlayerWASDPressed.AddUObject(this, &UTutorialSequence::HandleWASDPressed);
	Owner->OnPlayerClickedToMove.AddUObject(this, &UTutorialSequence::HandleClickToMove);
	Owner->OnPlayerOpenedInventory.AddUObject(this, &UTutorialSequence::HandleInventoryOpened);
	Owner->OnPlayerClosedInventory.AddUObject(this, &UTutorialSequence::HandleInventoryClosed);
	Owner->OnPlayerOpenedComputer.AddUObject(this, &UTutorialSequence::HandleComputerUIOpened);
	Owner->OnPlayerPuzzleResult.AddUObject(this, &UTutorialSequence::HandlePuzzleAnswerValidated);
	Owner->OnPlayerInventoryChanged.AddUObject(this, &UTutorialSequence::HandleInventoryChanged);
}

void UTutorialSequence::ForceStart()
{
	StartSequence();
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

// ---------------------------------------------------------------------
// State queries (derived from CurrentStep)
// ---------------------------------------------------------------------

bool UTutorialSequence::IsActive() const
{
	return CurrentStep != ETutorialStep::Inactive
		&& CurrentStep != ETutorialStep::Completed;
}

bool UTutorialSequence::HasCompleted() const
{
	return CurrentStep == ETutorialStep::Completed;
}

bool UTutorialSequence::IsFullyLocked() const
{
	return CurrentStep == ETutorialStep::Starting
		|| (CurrentStep >= ETutorialStep::BinaryEncounterIntro
			&& CurrentStep <= ETutorialStep::BinaryEncounterSanityWarning);
}

bool UTutorialSequence::IsClickToMoveLocked() const
{
	return CurrentStep == ETutorialStep::Starting
		|| CurrentStep == ETutorialStep::WaitingForWASD
		|| (CurrentStep >= ETutorialStep::BinaryEncounterIntro
			&& CurrentStep <= ETutorialStep::BinaryEncounterSanityWarning);
}

bool UTutorialSequence::IsComputerLocked() const
{
	return IsActive() && CurrentStep < ETutorialStep::WaitingForComputerPuzzle;
}

// ---------------------------------------------------------------------
// Game system helpers
// ---------------------------------------------------------------------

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

void UTutorialSequence::ShowTutorialPrompt(const FText& Text, float DisplayDuration) const
{
	if (!Owner) return;

	if (UGameNotificationWidget* Notif = Owner->GetGameNotificationWidget())
	{
		Notif->ShowCenteredNormal(Text, DisplayDuration);
		return;
	}

	Owner->ShowGameNotification(Text);
}

// ---------------------------------------------------------------------
// Enemy spawn helpers
// ---------------------------------------------------------------------

FVector UTutorialSequence::ResolveTutorialEnemySpawnLocation() const
{
	if (!Owner) return FVector::ZeroVector;

	if (!Owner->TutorialEndPosition.IsNearlyZero())
	{
		FVector SpawnLoc = Owner->TutorialEndPosition;
		SpawnLoc.Z = Owner->GetActorLocation().Z;
		return SpawnLoc;
	}

	FVector Forward = FRotationMatrix(Owner->GetControlRotation()).GetUnitAxis(EAxis::X);
	Forward.Z = 0.f;
	Forward = Forward.GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		Forward = Owner->GetActorForwardVector().GetSafeNormal2D();
	}

	FVector SpawnLoc = Owner->GetActorLocation() + Forward * TutorialEnemySpawnDistance;
	SpawnLoc.Z = Owner->GetActorLocation().Z;
	return SpawnLoc;
}

void UTutorialSequence::FaceOwnerTowardTutorialEnemy() const
{
	if (!Owner || !TutorialRadarEnemy) return;

	FVector ToEnemy = TutorialRadarEnemy->GetActorLocation() - Owner->GetActorLocation();
	ToEnemy.Z = 0.f;
	if (!ToEnemy.IsNearlyZero())
	{
		Owner->SetFacingYaw(ToEnemy.Rotation().Yaw);
	}
}

void UTutorialSequence::SpawnTutorialRadarEnemy(bool bUseBinaryEncounterLocation)
{
	if (!Owner) return;

	UWorld* World = Owner->GetWorld();
	if (!World) return;

	TSubclassOf<ARadarEnemy> EnemyClass = Owner->GetRadarEnemyNight1Class();
	if (!EnemyClass) return;

	const FVector SpawnLoc = bUseBinaryEncounterLocation
		? TutorialBinaryEncounterEnemySpawnLocation
		: ResolveTutorialEnemySpawnLocation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	TutorialRadarEnemy = World->SpawnActor<ARadarEnemy>(
		EnemyClass, SpawnLoc, FRotator::ZeroRotator, SpawnParams);
	if (!TutorialRadarEnemy) return;

	TutorialRadarEnemy->bCanBeClearedByFlashlight = false;
	TutorialRadarEnemy->FacePlayerNow();
	FaceOwnerTowardTutorialEnemy();
}

// ---------------------------------------------------------------------
// Sequence start
// ---------------------------------------------------------------------

void UTutorialSequence::StartSequence()
{
	CurrentStep = ETutorialStep::Starting;
	if (!Owner) return;

	Owner->HideSanityBar();
	PauseGameSystems();

	if (UInventoryComponent* Inventory = Owner->GetInventoryComponent())
	{
		Inventory->RegisterDisplayName(CircuitItemId, CircuitDisplayName);
		Inventory->RegisterDisplayName(PlasticItemId, PlasticDisplayName);
		Inventory->RegisterDisplayName(HardDriveItemId, HardDriveDisplayName);
		Inventory->RegisterDisplayName(CabledHardDriveItemId, CabledHardDriveDisplayName);
		Inventory->RegisterRecipe(CircuitItemId, PlasticItemId, HardDriveItemId);
		Inventory->RegisterRecipe(HardDriveItemId, CableItemId, CabledHardDriveItemId);

		if (!Inventory->Has(CircuitItemId, 1))
			Inventory->Add(CircuitItemId, 1);
		if (!Inventory->Has(PlasticItemId, 1))
			Inventory->Add(PlasticItemId, 1);
	}

	Owner->ShowGameNotificationTutorialTitle(FText::FromString(TEXT("Tutorial")));

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::StartStepWASDPrompt, 1.f, false);
	}
}

// ---------------------------------------------------------------------
// Phase 1 : Movement
// ---------------------------------------------------------------------

void UTutorialSequence::StartStepWASDPrompt()
{
	CurrentStep = ETutorialStep::WaitingForWASD;
	ShowTutorialPrompt(FText::FromString(TEXT("To look around use WASD.")), 0.f);
}

void UTutorialSequence::HandleWASDPressed()
{
	if (CurrentStep != ETutorialStep::WaitingForWASD) return;

	HideGameNotification();
	StartStepUnlockClickMove();
}

void UTutorialSequence::StartStepUnlockClickMove()
{
	CurrentStep = ETutorialStep::WaitingForClickToMove;
	ShowTutorialPrompt(
		FText::FromString(TEXT("To move, use your mouse to click a green movement box.")), 0.f);
}

void UTutorialSequence::HandleClickToMove()
{
	if (CurrentStep != ETutorialStep::WaitingForClickToMove) return;

	HideGameNotification();
	StartStepInventoryPrompt();
}

// ---------------------------------------------------------------------
// Phase 2 : Inventory
// ---------------------------------------------------------------------

void UTutorialSequence::StartStepInventoryPrompt()
{
	CurrentStep = ETutorialStep::WaitingForInventoryOpen;
	ShowTutorialPrompt(FText::FromString(TEXT("To use your inventory press I.")), 0.f);
}

void UTutorialSequence::HandleInventoryOpened()
{
	if (CurrentStep != ETutorialStep::WaitingForInventoryOpen) return;

	CurrentStep = ETutorialStep::WaitingForItemCombine;
	HideGameNotification();
	ShowTutorialPrompt(FText::FromString(
		TEXT("You can combine items, combine the plastic and the circuit.\n"
			 "(1 circuit + 1 plastic = 1 hard-drive)")), 0.f);
}

void UTutorialSequence::HandleInventoryChanged()
{
	if (!IsActive() || !Owner) return;

	if (CurrentStep == ETutorialStep::WaitingForItemCombine
		&& Owner->HasItem(HardDriveItemId, 1))
	{
		CurrentStep = ETutorialStep::WaitingForInventoryClose;
		HideGameNotification();
		return;
	}

	if (CurrentStep == ETutorialStep::WaitingForCabledDriveCraft
		&& Owner->HasItem(CabledHardDriveItemId, 1))
	{
		BeginServerRackPlaceholder();
	}
}

void UTutorialSequence::HandleInventoryClosed()
{
	if (CurrentStep != ETutorialStep::WaitingForInventoryClose) return;

	CurrentStep = ETutorialStep::TransitionToBinary;
	if (!Owner) return;

	Owner->ShowDialogue(
		FText::FromString(TEXT("Everything seems normal, but I feel weird.")),
		5.f, FLinearColor::White);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::StartBinaryEncounter, 5.5f, false);
	}
}

// ---------------------------------------------------------------------
// Phase 3 : Binary encounter (cinematic, timer-driven)
// ---------------------------------------------------------------------

void UTutorialSequence::StartBinaryEncounter()
{
	CurrentStep = ETutorialStep::BinaryEncounterIntro;
	if (!Owner) return;

	Owner->DimWorldLights(0.05f);
	SpawnTutorialRadarEnemy(true);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::ShowRadarEnemyDialogue, 1.25f, false);
	}
}

void UTutorialSequence::ShowRadarEnemyDialogue()
{
	CurrentStep = ETutorialStep::BinaryEncounterDialogue;
	if (!Owner) return;

	Owner->ShowDialogue(
		FText::FromString(TEXT("Our algorithm has selected you for our assessment. "
			"You have until 6 AM to complete each puzzle.")),
		8.5f, FLinearColor::Red);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::ShowSanityWarning, 9.0f, false);
	}
}

void UTutorialSequence::ShowSanityWarning()
{
	CurrentStep = ETutorialStep::BinaryEncounterSanityWarning;
	if (!Owner) return;

	Owner->ShowSanityBar();
	Owner->ShowDialogue(
		FText::FromString(TEXT("If you fail, you lose your sanity.")),
		6.f, FLinearColor::Red);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		FTimerHandle DelayedSanityDeltaHandle;
		World->GetTimerManager().SetTimer(
			DelayedSanityDeltaHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (Owner) Owner->ApplySanityDelta(-25.f);
			}),
			1.0f, false);

		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::EndBinaryEncounterAndPromptComputer, 7.0f, false);
	}
}

// ---------------------------------------------------------------------
// Phase 4 : Computer puzzle
// ---------------------------------------------------------------------

void UTutorialSequence::EndBinaryEncounterAndPromptComputer()
{
	CurrentStep = ETutorialStep::WaitingForComputerPuzzle;
	if (!Owner) return;

	if (TutorialRadarEnemy && IsValid(TutorialRadarEnemy))
	{
		TutorialRadarEnemy->Destroy();
	}
	TutorialRadarEnemy = nullptr;

	Owner->DimWorldLights(6.6666665f);
	ShowTutorialPrompt(FText::FromString(TEXT("Go to the computer and press E.")), 0.f);
}

void UTutorialSequence::HandleComputerUIOpened()
{
	if (CurrentStep != ETutorialStep::WaitingForComputerPuzzle) return;

	HideGameNotification();
	ShowTutorialPrompt(
		FText::FromString(TEXT("Click to complete the puzzle in computer UI.")), 0.f);
}

void UTutorialSequence::HandlePuzzleAnswerValidated(bool bCorrect)
{
	if (CurrentStep != ETutorialStep::WaitingForComputerPuzzle || !bCorrect || !Owner)
		return;

	if (!Owner->HasItem(CableItemId, 1))
		return;

	CurrentStep = ETutorialStep::WaitingForCabledDriveCraft;
	HideGameNotification();
	ShowTutorialPrompt(FText::FromString(
		TEXT("Combine the hard-drive and cable. Then connect it to the server-rack.")), 0.f);
}

// ---------------------------------------------------------------------
// Phase 5 : Server rack + bed rest + completion
// ---------------------------------------------------------------------

void UTutorialSequence::BeginServerRackPlaceholder()
{
	CurrentStep = ETutorialStep::ServerRackPlaceholder;
	if (!Owner || !Owner->GetWorld()) return;

	ShowTutorialPrompt(
		FText::FromString(TEXT("...Connecting cabled hard-drive to server-rack...")));

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle, this,
		&UTutorialSequence::CompleteServerRackPlaceholder, 3.0f, false);
}

void UTutorialSequence::CompleteServerRackPlaceholder()
{
	ShowPostServerBinaryDialogue();
}

void UTutorialSequence::ShowPostServerBinaryDialogue()
{
	CurrentStep = ETutorialStep::PostServerDialogue;
	if (!Owner || !Owner->GetWorld()) return;

	SpawnTutorialRadarEnemy();

	Owner->ShowDialogue(
		FText::FromString(TEXT("Good, you've passed the first test... "
			"the remainder will not be easy....")),
		8.0f, FLinearColor::Red);
	Owner->ApplySanityDelta(-50.f);

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle, this,
		&UTutorialSequence::BeginBedRestPrompt, 8.5f, false);
}

void UTutorialSequence::BeginBedRestPrompt()
{
	CurrentStep = ETutorialStep::BedRestPrompt;
	if (!Owner || !Owner->GetWorld()) return;

	if (TutorialRadarEnemy && IsValid(TutorialRadarEnemy))
	{
		TutorialRadarEnemy->Destroy();
	}
	TutorialRadarEnemy = nullptr;

	ShowTutorialPrompt(FText::FromString(TEXT("Rest in bed to recover sanity.")), 0.f);

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle, this,
		&UTutorialSequence::BeginBedRestPlaceholder, 3.0f, false);
}

void UTutorialSequence::BeginBedRestPlaceholder()
{
	CurrentStep = ETutorialStep::BedRestPlaceholder;
	if (!Owner || !Owner->GetWorld()) return;

	ShowTutorialPrompt(FText::FromString(TEXT("Resting...")));

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle, this,
		&UTutorialSequence::CompleteBedRestPlaceholder, 2.5f, false);
}

void UTutorialSequence::CompleteBedRestPlaceholder()
{
	ShowBedRecoveryTip();
}

void UTutorialSequence::ShowBedRecoveryTip()
{
	CurrentStep = ETutorialStep::BedRecoveryTip;
	if (!Owner || !Owner->GetWorld()) return;

	ShowTutorialPrompt(FText::FromString(
		TEXT("You can always recover your sanity by resting in bed, "
			 "but that will cost you time. Goodluck")));

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle, this,
		&UTutorialSequence::ShowNight1Notification, 4.5f, false);
}

void UTutorialSequence::ShowNight1Notification()
{
	CurrentStep = ETutorialStep::Night1Notification;
	if (!Owner) return;

	Owner->ShowGameNotificationTutorialTitle(FText::FromString(TEXT("Night 1")));

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::UnlockAfterEndSequence, 4.5f, false);
	}
}

void UTutorialSequence::UnlockAfterEndSequence()
{
	CurrentStep = ETutorialStep::Completed;

	ResumeGameSystems();
	if (Owner)
	{
		if (UElapsedTimeCounter* Counter = Owner->TimeCounter())
		{
			Counter->StartCounter();
		}
	}
}
