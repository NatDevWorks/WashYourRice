#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"

ASplashGameMode::ASplashGameMode() {
    // Loads the splash screen widget Blueprint class so it can be
    // created at BeginPlay and displayed immediately.
    SplashWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_SplashScreen.WBP_SplashScreen_C")
    );

    // Prevents spawning a player pawn during the splash screen.
    DefaultPawnClass = nullptr;

    // Ensures the player can interact only with UI widgets.
    PlayerControllerClass = APlayerController::StaticClass();
}

/* Called when the splash level begins play.
   Creates the splash widget, shows it, locks controls to UI,
   and starts a timer that later switches to the title screen. */
void ASplashGameMode::BeginPlay() {
    Super::BeginPlay();

    // Gets the player controller so the widget has an owner.
    APlayerController* PC = GetWorld()
        ->GetFirstPlayerController();
    if (!PC) return;

    // Creates and displays the splash widget.
    if (SplashWidgetClass) {
        UUserWidget* W = CreateWidget<UUserWidget>(
            PC, SplashWidgetClass
        );
        if (W) {
            W->AddToViewport();           // Shows the splash UI.
            PC->SetInputMode(FInputModeUIOnly()); // UI only input.
            PC->bShowMouseCursor = false; // No cursor needed here.
        }
    }

    // Starts a timer to auto-transition after 3 seconds.
    FTimerHandle H;
    GetWorldTimerManager().SetTimer(
        H, this, &ASplashGameMode::GoToTitleScreen,
        3.0f, false
    );
}

/* Called when the splash timer completes.
   Loads the TitleScreen map and continues the game's flow. */
void ASplashGameMode::GoToTitleScreen() {
    UGameplayStatics::OpenLevel(
        this, FName("/Game/Maps/TitleScreen")
    );
}
