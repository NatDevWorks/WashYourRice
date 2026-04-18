
#include "InteractableZone.h"

#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "BryceCharacter.h"
#include "Tutorial/TutorialSequence.h"
#include "InventoryComponent.h"
#include "GameFlow/NightFlowSubsystem.h"
#include "Computer/ComputerWidget.h"
#include "Server/ServerWidget.h"



#define SCREEN(MSG,COL) if(GEngine){ GEngine->AddOnScreenDebugMessage(-1,1.25f,COL,TEXT(MSG)); }

AInteractableZone::AInteractableZone()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    SetRootComponent(TriggerBox);
    TriggerBox->SetBoxExtent(FVector(60.f));
    // outline
    HighlightBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HighlightBox"));
    HighlightBox->SetupAttachment(TriggerBox);
    HighlightBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HighlightBox->SetGenerateOverlapEvents(false);
    HighlightBox->SetHiddenInGame(true);
    HighlightBox->SetVisibility(false, true);
    HighlightBox->SetBoxExtent(TriggerBox->GetUnscaledBoxExtent());
    
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn,       ECR_Overlap);
    TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    TriggerBox->SetGenerateOverlapEvents(true);

    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInteractableZone::OnOverlapBegin);
    TriggerBox->OnComponentEndOverlap  .AddDynamic(this, &AInteractableZone::OnOverlapEnd);

    PromptText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PromptText"));
    PromptText->SetupAttachment(TriggerBox);
    PromptText->SetHorizontalAlignment(EHTA_Center);
    PromptText->SetText(FText::FromString(TEXT("Press Interact to interact.")));
    PromptText->SetTextRenderColor(FColor::Red);
    PromptText->SetWorldSize(34.f);
    PromptText->SetRelativeLocation(FVector(0.f, 0.f, 24.f));
    PromptText->SetHiddenInGame(true);

    PromptText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PromptText->SetGenerateOverlapEvents(false);

    TutorialLabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TutorialLabelText"));
    TutorialLabelText->SetupAttachment(TriggerBox);
    TutorialLabelText->SetHorizontalAlignment(EHTA_Center);
    TutorialLabelText->SetTextRenderColor(FColor::White);
    TutorialLabelText->SetWorldSize(30.f);
    TutorialLabelText->SetRelativeLocation(FVector(0.f, 0.f, 68.f));
    TutorialLabelText->SetHiddenInGame(true);
    TutorialLabelText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TutorialLabelText->SetGenerateOverlapEvents(false);
}

void AInteractableZone::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (TriggerBox && HighlightBox)
    {
        HighlightBox->SetBoxExtent(TriggerBox->GetUnscaledBoxExtent());
    }
    ApplyHighlightVisuals(false, DefaultHighlightColor);
    RefreshTutorialPresentation();
}

FText AInteractableZone::GetTutorialZoneLabelText() const
{
    if (!TutorialZoneLabel.IsEmpty())
    {
        return TutorialZoneLabel;
    }

    switch (ZoneType)
    {
    case EInteractableZoneType::Computer:
        return FText::FromString(TEXT("Computer"));
    case EInteractableZoneType::BedRest:
        return FText::FromString(TEXT("Bed"));
    case EInteractableZoneType::Server:
        return FText::FromString(TEXT("Server Rack"));
    case EInteractableZoneType::WindowBarricade:
        return FText::FromString(TEXT("Window"));
    case EInteractableZoneType::Door:
        return FText::FromString(TEXT("Door"));
    default:
        return FText::GetEmpty();
    }
}

bool AInteractableZone::ShouldShowPromptForPlayer(const ABryceCharacter* Bryce) const
{
    if (!Bryce)
    {
        return true;
    }

    if (!Bryce->IsTutorialActive())
    {
        return true;
    }

    if (const UTutorialSequence* Tutorial = Bryce->GetTutorialSequence())
    {
        return Tutorial->ShouldShowInteractionPromptForZone(ZoneType);
    }

    return true;
}

