// PauseMenuWidget.h

#pragma once

#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "poc/Audio/PocAudioUtils.h"
#include "CoreMinimal.h"
#include "SettingsPanelWidget.h"
#include "PauseMenuWidget.generated.h"

class UButton;
class UOverlay;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPauseMenuEvent);

UCLASS()
class POC_API UPauseMenuWidget : public USettingsPanelWidget
{
	GENERATED_BODY()

public:
	void Init(FName InMainMenuLevel);

	UPROPERTY(BlueprintAssignable)
	FPauseMenuEvent OnResumeRequested;

	UFUNCTION()
	void OnWindowModeChanged(FString Sel, ESelectInfo::Type Type);

	UFUNCTION()
	void OnQualityChanged(FString Sel, ESelectInfo::Type Type);
	
	UFUNCTION()
	void OnResolutionChanged(FString Sel, ESelectInfo::Type Type);
	
	UFUNCTION()
	void OnBrightnessChanged(float Value);

	UFUNCTION()
	void OnVolumeChanged(float Value);

	UFUNCTION()
	void OnResetDefault();
	
	void PopulateGraphicsOptions();
	void ApplySavedGraphicsValuesToUI();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void ApplyBrightnessSetting(float Value) override;

	UPROPERTY(meta = (BindWidget)) UOverlay* PauseOverlay = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Resume = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Restart = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Settings = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Quit = nullptr;

	UPROPERTY(meta = (BindWidget)) UOverlay* SettingsOverlay = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Back = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

	//font changes
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Text = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TextBlock = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Exit = nullptr;

private:
	FName MainMenuLevelName;

	void PlayBtnClick()
	{
		if (BtnClickSound && !PocAudioUtils::IsMasterVolumeMuted())
		{
			UGameplayStatics::PlaySound2D(GetWorld(), BtnClickSound, PocAudioUtils::ScaleByMasterVolume(1.0f));
		}
	}

	UFUNCTION() void OnResumeClicked();
	UFUNCTION() void OnRestartClicked();
	UFUNCTION() void OnSettingsClicked();
	UFUNCTION() void OnBackClicked();
	UFUNCTION() void OnQuitClicked();
	void ClearPauseVisualOverrides() const;
};
