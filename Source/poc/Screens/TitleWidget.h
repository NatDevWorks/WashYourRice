#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "TitleWidget.generated.h"

UCLASS()
class POC_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

protected:

    // Called when the widget is first constructed and added to the viewport.
    // Used to bind UI elements to their handlers.
    virtual void NativeConstruct() override;

    // Called when the "New Game" button is clicked.
    UFUNCTION()
    void OnNewGameClicked();

    // Called when the "Load Game" button is clicked.
    UFUNCTION()
    void OnLoadGameClicked();

    // Called when the "Settings" button is clicked and shows the settings window.
    UFUNCTION()
    void OnSettingsClicked();

    // Called when the "Exit Game" button is clicked.
    UFUNCTION()
    void OnExitClicked();

    // ============================
    // SETTINGS FUNCTION HANDLERS
    // ============================

    // Called when a new resolution is selected in the dropdown.
    // Sends a console command to adjust the game's screen resolution.
    UFUNCTION()
    void OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

    // Called when the brightness slider value changes.
    // Sends a console command to adjust gamma (brightness).
    UFUNCTION()
    void OnBrightnessChanged(float Value);

    // Called when the volume slider value changes.
    // Applies a volume override to the project's default sound mix.
    UFUNCTION()
    void OnVolumeChanged(float Value);

    // Called when the "Reset to Default" button is clicked.
    // Restores resolution, brightness, and volume to default values.
    UFUNCTION()
    void OnResetDefault();

private:

    // ============================
    // WIDGET REFERENCES (BindWidget)
    // ============================

    // UI button for starting a new game.
    UPROPERTY(meta = (BindWidget))
    class UButton* NewGameButton;

    // UI button for loading an existing game.
    UPROPERTY(meta = (BindWidget))
    class UButton* LoadGameButton;

    // UI button that opens the settings menu.
    UPROPERTY(meta = (BindWidget))
    class UButton* SettingGameButton;

    // UI button for exiting the game.
    UPROPERTY(meta = (BindWidget))
    class UButton* ExitGameButton;
    
    // Overlay widget that contains the settings window and backdrop.
    // This is set to Visible when the Settings button is pressed.
    UPROPERTY(meta = (BindWidget))
    class UWidget* SettingsOverlay;

    // Dropdown that lists available screen resolutions.
    UPROPERTY(meta = (BindWidget))
    class UComboBoxString* ResolutionDropdown;

    // Slider that controls screen brightness (gamma).
    UPROPERTY(meta = (BindWidget))
    class USlider* BrightnessSlider;

    // Slider that controls the game's master volume.
    UPROPERTY(meta = (BindWidget))
    class USlider* VolumeSlider;

    // Button that resets all settings back to their default values.
    UPROPERTY(meta = (BindWidget))
    class UButton* Btn_ResetDefault;
};
