#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"

ASplashGameMode::ASplashGameMode() {
    SplashWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_SplashScreen.WBP_SplashScreen_C")
    );
    DefaultPawnClass = nullptr;
    PlayerControllerClass = APlayerController::StaticClass();
}
void ASplashGameMode::BeginPlay() {
    Super::BeginPlay();
    
    APlayerController* PC = GetWorld()
        ->GetFirstPlayerController();
    if (!PC) return;
    if (SplashWidgetClass) {
        UUserWidget* W = CreateWidget<UUserWidget>(
            PC, SplashWidgetClass
        );
        if (W) {
            W->AddToViewport();
            PC->SetInputMode(FInputModeUIOnly());
            PC->bShowMouseCursor = false;
        }
    }
    
    FTimerHandle H;
    GetWorldTimerManager().SetTimer(
        H, this, &ASplashGameMode::GoToTitleScreen,
        3.0f, false
    );
}

void ASplashGameMode::GoToTitleScreen() {
    UGameplayStatics::OpenLevel(
        this, FName("/Game/Maps/TitleScreen")
    );
}
