#include "TutorialSequence.h"

#include "poc/BryceCharacter.h"
#include "poc/ElapsedTimeCounter.h"
#include "poc/InventoryComponent.h"
#include "poc/RadarEnemy.h"
#include "poc/SanityComponent.h"
#include "poc/Notification/GameNotificationWidget.h"
#include "poc/InteractableZone.h"

#include "Kismet/GameplayStatics.h"

#include "poc/GameFlow/NightFlowSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "poc/EnemySpawnUtils.h"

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
	Owner->OnRestingStateChanged.AddUObject(this, &UTutorialSequence::HandleRestingStateChanged);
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
			World->GetTimerManager().ClearTimer(RestorePromptTimerHandle);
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
			&& CurrentStep <= ETutorialStep::BinaryEncounterSanityWarning)
		|| CurrentStep == ETutorialStep::PostServerDialogue;
}

bool UTutorialSequence::IsClickToMoveLocked() const
{
	return CurrentStep == ETutorialStep::Starting
		|| CurrentStep == ETutorialStep::WaitingForWASD
		|| (CurrentStep >= ETutorialStep::BinaryEncounterIntro
			&& CurrentStep <= ETutorialStep::BinaryEncounterSanityWarning)
		|| CurrentStep == ETutorialStep::PostServerDialogue;
}

bool UTutorialSequence::IsComputerLocked() const
{
	return IsActive() && CurrentStep < ETutorialStep::WaitingForComputerPuzzle;
}

TOptional<EInteractableZoneType> UTutorialSequence::GetExpectedZoneType() const
{
	switch (CurrentStep)
	{
	case ETutorialStep::WaitingForComputerPuzzle:
		return EInteractableZoneType::Computer;
	case ETutorialStep::ServerRackPlaceholder:
		return EInteractableZoneType::Server;
	case ETutorialStep::BedRestPrompt:
	case ETutorialStep::BedRestPlaceholder:
	case ETutorialStep::BedRecoveryTip:
		return EInteractableZoneType::BedRest;
	default:
		return {};
	}
}

bool UTutorialSequence::ShouldShowInteractionPromptForZone(EInteractableZoneType ZoneType) const
{
	if (!IsActive())
	{
		return true;
	}

	if (ZoneType == EInteractableZoneType::Door || ZoneType == EInteractableZoneType::WindowBarricade)
	{
		return false;
	}

	const TOptional<EInteractableZoneType> ExpectedZone = GetExpectedZoneType();
	return ExpectedZone.IsSet() && ExpectedZone.GetValue() == ZoneType;
}

FText UTutorialSequence::GetExpectedZoneDisplayName() const
{
	const TOptional<EInteractableZoneType> ExpectedZone = GetExpectedZoneType();
	if (!ExpectedZone.IsSet())
	{
		return FText::GetEmpty();
	}

	switch (ExpectedZone.GetValue())
	{
	case EInteractableZoneType::Computer:
		return FText::FromString(TEXT("computer"));
	case EInteractableZoneType::Server:
		return FText::FromString(TEXT("server rack"));
	case EInteractableZoneType::BedRest:
		return FText::FromString(TEXT("bed"));
	case EInteractableZoneType::WindowBarricade:
		return FText::FromString(TEXT("window"));
	case EInteractableZoneType::Door:
		return FText::FromString(TEXT("door"));
	default:
		return FText::GetEmpty();
	}
}

