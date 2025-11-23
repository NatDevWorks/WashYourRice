#include "TitleWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

// Called when the widget is created and added to the viewport.
void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // Bind "New Game" button to its click handler.
    if (NewGameButton)
        NewGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnNewGameClicked);

    // Bind "Load Game" button to its click handler.
    if (LoadGameButton)
        LoadGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnLoadGameClicked);

    // Bind "Settings" button to show the SettingsOverlay.
    if (SettingGameButton)
        SettingGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnSettingsClicked);

    // Bind "Exit Game" button to its click handler.
    if (ExitGameButton)
        ExitGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnExitClicked);

    // Bind the resolution dropdown so selecting an option calls OnResolutionChanged.
    if (ResolutionDropdown)
        ResolutionDropdown->OnSelectionChanged.AddDynamic(this, &UTitleWidget::OnResolutionChanged);

    // Bind brightness slider so changing its value calls OnBrightnessChanged.
    if (BrightnessSlider)
        BrightnessSlider->OnValueChanged.AddDynamic(this, &UTitleWidget::OnBrightnessChanged);

    // Bind volume slider so changing its value calls OnVolumeChanged.
    if (VolumeSlider)
        VolumeSlider->OnValueChanged.AddDynamic(this, &UTitleWidget::OnVolumeChanged);

    // Bind the "Reset to Default" button to the reset handler.
    if (Btn_ResetDefault)
        Btn_ResetDefault->OnClicked.AddDynamic(this, &UTitleWidget::OnResetDefault);
}

// Called when the "New Game" button is pressed.
void UTitleWidget::OnNewGameClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("New Game clicked!"));
}

// Called when the "Load Game" button is pressed.
void UTitleWidget::OnLoadGameClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Load Game clicked!"));
}

// Called when the "Settings" button is pressed.
// Makes the SettingsOverlay visible so the settings window appears.
void UTitleWidget::OnSettingsClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Settings clicked!"));

    // Show the settings overlay UI.
    if (SettingsOverlay)
        SettingsOverlay->SetVisibility(ESlateVisibility::Visible);
}

// Called when the user selects a new resolution from the dropdown.
// Sends a console command to change the game's screen resolution.
void UTitleWidget::OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
    // Creates a console command such as: "r.SetRes 1920x1080f"
    FString Command = "r.SetRes " + SelectedItem + "f";

    // Executes the resolution command inside the game engine.
    UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

// Called when the brightness slider changes value.
// Updates the game's gamma using a console command.
void UTitleWidget::OnBrightnessChanged(float Value)
{
    // Maps brightness slider value (0.0–1.0) to gamma range (0.5–3.0).
    float Gamma = FMath::Lerp(0.5f, 3.0f, Value);

    // Builds a console command such as "r.gamma 1.3".
    FString Command = "r.gamma " + FString::SanitizeFloat(Gamma);

    // Executes the gamma command to apply brightness.
    UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

// Called when the volume slider changes value.
// Adjusts the master volume using SoundMix and SoundClass override.
void UTitleWidget::OnVolumeChanged(float Value)
{
    // Applies a global volume override using the default SoundMix and Master SoundClass.
    UGameplayStatics::SetSoundMixClassOverride(
        this,
        nullptr,    // Uses project's default SoundMix.
        nullptr,    // Uses project's default Master SoundClass.
        Value,      // Sets master volume to the slider's value.
        1.0f,       // Pitch remains unchanged.
        0.1f        // Fade time when applying the change.
    );
}

// Called when "Reset to Default" is pressed.
// Resets all settings UI elements and reapplies default engine settings.
void UTitleWidget::OnResetDefault()
{
    // Sets the dropdown back to the default resolution option.
    if (ResolutionDropdown)
        ResolutionDropdown->SetSelectedOption("1920x1080");

    // Sets brightness slider back to its default midpoint.
    if (BrightnessSlider)
        BrightnessSlider->SetValue(0.5f);

    // Sets the master volume slider to 75%.
    if (VolumeSlider)
        VolumeSlider->SetValue(0.75f);

    // Applies default resolution.
    UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.SetRes 1920x1080f");

    // Applies default gamma (brightness).
    UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.gamma 1.0");

    // Applies default volume override.
    UGameplayStatics::SetSoundMixClassOverride(
        this,
        nullptr,
        nullptr,
        0.75f,
        1.0f,
        0.1f
    );
}

// Called when "Exit Game" is pressed.
void UTitleWidget::OnExitClicked()
{
    UE_LOG(LogTemp, Warning, TEXT("Exit clicked!"));
}
