#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

ATitleGameMode::ATitleGameMode()
{
    // Load the Title Screen widget dynamically (runtime-safe)
    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/WBP_TitleScreen.WBP_TitleScreen_C") // ✅ exact path
    );

    if (TitleWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("✅ Loaded TitleScreen widget class successfully!"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("❌ Failed to load TitleScreen widget class! Check path."));
    }

    DefaultPawnClass = nullptr;
    PlayerControllerClass = APlayerController::StaticClass();
}

void ATitleGameMode::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC && TitleWidgetClass)
    {
        UUserWidget* TitleWidget = CreateWidget<UUserWidget>(PC, TitleWidgetClass);
        if (TitleWidget)
        {
            TitleWidget->AddToViewport();
            PC->bShowMouseCursor = true;
            PC->SetInputMode(FInputModeUIOnly());

            UE_LOG(LogTemp, Warning, TEXT("✅ Title Screen widget added to viewport"));
        }
    }
}