void AInteractableZone::RefreshPromptText(const ABryceCharacter* Bryce)
{
    if (!PromptText)
    {
        return;
    }

    const FString InteractKey = Bryce ? Bryce->GetInteractKeyName() : TEXT("E");

    switch (ZoneType)
    {
    case EInteractableZoneType::BedRest:
        PromptText->SetText(FText::FromString((Bryce && Bryce->IsResting())
            ? FString::Printf(TEXT("Press %s to Wake Up."), *InteractKey)
            : FString::Printf(TEXT("Press %s to Rest."), *InteractKey)));
        break;
    case EInteractableZoneType::WindowBarricade:
        PromptText->SetText(FText::FromString(bWindowBarricadeActive
            ? FString::Printf(TEXT("Press %s to Barricade Window."), *InteractKey)
            : FString::Printf(TEXT("Press %s to interact."), *InteractKey)));
        break;
    case EInteractableZoneType::Computer:
    case EInteractableZoneType::Server:
        PromptText->SetText(FText::FromString(FString::Printf(TEXT("Press %s to interact."), *InteractKey)));
        break;
    case EInteractableZoneType::Door:
        PromptText->SetText(FText::FromString(FString::Printf(TEXT("Press %s to use the Bowl of Rice."), *InteractKey)));
        break;
    default:
        PromptText->SetText(FText::FromString(FString::Printf(TEXT("Press %s to interact."), *InteractKey)));
        break;
    }
}

void AInteractableZone::RefreshTutorialPresentation()
{
    APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr;
    const bool bTutorialActive = Bryce && Bryce->IsTutorialActive();
    const bool bPlayerOverlapping = Bryce && TriggerBox && TriggerBox->IsOverlappingActor(Bryce);

    if (TutorialLabelText)
    {
        TutorialLabelText->SetText(GetTutorialZoneLabelText());
        TutorialLabelText->SetHiddenInGame(!bTutorialActive);
    }

    RefreshPromptText(Bryce);
    if (PromptText)
    {
        PromptText->SetHiddenInGame(!(bPlayerOverlapping && ShouldShowPromptForPlayer(Bryce)));
    }
}

void AInteractableZone::SetWindowBarricadeActive(bool bActive)
{
    bWindowBarricadeActive = bActive;
    RefreshTutorialPresentation();
}

void AInteractableZone::OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
                                       int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
    if (ACharacter* Char = Cast<ACharacter>(Other))
    {
        if (APlayerController* PC = Cast<APlayerController>(Char->GetController()))
        {
            RefreshTutorialPresentation();

            TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

            EnableInput(PC);
            if (InputComponent)
            {
                InputComponent->ClearActionBindings();
                InputComponent->BindAction("Interact", IE_Pressed, this, &AInteractableZone::OnInteract);
                SCREEN("Zone: bound Interact action", FColor::Green);
            }
        }
    }
}

void AInteractableZone::OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
                                     int32 OtherBodyIndex)
{
    if (ACharacter* Char = Cast<ACharacter>(Other))
    {
        if (APlayerController* PC = Cast<APlayerController>(Char->GetController()))
        {
            PromptText->SetHiddenInGame(true);

			// cancel resting when moving out of zone
			if (ABryceCharacter* BC = Cast<ABryceCharacter>(PC->GetPawn()))
			{
				if (ZoneType == EInteractableZoneType::BedRest && BC->IsResting())
				{
					BC->EndResting();
				}
			}

			if (ActiveWidget)
            {
                CloseUI(PC);
            }
            if (ActiveServerWidget)
            {
                CloseServerUI(PC);
            }
            DisableInput(PC);

            RefreshTutorialPresentation();
            TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

            SCREEN("Zone: overlap end", FColor::Yellow);
        }
    }
}

void AInteractableZone::ApplyHighlightVisuals(bool bHighlighted, const FLinearColor& Color)
{
    if (!HighlightBox)
    {
        return;
    }

    const bool bShow = bHighlighted && bAllowHighlight;
    HighlightBox->SetHiddenInGame(!bShow);
    HighlightBox->SetVisibility(bShow, true);
    
    HighlightBox->ShapeColor = Color.ToFColor(true);
    HighlightBox->MarkRenderStateDirty();
}

void AInteractableZone::SetHighlighted(bool bHighlighted, const FLinearColor& OverrideColor, bool bUseOverrideColor)
{
    if (bIsHighlighted == bHighlighted)
    {
        if (bIsHighlighted)
        {
            const FLinearColor ColorToUse = bUseOverrideColor ? OverrideColor : DefaultHighlightColor;
            ApplyHighlightVisuals(true, ColorToUse);
        }
        return;
    }

    bIsHighlighted = bHighlighted;
    const FLinearColor ColorToUse = bUseOverrideColor ? OverrideColor : DefaultHighlightColor;
    ApplyHighlightVisuals(bIsHighlighted, ColorToUse);
}

