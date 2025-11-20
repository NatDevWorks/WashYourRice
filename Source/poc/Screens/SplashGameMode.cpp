#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"

ASplashGameMode::ASplashGameMode()
{
    // Loads the Splash Screen widget Blueprint class at runtime.
    // The asset path points to WBP_SplashScreen's generated class.
    SplashWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/WBP_SplashScreen.WBP_SplashScreen_C")
    );

    // Logs whether the widget class was successfully loaded.
    if (SplashWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("Successfully loaded SplashScreen widget class!"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to load SplashScreen widget class at path!"));
    }

    // Prevents a pawn from being spawned for the splash screen level.
    DefaultPawnClass = nullptr;

    // Uses a basic player controller so UI can function.
    PlayerControllerClass = APlayerController::StaticClass();
}

void ASplashGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Logs when the splash game mode begins play.
    UE_LOG(LogTemp, Warning, TEXT("SplashGameMode::BeginPlay triggered"));

    // Gets the first player controller to own and display the widget.
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
    {
        UE_LOG(LogTemp, Error, TEXT("No PlayerController found!"));
        return;
    }

    // Creates and displays the splash widget if the class was loaded.
    if (SplashWidgetClass)
    {
        UUserWidget* SplashWidget = CreateWidget<UUserWidget>(PC, SplashWidgetClass);

        if (SplashWidget)
        {
            // Adds the splash widget to the screen so it becomes visible.
            SplashWidget->AddToViewport();

            // Allows UI-only input while the splash screen is visible.
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeUIOnly());

            // On-screen debug confirmation that the widget was added.
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("Splash Widget Added to Viewport"));
        }
        else
        {
            // Logs failure to create the widget instance.
            UE_LOG(LogTemp, Error, TEXT("Failed to create splash widget"));
        }
    }
    else
    {
        // Logs if the widget class could not be loaded in the constructor.
        UE_LOG(LogTemp, Error, TEXT("SplashWidgetClass is null! Check the asset path."));
    }

    // Starts a timer that will call GoToTitleScreen() after 3 seconds.
    // Used to automatically transition from splash screen to title screen.
    FTimerHandle SplashTimerHandle;
    GetWorldTimerManager().SetTimer(
        SplashTimerHandle,                  // Handle for timer control
        this,                               // Object that receives the callback
        &ASplashGameMode::GoToTitleScreen,  // Function to call when timer expires
        3.0f,                               // Duration before the title screen loads
        false                               // false = do not repeat
    );
}

void ASplashGameMode::GoToTitleScreen()
{
    // Logs the transition event.
    UE_LOG(LogTemp, Warning, TEXT("Transitioning to Title Screen..."));

    // Loads the TitleScreen level when the splash timer completes.
    UGameplayStatics::OpenLevel(this, FName("/Game/Maps/TitleScreen"));
}
