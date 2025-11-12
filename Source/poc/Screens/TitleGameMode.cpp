#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"

void ATitleGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (TitleWidgetClass)
    {
        TitleWidget = CreateWidget<UUserWidget>(GetWorld(), TitleWidgetClass);
        if (TitleWidget)
            TitleWidget->AddToViewport();
    }
}
