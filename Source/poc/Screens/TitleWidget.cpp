#include "TitleWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (NewGameButton)
        NewGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnNewGameClicked);

    if (LoadGameButton)
        LoadGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnLoadGameClicked);

    if (SettingGameButton)
        SettingGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnSettingsClicked);

    if (ExitGameButton)
        ExitGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnExitClicked);
}

void UTitleWidget::OnNewGameClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("New Game clicked!"));
}

void UTitleWidget::OnLoadGameClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Load Game clicked!"));
}

void UTitleWidget::OnSettingsClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Settings clicked!"));
}

void UTitleWidget::OnExitClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Exit clicked!"));
}
