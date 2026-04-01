#pragma once

#include "Sound/SoundBase.h"
#include "CoreMinimal.h"
#include "SettingsPanelWidget.h"
#include "Components/Widget.h"
#include "TitleWidget.generated.h"

class UButton;
class UWidget;
class UCanvasPanel;
class UTextBlock;

UCLASS()
class POC_API UTitleWidget : public USettingsPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	using USettingsPanelWidget::ResolutionDropdown;
	using USettingsPanelWidget::WindowModeDropdown;
	using USettingsPanelWidget::BrightnessSlider;
	using USettingsPanelWidget::VolumeSlider;
	using USettingsPanelWidget::Btn_ResetDefault;
	
	UFUNCTION() void OnResetDefault();
	UFUNCTION() void OnExitClicked();
	UFUNCTION() void OnExitSettingsClicked();
	UFUNCTION() void OnNewGameClicked();
	UFUNCTION() void OnLoadGameClicked();
	UFUNCTION() void OnSettingsClicked();

	UFUNCTION() void OnDifficultyBack();
	UFUNCTION() void OnTutorialClicked();
	UFUNCTION() void OnDifficultyEasy();
	UFUNCTION() void OnDifficultyNormal();
	UFUNCTION() void OnDifficultyHard();

	void PlayBtnClick();
	
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UWidget* DifficultyOverlay = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Easy = nullptr;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Normal = nullptr;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Hard = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_DifficultyBack = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Tutorial = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* NewGameButton = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* LoadGameButton = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* SettingGameButton = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* ExitGameButton = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Exit = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UWidget* SettingsOverlay = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

	//Text blocks with new fonts
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	UTextBlock* LoadGameText = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	UTextBlock* NewGameText = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	UTextBlock* SettingGameText = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	UTextBlock* ExitGameText = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	UTextBlock* Exit = nullptr;

private:
	void EnsureNoticeUI();
	void ShowNotice(const FString& Message);

	UFUNCTION()
	void OnNoticeOkClicked();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> NoticeLayer = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UButton> NoticeOkButton = nullptr;
};
