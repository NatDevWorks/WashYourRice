#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TitleWidget.h"

ATitleGameMode::ATitleGameMode()
{

    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_TitleScreen.WBP_TitleScreen_C")
    );
    
    DefaultPawnClass = nullptr;
    
    PlayerControllerClass =
        APlayerController::StaticClass();
    
    UE_LOG(LogTemp, Display, TEXT("[TitleGameMode] Constructor ran"));

}

void ATitleGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log,
        TEXT("[TitleGameMode] BeginPlay called"));
    
    APlayerController* PC =
        GetWorld()->GetFirstPlayerController();

    if (!PC || !TitleWidgetClass) {
        return;
    }
    
    CreatedTitleWidget = CreateWidget<UUserWidget>(
        PC,
        TitleWidgetClass
    );
    if (!CreatedTitleWidget) {
        return;
    }


    UE_LOG(LogTemp, Log,
        TEXT("[TitleGameMode] Widget created: %s"),
        *CreatedTitleWidget->GetClass()->GetName());


    if (UTitleWidget* TW =
        Cast<UTitleWidget>(CreatedTitleWidget)) {

        UE_LOG(LogTemp, Log,
            TEXT("[TitleGameMode] Widget is UTitleWidget"));
    }


    CreatedTitleWidget->AddToViewport();


    PC->bShowMouseCursor = true;


    PC->SetInputMode(FInputModeUIOnly());
}
