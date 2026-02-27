#include "GameOverWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"

void UGameOverWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_RestartButton)
	{
		Btn_RestartButton->OnClicked.AddDynamic(
			this,
			&UGameOverWidget::OnRestartClicked
		);
	}

	if (Btn_MainMenuButton)
	{
		Btn_MainMenuButton->OnClicked.AddDynamic(
			this,
			&UGameOverWidget::OnMainMenuClicked
		);
	}
}

void UGameOverWidget::PlayBtnClick()
{
	if (BtnClickSound)
	{
		UGameplayStatics::PlaySound2D(GetWorld(), BtnClickSound);
	}
}

void UGameOverWidget::OnRestartClicked()
{
	PlayBtnClick();

	const FString CurrentLevel =
		UGameplayStatics::GetCurrentLevelName(this, true);

	UGameplayStatics::OpenLevel(
		this,
		FName(*CurrentLevel)
	);
}

void UGameOverWidget::OnMainMenuClicked()
{
	PlayBtnClick();

	UGameplayStatics::OpenLevel(
		this,
		MainMenuLevelName
	);
}