FText UTutorialSequence::GetCurrentObjectivePrompt() const
{
	const FString InteractKey = Owner ? Owner->GetInteractKeyName() : TEXT("E");
	const FString InventoryKey = Owner ? Owner->GetInventoryKeyName() : TEXT("I");
	const FString ForwardKey = Owner ? Owner->GetBoundActionKeyName(TEXT("FaceForward"), TEXT("W")) : TEXT("W");
	const FString LeftKey = Owner ? Owner->GetBoundActionKeyName(TEXT("FaceLeft"), TEXT("A")) : TEXT("A");
	const FString BackKey = Owner ? Owner->GetBoundActionKeyName(TEXT("FaceBack"), TEXT("S")) : TEXT("S");
	const FString RightKey = Owner ? Owner->GetBoundActionKeyName(TEXT("FaceRight"), TEXT("D")) : TEXT("D");

	switch (CurrentStep)
	{
	case ETutorialStep::WaitingForWASD:
		return FText::FromString(FString::Printf(TEXT("To look around use %s, %s, %s, and %s. Hold two look keys together to look diagonally."), *ForwardKey, *LeftKey, *BackKey, *RightKey));
	case ETutorialStep::WaitingForClickToMove:
		return FText::FromString(TEXT("To move around click on an interactable zone."));
	case ETutorialStep::WaitingForInventoryOpen:
		return FText::FromString(FString::Printf(TEXT("To use your inventory press %s."), *InventoryKey));
	case ETutorialStep::WaitingForItemCombine:
		return FText::FromString(TEXT("In your inventory, combine the circuit and plastic to create a hard-drive."));
	case ETutorialStep::WaitingForInventoryClose:
		return FText::FromString(TEXT("Close your inventory."));
	case ETutorialStep::WaitingForComputerPuzzle:
		return FText::FromString(FString::Printf(TEXT("Go to the computer and press %s."), *InteractKey));
	case ETutorialStep::WaitingForCabledDriveCraft:
		return FText::FromString(TEXT("In your inventory combine the hard drive and cable. Then connect it to the server rack."));
	case ETutorialStep::ServerRackPlaceholder:
		return FText::FromString(FString::Printf(TEXT("Go to the server rack, press %s, and then press Connect. Make sure you craft the cabled hard drive."), *InteractKey));
	case ETutorialStep::BedRestPrompt:
		return FText::FromString(TEXT("Rest in bed to recover sanity."));
	case ETutorialStep::BedRecoveryTip:
	case ETutorialStep::BedRestPlaceholder:
		return FText::FromString(TEXT("You can always recover your sanity by resting in bed, but that will cost you time. Goodluck"));
	case ETutorialStep::PostTutorialWorldHint:
		return FText::FromString(TEXT("There is also a door and a window you can move to and use, but their purpose will become clear in time."));
	default:
		return FText::GetEmpty();
	}
}

void UTutorialSequence::RestoreCurrentObjectivePrompt()
{
	const FText Prompt = GetCurrentObjectivePrompt();
	if (!Prompt.IsEmpty())
	{
		ShowTutorialPrompt(Prompt, 0.f);
	}
	RefreshAllZoneTutorialDisplays();
}

void UTutorialSequence::RefreshInputHintVisuals()
{
	if (!IsActive())
	{
		return;
	}

	RestoreCurrentObjectivePrompt();
}


bool UTutorialSequence::HandleInteractableZoneAttempt(EInteractableZoneType ZoneType, const FText& ZoneName)
{
	if (!IsActive() || !Owner)
	{
		return false;
	}

	const TOptional<EInteractableZoneType> ExpectedZone = GetExpectedZoneType();
	if (!ExpectedZone.IsSet())
	{
		return true;
	}

	if (ZoneType == ExpectedZone.GetValue())
	{
		return false;
	}

	if (UWorld* World = Owner->GetWorld())
	{
		World->GetTimerManager().ClearTimer(RestorePromptTimerHandle);
	}

	const FText ExpectedName = GetExpectedZoneDisplayName();
	const FString WrongText = FString::Printf(TEXT("This isn't the %s."), *ExpectedName.ToString());
	if (UGameNotificationWidget* Notif = Owner->GetGameNotificationWidget())
	{
		Notif->ClearQueueAndHide();
		Notif->ShowTutorialPrompt(FText::FromString(WrongText), 1.6f);
	}
	else
	{
		Owner->ShowGameNotification(FText::FromString(WrongText));
	}

	if (UWorld* World = Owner->GetWorld())
	{
		World->GetTimerManager().SetTimer(
			RestorePromptTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				RestoreCurrentObjectivePrompt();
			}),
			1.65f,
			false);
	}
	return true;
}