void AInteractableZone::SetHighlightedSimple(bool bHighlighted)
{
    SetHighlighted(bHighlighted, DefaultHighlightColor, false);
}

void AInteractableZone::OnInteract()
{
    SCREEN("Zone: Interact pressed", FColor::Cyan);

    APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!PC) return;

    ABryceCharacter* BC = Cast<ABryceCharacter>(PC->GetPawn());
    if (BC)
    {
        if (UTutorialSequence* Tutorial = BC->GetTutorialSequence())
        {
            if (Tutorial->HandleZoneInteractionAttempt(this))
            {
                RefreshTutorialPresentation();
                return;
            }
        }
    }

    // Bed zone
    if (ZoneType == EInteractableZoneType::BedRest)
    {
        if (!BC) return;
        if (BC->IsResting())
        {
            BC->EndResting();
        }
        else
        {
            BC->BeginResting(BedRecoverMinPerSecond, BedRecoverMaxPerSecond, BedRecoverTickIntervalSeconds);
        }
        RefreshTutorialPresentation();
        return;
    }

    if (ZoneType == EInteractableZoneType::WindowBarricade)
    {
        if (!BC)
        {
            return;
        }

        UGameInstance* GI = GetGameInstance();
        UNightFlowSubsystem* Flow = GI ? GI->GetSubsystem<UNightFlowSubsystem>() : nullptr;
        if (Flow && Flow->TryBarricadeActiveStalkerAtZone(this, BC))
        {
            return;
        }

        if (!BC->HasItem(BC->GetWoodenBoardsItemId(), 1))
        {
            BC->ShowGameNotification(FText::FromString(TEXT("Need Wooden Boards.")));
        }
        else if (Flow && Flow->IsStalkerThreatActiveAtZone(this) && !Flow->IsStalkerWarningAtZone(this))
        {
            BC->ShowGameNotification(FText::FromString(TEXT("It's too late.")));
        }
        else if (bWindowBarricadeActive)
        {
            BC->ShowGameNotification(FText::FromString(TEXT("Board the window now.")));
        }
        else
        {
            BC->ShowGameNotification(FText::FromString(TEXT("Nothing to barricade here.")));
        }
        return;
    }

    if (ZoneType == EInteractableZoneType::Door)
    {
        if (!BC)
        {
            return;
        }

        UGameInstance* GI = GetGameInstance();
        UNightFlowSubsystem* Flow = GI ? GI->GetSubsystem<UNightFlowSubsystem>() : nullptr;
        const int32 ActiveNightNumber = Flow ? Flow->GetActiveNightNumber() : 0;
        if (DoorRequiredNightNumber > 0 && ActiveNightNumber != DoorRequiredNightNumber)
        {
            BC->ShowGameNotification(FText::FromString(TEXT("It won't open yet.")));
            return;
        }

        const FName RequiredItemId = DoorRequiredItemId.IsNone() ? BC->GetBowlOfRiceItemId() : DoorRequiredItemId;
        const FText RequiredItemName = DoorRequiredItemDisplayName.IsEmpty() ? BC->GetBowlOfRiceDisplayName() : DoorRequiredItemDisplayName;
        if (!BC->HasItem(RequiredItemId, 1))
        {
            BC->ShowGameNotification(FText::FromString(FString::Printf(TEXT("You need %s."), *RequiredItemName.ToString())));
            return;
        }

        if (bConsumeDoorRequiredItemOnUse)
        {
            if (UInventoryComponent* Inv = BC->GetInventoryComponent())
            {
                Inv->Remove(RequiredItemId, 1);
            }
        }

        if (Flow && Flow->BeginEndingCutsceneFlow(DoorDestinationMapName))
        {
            return;
        }

        BC->ShowGameNotification(FText::FromString(TEXT("The ending scene could not be opened.")));
        return;
    }

    // Server zone: open/close server UI
    if (ZoneType == EInteractableZoneType::Server)
    {
        UGameInstance* GI = GetGameInstance();
        UNightFlowSubsystem* Flow = GI ? GI->GetSubsystem<UNightFlowSubsystem>() : nullptr;
        if (Flow && Flow->HasBlockingEnemyThreat())
        {
            if (BC)
            {
                BC->ShowGameNotification(FText::FromString(TEXT("Can't do that right now.")));
            }
            return;
        }

        if (!ActiveServerWidget)
        {
            if (BC && BC->IsComputerLockedByTutorial())
            {
                return;
            }
            if (BC && BC->IsSanityDepleted())
            {
                BC->ShowGameNotification(FText::FromString(TEXT("You're too unstable to use this.")));
                return;
            }
            if (!ServerWidgetClass)
            {
                SCREEN("Zone: ServerWidgetClass NOT set", FColor::Red);
                return;
            }
            OpenServerUI(PC);
            SCREEN("Zone: Server UI OPENED", FColor::Green);
        }
        else
        {
            CloseServerUI(PC);
            SCREEN("Zone: Server UI CLOSED", FColor::Yellow);
        }
        return;
    }

    // Computer zone behavior
    const bool bComputerZone = ComputerWidgetClass != nullptr;
    if (!bComputerZone)
    {
        return;
    }
    if (!ActiveWidget)
    {
        UGameInstance* GI = GetGameInstance();
        UNightFlowSubsystem* Flow = GI ? GI->GetSubsystem<UNightFlowSubsystem>() : nullptr;
        if (Flow && Flow->HasBlockingEnemyThreat())
        {
            if (BC)
            {
                BC->ShowGameNotification(FText::FromString(TEXT("Can't do that right now.")));
            }
            return;
        }

        if (BC)
        {
            if (BC->IsComputerLockedByTutorial())
            {
                return;
            }

            // Can't use the computer if sanity is fully depleted
            if (BC->IsSanityDepleted())
            {
                BC->ShowGameNotification(FText::FromString(TEXT("You're too unstable to use the computer.")));
                return;
            }
        }

        if (!ComputerWidgetClass)
        {
            SCREEN("Zone: ComputerWidgetClass NOT set", FColor::Red);
            return;
        }

        OpenUI(PC);
        SCREEN("Zone: UI OPENED", FColor::Green);
    }
    else
    {
        CloseUI(PC);
        SCREEN("Zone: UI CLOSED", FColor::Yellow);
    }
}


