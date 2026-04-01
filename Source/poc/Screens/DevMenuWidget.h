#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "DevMenuWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class POC_API UDevMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	void SetStatusText(const FText& InText);
	void RefreshButtonStates();

	virtual void NativeTick(const FGeometry& MyGeometry,
	float InDeltaTime) override;

	void UpdateTimerText();

protected:
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Close = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TriggerGameOver = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TimerZero = nullptr;
	/*
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_PauseTimer = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ResumeTimer = nullptr;
	*/
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_AddTenSeconds;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_SubtractTenSeconds;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_TimerValue;
	
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ToggleNoclip = nullptr;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_ToggleNoclip = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_ToggleGodMode = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_ToggleGodMode = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_SpawnRadarEnemy = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_SpawnJumpscareEnemy = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_SpawnStalkerEnemy = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_TriggerRiceSpill = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_Status = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ToggleInventory = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TogglePhone = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ToggleFlashlight = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TestSanityDamage = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TestSanityHeal = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TestStartDrain = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TestStopDrain = nullptr;
	/*
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TogglePauseMenu = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ToggleDebugOverlay = nullptr;
	*/

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_GamePaused;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_GameStatus;
	
	UFUNCTION()
	void HandleCloseClicked();

	UFUNCTION()
	void HandleTriggerGameOverClicked();

	UFUNCTION()
	void HandleTimerZeroClicked();
	/*
	UFUNCTION()
	void HandlePauseTimerClicked();

	UFUNCTION()
	void HandleResumeTimerClicked();
	*/
	UFUNCTION()
	void HandleAddTenSecondsClicked();

	UFUNCTION()
	void HandleSubtractTenSecondsClicked();
	
	UFUNCTION()
	void HandleToggleNoclipClicked();

	void UpdateNoclipButtonText(bool bIsNoclipEnabled);
	void UpdateGodModeButtonText(bool bIsGodModeEnabled);

	UFUNCTION()
	void HandleToggleInventoryClicked();

	UFUNCTION()
	void HandleTogglePhoneClicked();

	UFUNCTION()
	void HandleToggleFlashlightClicked();

	UFUNCTION()
	void HandleTestSanityDamageClicked();

	UFUNCTION()
	void HandleTestSanityHealClicked();

	UFUNCTION()
	void HandleTestStartDrainClicked();

	UFUNCTION()
	void HandleTestStopDrainClicked();

	UFUNCTION()
	void HandleToggleGodModeClicked();

	UFUNCTION()
	void HandleSpawnRadarEnemyClicked();

	UFUNCTION()
	void HandleSpawnJumpscareEnemyClicked();

	UFUNCTION()
	void HandleSpawnStalkerEnemyClicked();

	UFUNCTION()
	void HandleTriggerRiceSpillClicked();
	/*
	UFUNCTION()
	void HandleTogglePauseMenuClicked();

	UFUNCTION()
	void HandleToggleDebugOverlayClicked();
	*/

	UFUNCTION()
	void HandleGamePausedClicked();

	void UpdateGamePausedText();
};