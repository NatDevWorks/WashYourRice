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

	if (Btn_ToggleInventory)
	{
		Btn_ToggleInventory->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleToggleInventoryClicked);
	}

	if (Btn_TogglePhone)
	{
		Btn_TogglePhone->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTogglePhoneClicked);
	}

	if (Btn_ToggleFlashlight)
	{
		Btn_ToggleFlashlight->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleToggleFlashlightClicked);
	}

	if (Btn_TestSanityDamage)
	{
		Btn_TestSanityDamage->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTestSanityDamageClicked);
	}

	if (Btn_TestSanityHeal)
	{
		Btn_TestSanityHeal->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTestSanityHealClicked);
	}

	if (Btn_TestStartDrain)
	{
		Btn_TestStartDrain->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTestStartDrainClicked);
	}

	if (Btn_TestStopDrain)
	{
		Btn_TestStopDrain->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTestStopDrainClicked);
	}

	if (Btn_ToggleGodMode)
	{
		Btn_ToggleGodMode->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleToggleGodModeClicked);
	}

	if (Btn_SpawnRadarEnemy)
	{
		Btn_SpawnRadarEnemy->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleSpawnRadarEnemyClicked);
	}

	if (Btn_SpawnJumpscareEnemy)
	{
		Btn_SpawnJumpscareEnemy->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleSpawnJumpscareEnemyClicked);
	}

	if (Btn_SpawnStalkerEnemy)
	{
		Btn_SpawnStalkerEnemy->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleSpawnStalkerEnemyClicked);
	}

	RefreshButtonStates();
	/*
	if (Btn_TogglePauseMenu)
	{
		Btn_TogglePauseMenu->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleTogglePauseMenuClicked);
	}

	if (Btn_ToggleDebugOverlay)
	{
		Btn_ToggleDebugOverlay->OnClicked.AddDynamic(this, &UDevMenuWidget::HandleToggleDebugOverlayClicked);
	}
	*/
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

void UDevMenuWidget::RefreshButtonStates()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		UpdateNoclipButtonText(Bryce->IsDevModeEnabled());
		UpdateGodModeButtonText(Bryce->IsGodModeEnabled());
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
		UpdateNoclipButtonText(Bryce->IsDevModeEnabled());
	}
}

void UDevMenuWidget::HandleToggleInventoryClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->ToggleInventory();
	}
}

void UDevMenuWidget::HandleTogglePhoneClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TogglePhone();
	}
}

void UDevMenuWidget::HandleToggleFlashlightClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->ToggleFlashlight();
	}
}

void UDevMenuWidget::HandleTestSanityDamageClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TestSanityDamage();
	}
}

void UDevMenuWidget::HandleTestSanityHealClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TestSanityHeal();
	}
}

void UDevMenuWidget::HandleTestStartDrainClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TestStartDrain();
	}
}

void UDevMenuWidget::HandleTestStopDrainClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TestStopDrain();
	}
}

void UDevMenuWidget::HandleToggleGodModeClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->DevToggleGodMode();
		UpdateGodModeButtonText(Bryce->IsGodModeEnabled());
		SetStatusText(Bryce->IsGodModeEnabled()
			? FText::FromString(TEXT("God Mode enabled"))
			: FText::FromString(TEXT("God Mode disabled")));
	}
}

void UDevMenuWidget::HandleSpawnRadarEnemyClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		SetStatusText(Bryce->DevSpawnRadarEnemy()
			? FText::FromString(TEXT("Spawned Radar enemy"))
			: FText::FromString(TEXT("Failed to spawn Radar enemy")));
	}
}

void UDevMenuWidget::HandleSpawnJumpscareEnemyClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		SetStatusText(Bryce->DevSpawnJumpscareEnemy()
			? FText::FromString(TEXT("Spawned Jumpscare enemy"))
			: FText::FromString(TEXT("Failed to spawn Jumpscare enemy")));
	}
}

void UDevMenuWidget::HandleSpawnStalkerEnemyClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		SetStatusText(Bryce->DevSpawnStalkerEnemy()
			? FText::FromString(TEXT("Spawned Stalker enemy"))
			: FText::FromString(TEXT("Failed to spawn Stalker enemy")));
	}
}
/*
void UDevMenuWidget::HandleTogglePauseMenuClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->TogglePauseMenu();
	}
}

void UDevMenuWidget::HandleToggleDebugOverlayClicked()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Bryce->ToggleDebugOverlay();
	}
}
*/

void UDevMenuWidget::UpdateNoclipButtonText(bool bIsNoclipEnabled)
{
	if (Txt_ToggleNoclip)
	{
		Txt_ToggleNoclip->SetText(bIsNoclipEnabled
			? FText::FromString(TEXT("Reset"))
			: FText::FromString(TEXT("Noclip")));
	}
}
void UDevMenuWidget::UpdateGodModeButtonText(bool bIsGodModeEnabled)
{
	if (Txt_ToggleGodMode)
	{
		Txt_ToggleGodMode->SetText(bIsGodModeEnabled
			? FText::FromString(TEXT("Disable God Mode"))
			: FText::FromString(TEXT("Enable God Mode")));
	}
}
