#include "SplashGameMode.h"
#include "Blueprint/UserWidget.h"

void ASplashGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (SplashWidgetClass)
    {
        SplashWidget = CreateWidget<UUserWidget>(GetWorld(), SplashWidgetClass);
        if (SplashWidget)
            SplashWidget->AddToViewport();
    }
}
