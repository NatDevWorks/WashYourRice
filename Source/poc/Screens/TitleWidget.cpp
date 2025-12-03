#include "TitleWidget.h"                // Header for this widget.
#include "Kismet/GameplayStatics.h"     // Gameplay helper functions.
#include "Kismet/KismetSystemLibrary.h" // Console command utilities.
#include "Components/ComboBoxString.h"  // For resolution dropdown.
#include "Components/Slider.h"          // For volume/brightness sliders.

/* Runs when the widget is created. Sets up all UI event bindings and
   logs each binding for debugging. */
void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();
    UE_LOG(LogTemp, Error,
        TEXT("[TitleWidget] NativeConstruct ran"));

    /* Binds New Game button if found. */
    if (NewGameButton) {
        NewGameButton->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnNewGameClicked);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding NewGameButton"));
    }

    /* Binds Load Game button if found. */
    if (LoadGameButton) {
        LoadGameButton->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnLoadGameClicked);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding LoadGameButton"));
    }

    /* Binds Settings button if found. */
    if (SettingGameButton) {
        SettingGameButton->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnSettingsClicked);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding SettingGameButton"));
    }

    /* Binds Exit Game button if found. */
    if (ExitGameButton) {
        ExitGameButton->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnExitClicked);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding ExitGameButton"));
    }

    /* Binds the settings exit button inside the settings menu. */
    if (Btn_Exit) {
        Btn_Exit->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnExitSettingsClicked);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding Btn_Exit"));
    }

    /* Binds resolution dropdown change events. */
    if (ResolutionDropdown) {
        ResolutionDropdown->OnSelectionChanged.AddDynamic(
            this,
            &UTitleWidget::OnResolutionChanged);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding ResolutionDropdown"));
    }

    /* Binds brightness slider change events. */
    if (BrightnessSlider) {
        BrightnessSlider->OnValueChanged.AddDynamic(
            this,
            &UTitleWidget::OnBrightnessChanged);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding BrightnessSlider"));
    }

    /* Binds volume slider change events. */
    if (VolumeSlider) {
        VolumeSlider->OnValueChanged.AddDynamic(
            this,
            &UTitleWidget::OnVolumeChanged);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding VolumeSlider"));
    }

    /* Binds reset-to-default button events. */
    if (Btn_ResetDefault) {
        Btn_ResetDefault->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnResetDefault);
        UE_LOG(LogTemp, Error,
            TEXT("[TitleWidget] Binding Btn_ResetDefault"));
    }
    
    // Hides the difficulty selection overlay by default.
    if (DifficultyOverlay) {
        DifficultyOverlay->SetVisibility(
            ESlateVisibility::Collapsed);
    }

    // Binds the Easy button to its difficulty-selection handler.
    if (Btn_Easy) {
        Btn_Easy->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnDifficultyEasy);
    }

    // Binds the Normal button to its difficulty-selection handler.
    if (Btn_Normal) {
        Btn_Normal->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnDifficultyNormal);
    }

    // Binds the Hard button to its difficulty-selection handler.
    if (Btn_Hard) {
        Btn_Hard->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnDifficultyHard);
    }

    // Binds the Back button to return from the difficulty
    // menu to the previous settings window.
    if (Btn_DifficultyBack)
    {
        Btn_DifficultyBack->OnClicked.AddDynamic(
            this,
            &UTitleWidget::OnDifficultyBack); // or custom back function
    }
}

/* Runs when the New Game button is clicked. Only logs the action. */
void UTitleWidget::OnNewGameClicked()
{
    UE_LOG(LogTemp, Error,
        TEXT("New Game clicked"));
    if (DifficultyOverlay) {
        DifficultyOverlay->SetVisibility(ESlateVisibility::Visible);
    }
}

/* Runs when the Load Game button is clicked. Only logs the action. */
void UTitleWidget::OnLoadGameClicked()
{
    UE_LOG(LogTemp, Error,
        TEXT("Load Game clicked"));
}

/* Shows the settings overlay when the Settings button is clicked. */
void UTitleWidget::OnSettingsClicked()
{
    if (SettingsOverlay) {
        SettingsOverlay->SetVisibility(
            ESlateVisibility::Visible);
    }
}

/* Called when the main menu's Exit Game button is clicked. */
void UTitleWidget::OnExitClicked()
{
    UE_LOG(LogTemp, Error,
        TEXT("Exit Game clicked"));
        
    UGameplayStatics::SetGamePaused(GetWorld(), true);

    UKismetSystemLibrary::QuitGame(
        this,                    // World context 
        nullptr,                 // Player controller 
        EQuitPreference::Quit,   // Quit type 
        false                    // Ignore platform restrictions 
    );   
}