bool UTutorialSequence::HandleZoneInteractionAttempt(AInteractableZone* Zone)
{
	if (!Zone)
	{
		return false;
	}

	return HandleInteractableZoneAttempt(Zone->GetZoneType(), GetExpectedZoneDisplayName());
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
		Notif->ClearQueueAndHide();
	}
}

void UTutorialSequence::ShowTutorialPrompt(const FText& Text, float DisplayDuration) const
{
	if (!Owner) return;

	if (UGameNotificationWidget* Notif = Owner->GetGameNotificationWidget())
	{
		Notif->ClearQueueAndHide();
		Notif->ShowTutorialPrompt(Text, DisplayDuration);
		return;
	}

	Owner->ShowGameNotification(Text);
}

void UTutorialSequence::RefreshAllZoneTutorialDisplays() const
{
	if (!Owner) return;
	if (UWorld* World = Owner->GetWorld())
	{
		for (TActorIterator<AInteractableZone> It(World); It; ++It)
		{
			It->RefreshTutorialPresentation();
		}
	}
}

// ---------------------------------------------------------------------
// Enemy spawn helpers
// ---------------------------------------------------------------------

FVector UTutorialSequence::ResolveTutorialEnemySpawnLocation() const
{
	if (!Owner) return FVector::ZeroVector;

	FVector SpawnLoc;
	if (!Owner->TutorialEndPosition.IsNearlyZero())
	{
		SpawnLoc = Owner->TutorialEndPosition;
	}
	else
	{
		FVector Forward = FRotationMatrix(Owner->GetControlRotation()).GetUnitAxis(EAxis::X);
		Forward.Z = 0.f;
		Forward = Forward.GetSafeNormal();
		if (Forward.IsNearlyZero())
		{
			Forward = Owner->GetActorForwardVector().GetSafeNormal2D();
		}

		SpawnLoc = Owner->GetActorLocation() + Forward * TutorialEnemySpawnDistance;
	}

	SpawnLoc.Z = Owner->GetActorLocation().Z;

	if (UWorld* World = Owner->GetWorld())
	{
		FVector FloorPoint;
		if (EnemySpawnUtils::ProjectPointToFloor(World, Owner, SpawnLoc, FloorPoint))
		{
			return FloorPoint;
		}
	}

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

	Owner->ShowGameNotificationTutorialTitle(FText::FromString(TEXT("Tutorial")), 3.f);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::StartStepWASDPrompt, 1.f, false);
	}
	RefreshAllZoneTutorialDisplays();
}

// ---------------------------------------------------------------------
// Phase 1 : Movement
// ---------------------------------------------------------------------

void UTutorialSequence::StartStepWASDPrompt()
{
	CurrentStep = ETutorialStep::WaitingForWASD;
	HideGameNotification();
	ShowTutorialPrompt(GetCurrentObjectivePrompt(), 0.f);
	RefreshAllZoneTutorialDisplays();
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
	RefreshAllZoneTutorialDisplays();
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
	ShowTutorialPrompt(GetCurrentObjectivePrompt(), 0.f);
	RefreshAllZoneTutorialDisplays();
}

void UTutorialSequence::HandleInventoryOpened()
{
	if (CurrentStep != ETutorialStep::WaitingForInventoryOpen) return;

	CurrentStep = ETutorialStep::WaitingForItemCombine;
	HideGameNotification();
	ShowTutorialPrompt(FText::FromString(
		TEXT("You can combine items, combine the plastic and the circuit.\n"
			 "(1 circuit + 1 plastic = 1 hard drive)")), 0.f);
	RefreshCraftingProgressFromInventory();
}

void UTutorialSequence::RefreshCraftingProgressFromInventory()
{
	if (!IsActive() || !Owner)
	{
		return;
	}

	if (CurrentStep == ETutorialStep::WaitingForItemCombine
		&& Owner->HasItem(HardDriveItemId, 1))
	{
		CurrentStep = ETutorialStep::WaitingForInventoryClose;
		HideGameNotification();
		ShowTutorialPrompt(GetCurrentObjectivePrompt(), 0.f);
		RefreshAllZoneTutorialDisplays();
		return;
	}

	if (CurrentStep == ETutorialStep::WaitingForCabledDriveCraft
		&& Owner->HasItem(CabledHardDriveItemId, 1))
	{
		BeginServerRackPlaceholder();
	}
}

