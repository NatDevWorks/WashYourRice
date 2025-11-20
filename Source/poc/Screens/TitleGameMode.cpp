#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

ATitleGameMode::ATitleGameMode()
{
    // Dynamically loads the Title Screen widget class at runtime.
    // The path refers to the generated Blueprint class for WBP_TitleScreen.
    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/WBP_TitleScreen.WBP_TitleScreen_C")
    );

    // Logs whether the widget was successfully loaded.
    if (TitleWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("Loaded TitleScreen widget class successfully!"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to load TitleScreen widget class! Check path."));
    }

    // Removes the default pawn so the player doesn't spawn into the world.
    DefaultPawnClass = nullptr;

    // Sets the player controller class to a standard controller for UI interaction.
    PlayerControllerClass = APlayerController::StaticClass();
}

void ATitleGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Retrieves the first player controller in the game world.
    APlayerController* PC = GetWorld()->GetFirstPlayerController();

    // Ensures a valid player controller and a valid widget class before creating the widget.
    if (PC && TitleWidgetClass)
    {
        // Creates an instance of the Title Screen widget for the player controller.
        UUserWidget* TitleWidget = CreateWidget<UUserWidget>(PC, TitleWidgetClass);

        // Adds the widget to the viewport when successfully created.
        if (TitleWidget)
        {
            TitleWidget->AddToViewport();

            // Shows the mouse cursor so the user can interact with the UI.
            PC->bShowMouseCursor = true;

            // Sets input mode to UI-only to disable world movement and allow menu navigation.
            PC->SetInputMode(FInputModeUIOnly());

            UE_LOG(LogTemp, Warning, TEXT("Title Screen widget added to viewport"));
        }
    }
}
