#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "poc/UI/UIResponsiveUtils.h"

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
            PocUIResponsive::ApplyUniformRootScale(W, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
            PocUIResponsive::ApplyTextWrappingToTree(W, 0.45f, 220.f, 760.f, 18);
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
