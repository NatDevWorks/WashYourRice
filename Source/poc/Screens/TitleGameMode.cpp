#include "TitleGameMode.h"           // Includes this game mode's header.
#include "Blueprint/UserWidget.h"    // Needed for creating widgets.
#include "Kismet/GameplayStatics.h"  // General gameplay utilities.
#include "TitleWidget.h"             // Widget class used for the title UI.

/* Loads the widget class and sets default game mode values. */
ATitleGameMode::ATitleGameMode()
{
    /* Loads the widget blueprint class from the specified path so it
       can be created at runtime. */
    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_TitleScreen.WBP_TitleScreen_C")
    );

    /* Disables pawn spawning for this screen. */
    DefaultPawnClass = nullptr;

    /* Ensures a controller exists for UI interaction. */
    PlayerControllerClass =
        APlayerController::StaticClass();

    /* Confirms the constructor executed. */
    UE_LOG(LogTemp, Error,
        TEXT("[TitleGameMode] Constructor ran"));
}

/* Creates and displays the title widget when the level begins. */
void ATitleGameMode::BeginPlay()
{
    /* Calls the base BeginPlay implementation. */
    Super::BeginPlay();

    /* Logs that BeginPlay was executed. */
    UE_LOG(LogTemp, Error,
        TEXT("[TitleGameMode] BeginPlay called"));

    /* Retrieves the first player controller for ownership of the UI. */
    APlayerController* PC =
        GetWorld()->GetFirstPlayerController();

    /* Ensures both the controller and widget class exist. */
    if (!PC || !TitleWidgetClass) {
        return;
    }

    /* Creates an instance of the title widget. */
    CreatedTitleWidget = CreateWidget<UUserWidget>(
        PC,
        TitleWidgetClass
    );

    /* Ensures the widget instantiated successfully. */
    if (!CreatedTitleWidget) {
        return;
    }

    /* Logs the created widget's class name. */
    UE_LOG(LogTemp, Error,
        TEXT("[TitleGameMode] Widget created: %s"),
        *CreatedTitleWidget->GetClass()->GetName());

    /* Confirms that the widget instance is of type UTitleWidget. */
    if (UTitleWidget* TW =
        Cast<UTitleWidget>(CreatedTitleWidget)) {

        UE_LOG(LogTemp, Error,
            TEXT("[TitleGameMode] Widget is UTitleWidget"));
    }

    /* Adds the widget to the viewport so it appears on screen. */
    CreatedTitleWidget->AddToViewport();

    /* Shows the mouse cursor for UI navigation. */
    PC->bShowMouseCursor = true;

    /* Sets input mode so all input is routed to the widget. */
    PC->SetInputMode(FInputModeUIOnly());
}
