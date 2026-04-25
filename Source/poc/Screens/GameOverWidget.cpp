#include "GameOverWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "poc/BryceCharacter.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "poc/UI/UIResponsiveUtils.h"
#include "poc/Audio/PocAudioUtils.h"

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

	ResolveTextWidgets();
	RefreshGameOverText();

	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UGameOverWidget::ResolveTextWidgets()
{
	if (!WidgetTree)
	{
		return;
	}

	auto FindTextBlock = [this](std::initializer_list<const TCHAR*> CandidateNames) -> UTextBlock*
	{
		for (const TCHAR* CandidateName : CandidateNames)
		{
			if (UTextBlock* Found = Cast<UTextBlock>(GetWidgetFromName(FName(CandidateName))))
			{
				return Found;
			}
		}

		return nullptr;
	};

	if (!Txt_GameOverTitle)
	{
		Txt_GameOverTitle = FindTextBlock({ TEXT("Txt_GameOverTitle"), TEXT("GameOverTitle"), TEXT("TitleText"), TEXT("Txt_Title") });
	}

	if (!Txt_GameOverMessage)
	{
		Txt_GameOverMessage = FindTextBlock({ TEXT("Txt_GameOverMessage"), TEXT("GameOverMessage"), TEXT("MessageText"), TEXT("Txt_Message") });
	}

	if (!Txt_GameOverCombined)
	{
		Txt_GameOverCombined = FindTextBlock({ TEXT("Txt_GameOverCombined"), TEXT("GameOverCombined"), TEXT("CombinedText"), TEXT("Txt_GameOverText"), TEXT("GameOverText") });
	}
}

void UGameOverWidget::RefreshGameOverText()
{
	if (Txt_GameOverTitle)
	{
		Txt_GameOverTitle->SetText(GameOverTitleText);
	}

	if (Txt_GameOverMessage)
	{
		Txt_GameOverMessage->SetText(GameOverMessageText);
	}

	if (Txt_GameOverCombined)
	{
		const bool bHasMessage = !GameOverMessageText.IsEmpty();
		Txt_GameOverCombined->SetText(
			bHasMessage
				? FText::FromString(FString::Printf(TEXT("%s - %s"), *GameOverTitleText.ToString(), *GameOverMessageText.ToString()))
				: GameOverTitleText
		);
	}
}

void UGameOverWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18);
}

void UGameOverWidget::PlayBtnClick()
{
	if (BtnClickSound && !PocAudioUtils::IsMasterVolumeMuted())
	{
		UGameplayStatics::PlaySound2D(GetWorld(), BtnClickSound, PocAudioUtils::ScaleByMasterVolume(1.0f));
	}
}

void UGameOverWidget::OnRestartClicked()
{
	PlayBtnClick();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			const ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
			Flow->bStartWithTutorial = Bryce && Bryce->IsTutorialActive();
		}
	}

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

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			Flow->AbortToTitle(GetWorld());
			return;
		}
	}

	UGameplayStatics::OpenLevel(
		this,
		MainMenuLevelName
	);
}

void UGameOverWidget::SetGameOverText(const FText& InTitle, const FText& InMessage)
{
	GameOverTitleText = InTitle.IsEmpty() ? FText::FromString(TEXT("Game Over")) : InTitle;
	GameOverMessageText = InMessage;
	ResolveTextWidgets();
	RefreshGameOverText();
}