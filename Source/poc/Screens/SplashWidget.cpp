#include "SplashWidget.h"
#include "Kismet/GameplayStatics.h"

void USplashWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // Start timer to switch levels
    GetWorld()->GetTimerManager().SetTimer(
        SplashTimerHandle,
        this,
        &USplashWidget::GoToTitleScreen,
        DisplayTime,
        false
    );
}

void USplashWidget::GoToTitleScreen()
{
    UGameplayStatics::OpenLevel(this, FName("TitleScreen"));
}