void AInteractableZone::OpenUI(APlayerController* PC)
{
    if (!PC || ActiveWidget || !ComputerWidgetClass) return;

    // turn off crosshair before the widget appears
    if (APawn* P = PC->GetPawn())
    {
        if (ABryceCharacter* BC = Cast<ABryceCharacter>(P))
        {
            BC->CloseInventoryApp(PC);
            BC->SetComputerUIOpen(true);
            BC->OnRequestForceCloseComputer.AddUObject(this, &AInteractableZone::HandleForceCloseComputer);
        }
    }

    ActiveWidget = CreateWidget<UComputerWidget>(PC, ComputerWidgetClass);
    if (!ActiveWidget) return;

    ActiveWidget->OnComputerClosed.AddUObject(this, &AInteractableZone::HandleComputerClosed);
    ActiveWidget->OnAnswerValidated.AddUObject(this, &AInteractableZone::HandleAnswerValidated);

    ActiveWidget->AddToViewport(400);

    PC->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(ActiveWidget->TakeWidget());
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
}

void AInteractableZone::CloseUI(APlayerController* PC)
{
    if (ActiveWidget)
    {
		// runtime persistence
		ActiveWidget->PersistRuntimeState();
        ActiveWidget->OnComputerClosed.RemoveAll(this);
        ActiveWidget->OnAnswerValidated.RemoveAll(this);
        ActiveWidget->RemoveFromParent();
        ActiveWidget = nullptr;
    }

    
    if (PC)
    {
        if (APawn* P = PC->GetPawn())
        {
            if (ABryceCharacter* BC = Cast<ABryceCharacter>(P))
            {
                BC->OnRequestForceCloseComputer.RemoveAll(this);
                BC->SetComputerUIOpen(false);
            }
        }

        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void AInteractableZone::HandleComputerClosed()
{
    UWorld* World = GetWorld();
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    if (PC)
    {
        CloseUI(PC);
    }
    else if (ActiveWidget)
    {
        ActiveWidget->OnComputerClosed.RemoveAll(this);
        ActiveWidget->OnAnswerValidated.RemoveAll(this);
        ActiveWidget->RemoveFromParent();
        ActiveWidget = nullptr;
    }
}

void AInteractableZone::OpenServerUI(APlayerController* PC)
{
    if (!PC || ActiveServerWidget || !ServerWidgetClass) return;

    if (APawn* P = PC->GetPawn())
    {
        if (ABryceCharacter* BC = Cast<ABryceCharacter>(P))
        {
            BC->CloseInventoryApp(PC);
            BC->SetComputerUIOpen(true);
            BC->OnRequestForceCloseComputer.AddUObject(this, &AInteractableZone::HandleForceCloseComputer);
        }
    }

    ActiveServerWidget = CreateWidget<UServerWidget>(PC, ServerWidgetClass);
    if (!ActiveServerWidget) return;

    ActiveServerWidget->OnServerClosed.AddUObject(this, &AInteractableZone::HandleServerClosed);

    ActiveServerWidget->AddToViewport(400);

    PC->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(ActiveServerWidget->TakeWidget());
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
}

void AInteractableZone::CloseServerUI(APlayerController* PC)
{
    if (ActiveServerWidget)
    {
        ActiveServerWidget->OnServerClosed.RemoveAll(this);
        ActiveServerWidget->OnConnectClicked.RemoveAll(this);
        ActiveServerWidget->RemoveFromParent();
        ActiveServerWidget = nullptr;
    }

    if (PC)
    {
        if (APawn* P = PC->GetPawn())
        {
            if (ABryceCharacter* BC = Cast<ABryceCharacter>(P))
            {
                BC->OnRequestForceCloseComputer.RemoveAll(this);
                BC->SetComputerUIOpen(false);
            }
        }
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void AInteractableZone::HandleServerClosed()
{
    UWorld* World = GetWorld();
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    if (PC)
    {
        CloseServerUI(PC);
    }
    else if (ActiveServerWidget)
    {
        ActiveServerWidget->OnServerClosed.RemoveAll(this);
        ActiveServerWidget->OnConnectClicked.RemoveAll(this);
        ActiveServerWidget->RemoveFromParent();
        ActiveServerWidget = nullptr;
    }
}

void AInteractableZone::HandleAnswerValidated(bool bCorrect)
{
    UWorld* World = GetWorld();
    if (!World) return;
    APlayerController* PC = World->GetFirstPlayerController();
    if (!PC || !PC->GetPawn()) return;
    if (ABryceCharacter* BC = Cast<ABryceCharacter>(PC->GetPawn()))
    {
        BC->OnPuzzleAnswerValidated(bCorrect);
    }
}

void AInteractableZone::HandleForceCloseComputer()
{
    UWorld* World = GetWorld();
    if (!World) return;
    APlayerController* PC = World->GetFirstPlayerController();
    if (!PC) return;
    if (ActiveWidget)
    {
        CloseUI(PC);
    }
    if (ActiveServerWidget)
    {
        CloseServerUI(PC);
    }
}

// DEBUG
void AInteractableZone::BeginPlay()
{
    Super::BeginPlay();
    
    ApplyHighlightVisuals(false, DefaultHighlightColor);
    RefreshTutorialPresentation();

    if (!TriggerBox) return;
    
    TriggerBox->UpdateOverlaps();
    TArray<AActor*> Overlaps;
    TriggerBox->GetOverlappingActors(Overlaps, ACharacter::StaticClass());

    for (AActor* A : Overlaps)
    {
        if (ACharacter* Char = Cast<ACharacter>(A))
        {
            if (APlayerController* PC = Cast<APlayerController>(Char->GetController()))
            {
                RefreshTutorialPresentation();
                TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);


                EnableInput(PC);
                if (InputComponent)
                {
                    // Avoid stacking duplicate bindings when PIE starts while already overlapping.
                    InputComponent->ClearActionBindings();
                    InputComponent->BindAction("Interact", IE_Pressed, this, &AInteractableZone::OnInteract);
                    SCREEN("Zone: bound Interact=E (BeginPlay overlap)", FColor::Green);
                }
                break;
            }
        }
    }
}

