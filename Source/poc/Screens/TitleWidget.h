#pragma once
#include "CoreMinimal.h"                 // Core engine types.
#include "Blueprint/UserWidget.h"        // Base widget class.
#include "Components/Button.h"           // Button component.
#include "Components/Widget.h"           // Generic widget type.
#include "TitleWidget.generated.h"       // Generated header.

/* Widget for the title screen UI. Handles menu buttons, settings
   controls, and interaction logic. */
UCLASS()
class POC_API UTitleWidget : public UUserWidget {
    GENERATED_BODY()

public:
    /* Initializes the widget and binds all UI controls to their
       handler functions. */
    virtual void NativeConstruct() override;

    /* Runs when the main menu exit button is clicked. */
    UFUNCTION()
    void OnExitClicked();

    /* Runs when the settings menu exit button is clicked. */
    UFUNCTION()
    void OnExitSettingsClicked();

    /* Runs when the new game button is clicked. */
    UFUNCTION()
    void OnNewGameClicked();

    /* Runs when the load game button is clicked. */
    UFUNCTION()
    void OnLoadGameClicked();

    /* Shows the settings window when the settings button is clicked. */
    UFUNCTION()
    void OnSettingsClicked();

    /* Adjusts resolution when a new option is selected. */
    UFUNCTION()
    void OnResolutionChanged(FString SelectedItem,
        ESelectInfo::Type SelectionType);

    /* Adjusts brightness when the slider value changes. */
    UFUNCTION()
    void OnBrightnessChanged(float Value);

    /* Adjusts volume when the slider value changes. */
    UFUNCTION()
    void OnVolumeChanged(float Value);

    /* Resets all settings back to their default values. */
    UFUNCTION()
    void OnResetDefault();

    /* Runs when the difficulty menu Back button is clicked. */
    UFUNCTION()
    void OnDifficultyBack();

    /*
    UFUNCTION()
    void OnDifficultyMenuOpened();
    */
    
    /* Handles selecting Easy difficulty. */
    UFUNCTION()
    void OnDifficultyEasy();
    
    /* Handles selecting Normal difficulty. */
    UFUNCTION()
    void OnDifficultyNormal();
    
    /* Handles selecting Hard difficulty. */
    UFUNCTION()
    void OnDifficultyHard();

public:
    /* Difficulty selection overlay. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UWidget* DifficultyOverlay;
    
    /* Easy difficulty button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Easy;
    
    /* Normal difficulty button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Normal;
    
    /* Hard difficulty button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Hard;
    
    /* Go Back to Main Menu button */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_DifficultyBack;
    
    /* Reference to the New Game button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* NewGameButton;

    /* Reference to the Load Game button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* LoadGameButton;

    /* Reference to the Settings button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* SettingGameButton;

    /* Reference to the Exit Game button on the main menu. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* ExitGameButton;

    /* Reference to the Exit button inside the settings window. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Exit;

    /* Reference to the resolution dropdown menu. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class UComboBoxString* ResolutionDropdown;

    /* Reference to the entire settings overlay window. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UWidget* SettingsOverlay;

    /* Reference to the brightness slider. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class USlider* BrightnessSlider;

    /* Reference to the volume slider. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class USlider* VolumeSlider;

    /* Reference to the reset-to-default button. */
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_ResetDefault;
};
