#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/Widget.h"
#include "TitleWidget.generated.h"

UCLASS()
class POC_API UTitleWidget : public UUserWidget {
    GENERATED_BODY()

public:
    // Exit button exposed in WBP.
    UPROPERTY(meta=(BindWidget))
    UButton* btn_exit;

    // Settings window container.
    UPROPERTY(meta=(BindWidget))
    UBorder* SettingsWindow;

protected:
    // Called when widget builds. Binds all UI callbacks.
    virtual void NativeConstruct() override;

    // Handles "New Game".
    UFUNCTION()
    void OnNewGameClicked();

    // Handles "Load Game".
    UFUNCTION()
    void OnLoadGameClicked();

    // Shows settings UI.
    UFUNCTION()
    void OnSettingsClicked();

    // Handles "Exit Game".
    UFUNCTION()
    void OnExitClicked();

    // Resolution dropdown changed.
    UFUNCTION()
    void OnResolutionChanged(FString Item,
        ESelectInfo::Type Type);

    // Brightness slider changed.
    UFUNCTION()
    void OnBrightnessChanged(float Value);

    // Volume slider changed.
    UFUNCTION()
    void OnVolumeChanged(float Value);

    // Resets all settings to defaults.
    UFUNCTION()
    void OnResetDefault();

private:
    // "New Game" button.
    UPROPERTY(meta=(BindWidget))
    UButton* NewGameButton;

    // "Load Game" button.
    UPROPERTY(meta=(BindWidget))
    UButton* LoadGameButton;

    // Opens settings.
    UPROPERTY(meta=(BindWidget))
    UButton* SettingGameButton;

    // Quits game.
    UPROPERTY(meta=(BindWidget))
    UButton* ExitGameButton;

    // Settings overlay widget.
    UPROPERTY(meta=(BindWidget))
    UWidget* SettingsOverlay;

    // Resolution selector.
    UPROPERTY(meta=(BindWidget))
    UComboBoxString* ResolutionDropdown;

    // Brightness slider.
    UPROPERTY(meta=(BindWidget))
    USlider* BrightnessSlider;

    // Volume slider.
    UPROPERTY(meta=(BindWidget))
    USlider* VolumeSlider;

    // "Reset Defaults" button.
    UPROPERTY(meta=(BindWidget))
    UButton* Btn_ResetDefault;
};
