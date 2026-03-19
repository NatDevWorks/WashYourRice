#include "DevMenuWidget.h"

#include "poc/BryceCharacter.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

bool UDevMenuWidget::Initialize()
{
	const bool bResult = Super::Initialize();

	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleCloseClicked);
	}

	if (Btn_TriggerGameOver)
	{
		Btn_TriggerGameOver->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTriggerGameOverClicked);
	}

	if (Btn_TimerZero)
	{
		Btn_TimerZero->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTimerZeroClicked);
	}

	if (Btn_PauseTimer)
	{
		Btn_PauseTimer->OnClicked.AddDynamic(this, &UDevMenuWidget::HandlePauseTimerClicked);
	}

	if (Btn_ResumeTimer)
	{
		Btn_ResumeTimer->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleResumeTimerClicked);
	}

	if (Btn_ToggleNoclip)
	{
		Btn_ToggleNoclip->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleToggleNoclipClicked);
	}

	return bResult;
}

FReply UDevMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey PressedKey = InKeyEvent.GetKey();

	if (PressedKey == EKeys::Escape)
	{
		HandleCloseClicked();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UDevMenuWidget::SetStatusText(const FText& InText)
{
	if (Txt_Status)
	{
		Txt_Status->SetText(InText);
	}
}

void UDevMenuWidget::HandleCloseClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("HandleCloseClicked called"));

	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->CloseDevMenu();
	}
}

void UDevMenuWidget::HandleTriggerGameOverClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevTriggerGameOver();
	}
}

void UDevMenuWidget::HandleTimerZeroClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevSetTimerToZero();
	}
}

void UDevMenuWidget::HandlePauseTimerClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevPauseTimer();
	}
}

void UDevMenuWidget::HandleResumeTimerClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevResumeTimer();
	}
}

void UDevMenuWidget::HandleToggleNoclipClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevToggleNoclip();
	}
}