#pragma once

#include "CoreMinimal.h"
#include "SettingsPanelWidget.h"
#include "Sound/SoundBase.h"
#include "TitleWidget.generated.h"

class UButton;
class UWidget;
class UCanvasPanel;
class UTextBlock;
class UComboBoxString;
class USlider;

UCLASS()
class POC_API UTitleWidget : public USettingsPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry,
		float InDeltaTime) override;
	virtual void ApplyBrightnessSetting(float Value) override;

	UFUNCTION() void OnExitClicked();
	UFUNCTION() void OnExitSettingsClicked();
	UFUNCTION() void OnNewGameClicked();
	UFUNCTION() void OnLoadGameClicked();
	UFUNCTION() void OnSettingsClicked();

	UFUNCTION() void OnResolutionChanged(
		FString SelectedItem,
		ESelectInfo::Type SelectionType);

	UFUNCTION() void OnWindowModeChanged(
		FString Sel,
		ESelectInfo::Type Type);

	UFUNCTION() void OnQualityChanged(
		FString Sel,
		ESelectInfo::Type Type);

	UFUNCTION() void OnBrightnessChanged(float Value);
	UFUNCTION() void OnVolumeChanged(float Value);
	UFUNCTION() void OnResetDefault();

	UFUNCTION() void OnDifficultyBack();
	UFUNCTION() void OnTutorialClicked();
	UFUNCTION() void OnDifficultyEasy();
	UFUNCTION() void OnDifficultyNormal();
	UFUNCTION() void OnDifficultyHard();

	void PlayBtnClick();
	void PopulateGraphicsOptions();
	void ApplySavedGraphicsValuesToUI();

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UWidget* SettingsOverlay = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UWidget* DifficultyOverlay = nullptr;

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
	UButton* Btn_Easy = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Normal = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Hard = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_DifficultyBack = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_Tutorial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* MenuMusicSound;

	UAudioComponent* MenuMusicComponent;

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