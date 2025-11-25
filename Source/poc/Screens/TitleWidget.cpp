#include "TitleWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/* Runs when the widget is created. Binds buttons, sliders, and
   dropdown events used by the title screen. */
void UTitleWidget::NativeConstruct() {
    Super::NativeConstruct();

    if (NewGameButton)
        NewGameButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnNewGameClicked);

    if (LoadGameButton)
        LoadGameButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnLoadGameClicked);

    if (SettingGameButton)
        SettingGameButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnSettingsClicked);

    if (ExitGameButton)
        ExitGameButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnExitClicked);

    if (ResolutionDropdown)
        ResolutionDropdown->OnSelectionChanged.AddDynamic(
            this, &UTitleWidget::OnResolutionChanged);

    if (BrightnessSlider)
        BrightnessSlider->OnValueChanged.AddDynamic(
            this, &UTitleWidget::OnBrightnessChanged);

    if (VolumeSlider)
        VolumeSlider->OnValueChanged.AddDynamic(
            this, &UTitleWidget::OnVolumeChanged);

    if (Btn_ResetDefault)
        Btn_ResetDefault->OnClicked.AddDynamic(
            this, &UTitleWidget::OnResetDefault);
}

/* Called when "New Game" is pressed. */
void UTitleWidget::OnNewGameClicked() {
    UE_LOG(LogTemp, Warning, TEXT("New Game clicked"));
}

/* Called when "Load Game" is pressed. */
void UTitleWidget::OnLoadGameClicked() {
    UE_LOG(LogTemp, Warning, TEXT("Load Game clicked"));
}

/* Shows the settings UI overlay. */
void UTitleWidget::OnSettingsClicked() {
    if (SettingsOverlay)
        SettingsOverlay->SetVisibility(
            ESlateVisibility::Visible);
}

/* Handles resolution dropdown selection. */
void UTitleWidget::OnResolutionChanged(
    FString Sel, ESelectInfo::Type Type
) {
    FString Cmd = "r.SetRes " + Sel + "f";
    UKismetSystemLibrary::ExecuteConsoleCommand(
        this, Cmd);
}

/* Adjusts brightness with gamma console command. */
void UTitleWidget::OnBrightnessChanged(float V) {
    float G = FMath::Lerp(0.5f, 3.0f, V);
    FString Cmd = "r.gamma "
        + FString::SanitizeFloat(G);
    UKismetSystemLibrary::ExecuteConsoleCommand(
        this, Cmd);
}

/* Adjusts master volume using sound mix override. */
void UTitleWidget::OnVolumeChanged(float V) {
    UGameplayStatics::SetSoundMixClassOverride(
        this, nullptr, nullptr, V, 1.0f, 0.1f);
}

/* Resets all settings to default values and reapplies them. */
void UTitleWidget::OnResetDefault() {
    if (ResolutionDropdown)
        ResolutionDropdown->SetSelectedOption(
            "1920x1080");

    if (BrightnessSlider)
        BrightnessSlider->SetValue(0.5f);

    if (VolumeSlider)
        VolumeSlider->SetValue(0.75f);

    UKismetSystemLibrary::ExecuteConsoleCommand(
        this, "r.SetRes 1920x1080f");

    UKismetSystemLibrary::ExecuteConsoleCommand(
        this, "r.gamma 1.0");

    UGameplayStatics::SetSoundMixClassOverride(
        this, nullptr, nullptr, 0.75f, 1.0f, 0.1f);
}

/* Called when "Exit Game" is pressed. */
void UTitleWidget::OnExitClicked() {
    UE_LOG(LogTemp, Warning, TEXT("Exit clicked"));
}
