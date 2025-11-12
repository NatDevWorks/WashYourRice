#include "TitleWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (StartButton)
        StartButton->OnClicked.AddDynamic(this, &UTitleWidget::OnStartGameClicked);

    if (QuitButton)
        QuitButton->OnClicked.AddDynamic(this, &UTitleWidget::OnQuitClicked);
}

void UTitleWidget::OnStartGameClicked()
{
    UGameplayStatics::OpenLevel(this, FName("MainLevel"));
}

void UTitleWidget::OnQuitClicked()
{
    UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}