void UTutorialSequence::HandleInventoryChanged()
{
	if (!IsActive() || !Owner) return;

	RefreshCraftingProgressFromInventory();

	if (CurrentStep == ETutorialStep::ServerRackPlaceholder
		&& !Owner->HasItem(CabledHardDriveItemId, 1))
	{
		CompleteServerRackPlaceholder();
	}
}

void UTutorialSequence::HandleInventoryClosed()
{
	if (CurrentStep != ETutorialStep::WaitingForInventoryClose) return;

	CurrentStep = ETutorialStep::TransitionToBinary;
	HideGameNotification();
	RefreshAllZoneTutorialDisplays();
	if (!Owner) return;

	Owner->ShowDialogue(
		FText::FromString(TEXT("Everything seems normal, but I feel weird.")),
		2.75f, FLinearColor::White);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::StartBinaryEncounter, 3.0f, false);
	}
}

// ---------------------------------------------------------------------
// Phase 3 : Binary encounter (cinematic, timer-driven)
// ---------------------------------------------------------------------

void UTutorialSequence::StartBinaryEncounter()
{
	CurrentStep = ETutorialStep::BinaryEncounterIntro;
	if (!Owner) return;

	RefreshAllZoneTutorialDisplays();
	Owner->DimWorldLights(0.05f);
	SpawnTutorialRadarEnemy(true);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::ShowRadarEnemyDialogue, 0.7f, false);
	}
}

void UTutorialSequence::ShowRadarEnemyDialogue()
{
	CurrentStep = ETutorialStep::BinaryEncounterDialogue;
	if (!Owner) return;

	Owner->ShowDialogue(
		FText::FromString(TEXT("Our algorithm selected you for our assessment. "
			"You have until 6 AM to complete each puzzle.")),
		4.7f, FLinearColor::Red);

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::ShowSanityWarning, 5.0f, false);
	}
}

void UTutorialSequence::ShowSanityWarning()
{
	CurrentStep = ETutorialStep::BinaryEncounterSanityWarning;
	if (!Owner) return;

	Owner->ShowSanityBar();
	Owner->ShowDialogue(
		FText::FromString(TEXT("If you fail, you lose your sanity.")),
		3.3f, FLinearColor::Red);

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
			0.55f, false);

		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::EndBinaryEncounterAndPromptComputer, 3.85f, false);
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

	Owner->SetFacingYaw(Owner->TutorialEndYaw);
	Owner->DimWorldLights(6.6666665f);
	ShowTutorialPrompt(GetCurrentObjectivePrompt(), 0.f);
	RefreshAllZoneTutorialDisplays();
}

void UTutorialSequence::HandleComputerUIOpened()
{
	if (CurrentStep != ETutorialStep::WaitingForComputerPuzzle) return;

	HideGameNotification();
	RefreshAllZoneTutorialDisplays();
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
		TEXT("In your inventory combine the hard drive and cable. Then connect it to the server rack.")), 0.f);
	RefreshAllZoneTutorialDisplays();
	RefreshCraftingProgressFromInventory();
}

// ---------------------------------------------------------------------
// Phase 5 : Server rack + bed rest + completion
// ---------------------------------------------------------------------

void UTutorialSequence::BeginServerRackPlaceholder()
{
	CurrentStep = ETutorialStep::ServerRackPlaceholder;
	if (!Owner) return;

	HideGameNotification();
	ShowTutorialPrompt(GetCurrentObjectivePrompt(), 0.f);
	RefreshAllZoneTutorialDisplays();
}

void UTutorialSequence::CompleteServerRackPlaceholder()
{
	HideGameNotification();
	ShowPostServerBinaryDialogue();
}

