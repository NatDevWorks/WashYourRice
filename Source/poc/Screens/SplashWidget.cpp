#include "SplashWidget.h"
#include "Kismet/GameplayStatics.h"

void USplashWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // Starts a timer when the splash widget is constructed.
    // After DisplayTime seconds, it will call GoToTitleScreen().
    GetWorld()->GetTimerManager().SetTimer(
        SplashTimerHandle,                 // The timer handle used to control the timer
        this,                              // The object that owns the callback function
        &USplashWidget::GoToTitleScreen,   // Function to call when the timer expires
        DisplayTime,                       // Duration the splash screen stays visible
        false                              // false = do not loop, run only once
    );
}

void USplashWidget::GoToTitleScreen()
{
    // Opens the level named "TitleScreen" after the splash timer finishes.
    UGameplayStatics::OpenLevel(this, FName("TitleScreen"));
}
