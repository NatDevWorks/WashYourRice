// PauseMenuWidget.h

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

#include "PauseMenuWidget.generated.h"

class UButton;
class UOverlay;
class UComboBoxString;
class USlider;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPauseMenuEvent);

UCLASS()
class POC_API UPauseMenuWidget : public UUserWidget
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

	void PopulateGraphicsOptions();
	void ApplySavedGraphicsValuesToUI();

	UPROPERTY(meta = (BindWidget))
	UComboBoxString* WindowModeDropdown;

	UPROPERTY(meta = (BindWidget))
	UComboBoxString* QualityDropdown;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget)) UOverlay* PauseOverlay = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Resume = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Restart = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Settings = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Quit = nullptr;

	UPROPERTY(meta = (BindWidget)) UOverlay* SettingsOverlay = nullptr;
	UPROPERTY(meta = (BindWidget)) UButton* Btn_Back = nullptr;

	UPROPERTY(meta = (BindWidgetOptional)) UComboBoxString* ResolutionDropdown = nullptr;
	UPROPERTY(meta = (BindWidgetOptional)) USlider* BrightnessSlider = nullptr;
	UPROPERTY(meta = (BindWidgetOptional)) USlider* VolumeSlider = nullptr;
	UPROPERTY(meta = (BindWidgetOptional)) UButton* Btn_ResetDefault = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

private:
	FName MainMenuLevelName;

	void PlayBtnClick()
	{
		if (BtnClickSound)
		{
			UGameplayStatics::PlaySound2D(GetWorld(), BtnClickSound);
		}
	}

	UFUNCTION() void OnResumeClicked();
	UFUNCTION() void OnRestartClicked();
	UFUNCTION() void OnSettingsClicked();
	UFUNCTION() void OnBackClicked();
	UFUNCTION() void OnQuitClicked();

	UFUNCTION() void OnResolutionChanged(FString Sel, ESelectInfo::Type Type);
	UFUNCTION() void OnBrightnessChanged(float V);
	UFUNCTION() void OnVolumeChanged(float V);
	UFUNCTION() void OnResetDefault();
};