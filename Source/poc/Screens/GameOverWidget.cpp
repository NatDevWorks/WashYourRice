#include "GameOverWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "poc/UI/UIResponsiveUtils.h"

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

	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UGameOverWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18);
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