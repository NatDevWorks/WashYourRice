#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Framework/Commands/InputChord.h"
#include "SettingsPanelWidget.generated.h"

class UButton;
class UComboBoxString;
class UHorizontalBox;
class UInputKeySelector;
class USlider;
class UVerticalBox;
class UTextBlock;
class USoundClass;
class USoundMix;

UCLASS(Abstract)
class POC_API USettingsPanelWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UComboBoxString* getResolutionDropdown() const
	{
		return ResolutionDropdown;
	}

	UComboBoxString* getWindowModeDropdown() const
	{
		return WindowModeDropdown;
	}

	UComboBoxString* getQualityDrop() const
	{
		return QualityDropdown;
	}

	USlider* getBrightnessSlider() const
	{
		return BrightnessSlider;
	}

	USlider* getVolumeSlider() const
	{
		return VolumeSlider;
	}

	UButton* getResetDefaultButton() const
	{
		return Btn_ResetDefault;
	}
	
protected:
	UPROPERTY(meta = (BindWidget))
	UVerticalBox* SettingsContentHost = nullptr;

	UPROPERTY(meta = (BindWidget))
	UHorizontalBox* SettingsFooterHost = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	USoundMix* MasterSoundMix = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	USoundClass* MasterSoundClass = nullptr;

	virtual void NativeConstruct() override;
	virtual void BuildSharedSettingsPanel();

	virtual void ApplyBrightnessSetting(float Value);
	virtual void ApplyVolumeSetting(float Value);

	FInputChord GetCurrentActionChord(FName ActionName) const;
	void ApplyActionRebind(FName ActionName, const FInputChord& SelectedKey);
	void ResetKeybindsToDefault();
	void RefreshRuntimeInputHints();

	UFUNCTION()
	void OnSharedResolutionChanged(FString Sel, ESelectInfo::Type Type);

	UFUNCTION()
	void OnSharedWindowModeChanged(FString Sel, ESelectInfo::Type Type);

	UFUNCTION()
	void OnSharedQualityChanged(FString Sel, ESelectInfo::Type Type);

	UFUNCTION()
	void OnSharedBrightnessChanged(float Value);

	UFUNCTION()
	void OnSharedVolumeChanged(float Value);

	UFUNCTION()
	void OnSharedResetDefault();

	UFUNCTION()
	void OnInteractKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnPhoneKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnInventoryKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnMoveForwardKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnMoveBackKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnMoveLeftKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnMoveRightKeySelected(FInputChord SelectedKey);

	/*
	UPROPERTY(meta = (BindWidget))
	UTextBlock* SettingsTitle = nullptr;
	*/
	
	UPROPERTY(Transient)
	UComboBoxString* ResolutionDropdown = nullptr;

	UPROPERTY(Transient)
	UComboBoxString* WindowModeDropdown = nullptr;

	UPROPERTY(Transient)
	UComboBoxString* QualityDropdown = nullptr;

	UPROPERTY(Transient)
	USlider* BrightnessSlider = nullptr;

	UPROPERTY(Transient)
	USlider* VolumeSlider = nullptr;

	UPROPERTY(Transient)
	UButton* Btn_ResetDefault = nullptr;

	bool bSyncingSharedSettings = false;
};