void UTutorialSequence::ShowPostServerBinaryDialogue()
{
	CurrentStep = ETutorialStep::PostServerDialogue;
	if (!Owner || !Owner->GetWorld()) return;

	RefreshAllZoneTutorialDisplays();
	SpawnTutorialRadarEnemy(true);

	Owner->ShowDialogue(
		FText::FromString(TEXT("Good, you've passed the first test... "
			"the remainder will not be easy....")),
		4.4f, FLinearColor::Red);
	Owner->ApplySanityDelta(-50.f);

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!Owner) return;

			Owner->ShowDialogue(
				FText::FromString(TEXT("At low sanity levels you will begin to hallucinate.")),
				3.3f, FLinearColor::Red);

			if (USanityComponent* Sanity = Owner->FindComponentByClass<USanityComponent>())
			{
				Sanity->ForceVisualHallucination(2.0f);
			}

			if (Owner->GetWorld())
			{
				Owner->GetWorld()->GetTimerManager().SetTimer(
					StepTimerHandle, this,
					&UTutorialSequence::BeginBedRestPrompt, 3.85f, false);
			}
		}),
		4.7f, false);
}

void UTutorialSequence::BeginBedRestPrompt()
{
	CurrentStep = ETutorialStep::BedRestPrompt;
	if (!Owner) return;

	if (TutorialRadarEnemy && IsValid(TutorialRadarEnemy))
	{
		TutorialRadarEnemy->Destroy();
	}
	TutorialRadarEnemy = nullptr;

	ShowTutorialPrompt(FText::FromString(TEXT("Rest in bed to recover sanity.")), 0.f);
	RefreshAllZoneTutorialDisplays();
}

void UTutorialSequence::HandleRestingStateChanged(bool bIsResting)
{
	if (CurrentStep == ETutorialStep::BedRestPrompt && bIsResting)
	{
		CurrentStep = ETutorialStep::BedRestPlaceholder;
		HideGameNotification();
		ShowBedRecoveryTip();
		return;
	}

	if (CurrentStep == ETutorialStep::BedRestPlaceholder && !bIsResting)
	{
		ShowPostTutorialWorldHint();
	}
}

void UTutorialSequence::ShowBedRecoveryTip()
{
	CurrentStep = ETutorialStep::BedRecoveryTip;
	if (!Owner || !Owner->GetWorld()) return;

	ShowTutorialPrompt(FText::FromString(
		TEXT("You can always recover your sanity by resting in bed, "
			 "but that will cost you time. Good luck!")));

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (Owner && Owner->IsResting())
			{
				Owner->EndResting();
			}
			HideGameNotification();
			ShowPostTutorialWorldHint();
		}),
		4.5f, false);
}

void UTutorialSequence::ShowPostTutorialWorldHint()
{
	CurrentStep = ETutorialStep::PostTutorialWorldHint;
	RestoreCurrentObjectivePrompt();

	if (!Owner || !Owner->GetWorld())
	{
		ShowNight1Notification();
		return;
	}

	Owner->GetWorld()->GetTimerManager().SetTimer(
		StepTimerHandle,
		this,
		&UTutorialSequence::ShowNight1Notification,
		4.8f,
		false);
}

void UTutorialSequence::ShowNight1Notification()
{
	CurrentStep = ETutorialStep::Night1Notification;
	if (!Owner) return;

	if (UGameNotificationWidget* Notif = Owner->GetGameNotificationWidget())
	{
		Notif->ClearQueueAndHide();
	}
	RefreshAllZoneTutorialDisplays();
	Owner->ShowGameNotificationTutorialTitle(FText::FromString(TEXT("End of Tutorial")));

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(
			StepTimerHandle, this,
			&UTutorialSequence::ReturnToMainMenu, 5.0f, false);
	}
}

void UTutorialSequence::ReturnToMainMenu()
{
	CurrentStep = ETutorialStep::Completed;

	if (!Owner) return;
	RefreshAllZoneTutorialDisplays();

	UWorld* World = Owner->GetWorld();
	if (World)
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
			{
				Flow->AbortToTitle(World);
				return;
			}
		}
		UGameplayStatics::OpenLevel(World, TEXT("TitleScreen"));
	}
}