/* Hides the settings overlay when its Exit button is clicked. */
void UTitleWidget::OnExitSettingsClicked()
{
    UE_LOG(LogTemp, Error,
        TEXT("Settings Exit clicked"));

    if (SettingsOverlay) {
        SettingsOverlay->SetVisibility(
            ESlateVisibility::Collapsed);
        UE_LOG(LogTemp, Error,
            TEXT("SettingsOverlay collapsed"));
    }
}

/* Runs when the resolution dropdown is changed. Applies selected
   resolution via console command. */
void UTitleWidget::OnResolutionChanged(FString Sel,
    ESelectInfo::Type Type)
{
    FString Cmd = "r.SetRes " + Sel + "f";
    UKismetSystemLibrary::ExecuteConsoleCommand(
        this,
        Cmd);
}

/* Runs when the brightness slider changes. Applies gamma based on
   slider value. */
void UTitleWidget::OnBrightnessChanged(float V)
{
    float Gamma = FMath::Lerp(0.5f, 3.0f, V);
    FString Cmd = "r.gamma " +
        FString::SanitizeFloat(Gamma);

    UKismetSystemLibrary::ExecuteConsoleCommand(
        this,
        Cmd);
}

/* Runs when the volume slider changes. Updates the master volume. */
void UTitleWidget::OnVolumeChanged(float V)
{
    UGameplayStatics::SetSoundMixClassOverride(
        this,
        nullptr,
        nullptr,
        V,
        1.0f,
        0.1f);
}

/* Resets all settings to default values and reapplies them. */
void UTitleWidget::OnResetDefault()
{
    /* Set default resolution in dropdown. */
    if (ResolutionDropdown) {
        ResolutionDropdown->SetSelectedOption(
            "1920x1080");
    }

    /* Reset brightness slider to midpoint. */
    if (BrightnessSlider) {
        BrightnessSlider->SetValue(0.5f);
    }

    /* Reset volume slider to default volume. */
    if (VolumeSlider) {
        VolumeSlider->SetValue(0.75f);
    }

    /* Apply default resolution. */
    UKismetSystemLibrary::ExecuteConsoleCommand(
        this,
        "r.SetRes 1920x1080f");

    /* Apply default gamma brightness. */
    UKismetSystemLibrary::ExecuteConsoleCommand(
        this,
        "r.gamma 1.0");

    /* Apply default volume override. */
    UGameplayStatics::SetSoundMixClassOverride(
        this,
        nullptr,
        nullptr,
        0.75f,
        1.0f,
        0.1f);
}

/* Handles selecting Easy difficulty.*/
void UTitleWidget::OnDifficultyEasy()
{
    UE_LOG(LogTemp, Error,
        TEXT("Difficulty: Easy"));

    /*
    UGameplayStatics::SetGlobalTimeDilation(
        GetWorld(),
        1.0f);
        */

    UGameplayStatics::OpenLevel(
        this,
        FName("/Game/Maps/LoadingScreen"));
}

/* Handles selecting Normal difficulty. */
void UTitleWidget::OnDifficultyNormal()
{
    UE_LOG(LogTemp, Error,
        TEXT("Difficulty: Normal"));

    /*
    UGameplayStatics::SetGlobalTimeDilation(
        GetWorld(),
        0.75f);
        */

    UGameplayStatics::OpenLevel(
        this,
        FName("/Game/Maps/LoadingScreen"));
}

/* Handles selecting Hard difficulty. */
void UTitleWidget::OnDifficultyHard()
{
    UE_LOG(LogTemp, Error,
        TEXT("Difficulty: Hard"));

    /*
    UGameplayStatics::SetGlobalTimeDilation(
        GetWorld(),
        0.5f);
        */

    UGameplayStatics::OpenLevel(
        this,
        FName("/Game/Maps/LoadingScreen"));
}

/* Handles clicking the Back button in the difficulty menu.
   Hides the difficulty overlay and returns to the settings
   window. */
void UTitleWidget::OnDifficultyBack()
{
    UE_LOG(LogTemp, Error,
        TEXT("Difficulty Back clicked"));

    if (DifficultyOverlay) {
        DifficultyOverlay->SetVisibility(
            ESlateVisibility::Collapsed);
    }
}


