#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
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

protected:
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Close = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TriggerGameOver = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_TimerZero = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_PauseTimer = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ResumeTimer = nullptr;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_ToggleNoclip = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_Status = nullptr;

	UFUNCTION()
	void HandleCloseClicked();

	UFUNCTION()
	void HandleTriggerGameOverClicked();

	UFUNCTION()
	void HandleTimerZeroClicked();

	UFUNCTION()
	void HandlePauseTimerClicked();

	UFUNCTION()
	void HandleResumeTimerClicked();

	UFUNCTION()
	void HandleToggleNoclipClicked();
};