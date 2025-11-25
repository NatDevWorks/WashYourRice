// Handles title screen logic: loads UI, shows widget, binds exit button.

#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Components/Button.h"
#include "TitleWidget.h"

ATitleGameMode::ATitleGameMode() {
    // Loads the title screen widget Blueprint class so it can be
    // created when the level begins.
    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_TitleScreen.WBP_TitleScreen_C")
    );

    // Prevents a pawn from spawning on the title screen.
    DefaultPawnClass = nullptr;

    // Ensures a controller exists for UI interaction.
    PlayerControllerClass = APlayerController::StaticClass();
}

/* Runs when the title level begins play.
   Creates the widget, shows it, activates UI-only input,
   and binds the exit button event if the widget contains it. */
void ATitleGameMode::BeginPlay() {
    Super::BeginPlay();

    // Finds the player controller so the widget can own input.
    APlayerController* PC = GetWorld()
        ->GetFirstPlayerController();
    if (!PC || !TitleWidgetClass) return;

    // Creates the title widget instance.
    CreatedTitleWidget = CreateWidget<UUserWidget>(
        PC, TitleWidgetClass
    );
    if (!CreatedTitleWidget) return;

    // Shows the widget on screen.
    CreatedTitleWidget->AddToViewport();
    PC->bShowMouseCursor = true;           // Enable cursor.
    PC->SetInputMode(FInputModeUIOnly());  // UI-only input.

    // Attempts to access buttons from the widget.
    if (UTitleWidget* TW = Cast<UTitleWidget>(
        CreatedTitleWidget
    )) {
        // Binds the exit button click event if it exists.
        if (TW->btn_exit) {
            TW->btn_exit->OnClicked.AddDynamic(
                this,
                &ATitleGameMode::OnExitButtonClicked
            );
        }
    }
}

/* Called when the exit button is pressed.
   Hides the SettingsWindow if the widget contains it. */
void ATitleGameMode::OnExitButtonClicked() {
    if (!CreatedTitleWidget) return;

    // Casts to access widget elements like SettingsWindow.
    if (UTitleWidget* TW = Cast<UTitleWidget>(
        CreatedTitleWidget
    )) {
        if (TW->SettingsWindow) {
            // Collapses the entire settings window UI.
            TW->SettingsWindow->SetVisibility(
                ESlateVisibility::Collapsed
            );
        }
    }
}
