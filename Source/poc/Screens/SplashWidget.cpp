#include "SplashWidget.h"
#include "Kismet/GameplayStatics.h"

/* Runs when the splash widget is created. Starts a timer that
   will load the title screen after DisplayTime seconds. */
void USplashWidget::NativeConstruct() {
    Super::NativeConstruct();

    GetWorld()->GetTimerManager().SetTimer(
        SplashTimerHandle, this,
        &USplashWidget::GoToTitleScreen,
        DisplayTime, false
    );
}

/* Loads the TitleScreen map once the splash timer ends. */
void USplashWidget::GoToTitleScreen() {
    UGameplayStatics::OpenLevel(
        this, FName("TitleScreen")
    );
}
``