#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"

ASplashGameMode::ASplashGameMode()
{
    // ✅ Use LoadClass instead of ConstructorHelpers
    SplashWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/WBP_SplashScreen.WBP_SplashScreen_C")
    );

    if (SplashWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("✅ Successfully loaded SplashScreen widget class!"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("❌ Failed to load SplashScreen widget class at path!"));
    }

    DefaultPawnClass = nullptr;
    PlayerControllerClass = APlayerController::StaticClass();
}


void ASplashGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning, TEXT("SplashGameMode::BeginPlay triggered"));

    // ✅ Get the player controller
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
    {
        UE_LOG(LogTemp, Error, TEXT("No PlayerController found!"));
        return;
    }

    // ✅ Use PlayerController as the widget owner
    if (SplashWidgetClass)
    {
        UUserWidget* SplashWidget = CreateWidget<UUserWidget>(PC, SplashWidgetClass);
        if (SplashWidget)
        {
            SplashWidget->AddToViewport();

            // Optional: let mouse/UI input work
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeUIOnly());

            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("Splash Widget Added to Viewport"));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to create splash widget"));
        }
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("SplashWidgetClass is null! Check the asset path."));
    }

    // ⏱ Wait 3 seconds, then open the title screen
    FTimerHandle SplashTimerHandle;
    GetWorldTimerManager().SetTimer(
        SplashTimerHandle,
        this,
        &ASplashGameMode::GoToTitleScreen,
        3.0f,
        false
    );
}

void ASplashGameMode::GoToTitleScreen()
{
    UE_LOG(LogTemp, Warning, TEXT("Transitioning to Title Screen..."));
    UGameplayStatics::OpenLevel(this, FName("/Game/Maps/TitleScreen"));
}
