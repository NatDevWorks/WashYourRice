// InteractableZone.cpp
#include "InteractableZone.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "ComputerWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "ComputerWidget.h"

AInteractableZone::AInteractableZone()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetBoxExtent(FVector(100.f, 100.f, 100.f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);

    PromptText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PromptText"));
    PromptText->SetupAttachment(RootComponent);
    PromptText->SetText(FText::FromString(TEXT("Press E.")));
    PromptText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    PromptText->SetWorldSize(40.f);
    PromptText->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
    ShowPrompt(false);

    ComputerWidgetClass = UComputerWidget::StaticClass();
}

void AInteractableZone::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInteractableZone::OnOverlapBegin);
    TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AInteractableZone::OnOverlapEnd);
}

void AInteractableZone::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (OtherActor == PlayerPawn)
    {
        bPlayerOverlapping = true;
        ShowPrompt(true);

        if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
        {
            EnableInput(PC);
            if (InputComponent)
            {
                InputComponent->ClearActionBindings();
                InputComponent->BindAction("Interact", IE_Pressed, this, &AInteractableZone::OnInteract);
            }
        }
    }
}

void AInteractableZone::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (OtherActor == PlayerPawn)
    {
        bPlayerOverlapping = false;
        ShowPrompt(false);

        DisableInput(UGameplayStatics::GetPlayerController(GetWorld(), 0));
        CloseComputerUIIfOpen();
    }
}

void AInteractableZone::OnInteract()
{
    if (!bPlayerOverlapping) return;
    OpenComputerUI();
}

void AInteractableZone::OpenComputerUI()
{
    if (ActiveWidget || !ComputerWidgetClass)
    {
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Red, TEXT("UI already open or class missing"));
        return;
    }

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        ActiveWidget = CreateWidget<UComputerWidget>(PC, ComputerWidgetClass);
        if (!ActiveWidget)
        {
            if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("CreateWidget returned NULL"));
            return;
        }

        ActiveWidget->SetVisibility(ESlateVisibility::Visible);
        ActiveWidget->AddToViewport(/*ZOrder*/ 100);

        FInputModeUIOnly UIOnly;
        UIOnly.SetWidgetToFocus(ActiveWidget->TakeWidget());
        UIOnly.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
        PC->SetInputMode(UIOnly);
        PC->bShowMouseCursor = true;

        ActiveWidget->SetIsFocusable(true);
        ActiveWidget->SetKeyboardFocus();

        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Opened Computer UI (C++)"));
    }
}

void AInteractableZone::CloseComputerUIIfOpen()
{
    if (!ActiveWidget) return;
    ActiveWidget->CloseComputer();
    ActiveWidget = nullptr;
}

void AInteractableZone::ShowPrompt(bool bShow)
{
    if (PromptText)
    {
        PromptText->SetVisibility(bShow);
    }
}
