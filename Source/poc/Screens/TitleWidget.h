#pragma once

#include "Sound/SoundBase.h"
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "TitleWidget.generated.h"


class UButton;
class UWidget;
class UComboBoxString;
class USlider;
class UCanvasPanel;
class UTextBlock;

UCLASS()
class POC_API UTitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION() void OnExitClicked();
	UFUNCTION() void OnExitSettingsClicked();
	UFUNCTION() void OnNewGameClicked();
	UFUNCTION() void OnLoadGameClicked();
	UFUNCTION() void OnSettingsClicked();
	UFUNCTION() void OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION() void OnBrightnessChanged(float Value);
	UFUNCTION() void OnVolumeChanged(float Value);
	UFUNCTION() void OnResetDefault();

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
	UComboBoxString* ResolutionDropdown = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UWidget* SettingsOverlay = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	USlider* BrightnessSlider = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	USlider* VolumeSlider = nullptr;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UButton* Btn_ResetDefault = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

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
