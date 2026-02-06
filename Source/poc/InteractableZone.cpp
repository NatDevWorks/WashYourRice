
#include "InteractableZone.h"

#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "BryceCharacter.h"
#include "ComputerWidget.h"



#define SCREEN(MSG,COL) if(GEngine){ GEngine->AddOnScreenDebugMessage(-1,1.25f,COL,TEXT(MSG)); }

AInteractableZone::AInteractableZone()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    SetRootComponent(TriggerBox);
    TriggerBox->SetBoxExtent(FVector(60.f));
    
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
    PromptText->SetText(FText::FromString(TEXT("Press E.")));
    PromptText->SetTextRenderColor(FColor::Red);   
    PromptText->SetHiddenInGame(true);
    
    PromptText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PromptText->SetGenerateOverlapEvents(false);
}

void AInteractableZone::OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
                                       int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
    if (ACharacter* Char = Cast<ACharacter>(Other))
    {
        if (APlayerController* PC = Cast<APlayerController>(Char->GetController()))
        {
            PromptText->SetHiddenInGame(false);
            
            TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

            EnableInput(PC);
            if (InputComponent)
            {
                InputComponent->BindAction("Interact", IE_Pressed, this, &AInteractableZone::OnInteract);
                SCREEN("Zone: bound Interact=E", FColor::Green);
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

            if (ActiveWidget)
            {
                CloseUI(PC);
            }
            DisableInput(PC);
            
            TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

            SCREEN("Zone: overlap end", FColor::Yellow);
        }
    }
}

void AInteractableZone::OnInteract()
{
    SCREEN("Zone: Interact pressed", FColor::Cyan);

    APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!PC) return;

    if (!ActiveWidget)
    {
        if (!ComputerWidgetClass) { SCREEN("Zone: ComputerWidgetClass NOT set", FColor::Red); return; }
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

    ActiveWidget->AddToViewport(10);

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
    // Run full CloseUI cleanup so OnRequestForceCloseComputer is unbound, SetComputerUIOpen(false)
    // is called, and the sanity bar timer is cleared. Otherwise Tick would keep broadcasting
    // force-close when sanity is low and the bar timer would never clear.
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
    if (!World || !ActiveWidget) return;
    APlayerController* PC = World->GetFirstPlayerController();
    if (PC)
    {
        CloseUI(PC);
    }
}

// DEBUG
void AInteractableZone::BeginPlay()
{
    Super::BeginPlay();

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
                PromptText->SetHiddenInGame(false);
                TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

                EnableInput(PC);
                if (InputComponent)
                {
                    InputComponent->BindAction("Interact", IE_Pressed, this, &AInteractableZone::OnInteract);
                    SCREEN("Zone: bound Interact=E (BeginPlay overlap)", FColor::Green);
                }
                break;
            }
        }
    }
}

