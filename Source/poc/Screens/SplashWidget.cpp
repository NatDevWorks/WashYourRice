#include "SplashWidget.h"
#include "Kismet/GameplayStatics.h"
#include "poc/UI/UIResponsiveUtils.h"


void USplashWidget::NativeConstruct() {
    Super::NativeConstruct();

    PocUIResponsive::ApplyUniformRootScale(this, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
    PocUIResponsive::ApplyTextWrappingToTree(this, 0.45f, 220.f, 760.f, 18);

    GetWorld()->GetTimerManager().SetTimer(
        SplashTimerHandle, this,
        &USplashWidget::GoToTitleScreen,
        DisplayTime, false
    );
}

void USplashWidget::GoToTitleScreen() {
    UGameplayStatics::OpenLevel(
        this, FName("TitleScreen")
    );
}
