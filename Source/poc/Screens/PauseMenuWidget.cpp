#include "PauseMenuWidget.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "poc/BryceCharacter.h"
#include "poc/UI/UIResponsiveUtils.h"

void UPauseMenuWidget::Init(FName InMainMenuLevel)
{
	MainMenuLevelName = InMainMenuLevel;
}

void UPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] NativeConstruct ran"));

	if (Btn_Resume)
	{
		Btn_Resume->OnClicked.Clear();
		Btn_Resume->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnResumeClicked);
		UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Binding Btn_Resume"));
	}

	if (Btn_Restart)
	{
		Btn_Restart->OnClicked.Clear();
		Btn_Restart->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnRestartClicked);
		UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Binding Btn_Restart"));
	}

	if (Btn_Settings)
	{
		Btn_Settings->OnClicked.Clear();
		Btn_Settings->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnSettingsClicked);
		UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Binding Btn_Settings"));
	}

	if (Btn_Quit)
	{
		Btn_Quit->OnClicked.Clear();
		Btn_Quit->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnQuitClicked);
		UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Binding Btn_Quit"));
	}

	if (Btn_Back)
	{
		Btn_Back->OnClicked.Clear();
		Btn_Back->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnBackClicked);
		UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Binding Btn_Back"));
	}
	if (ResolutionDropdown)
	{
		ResolutionDropdown->OnSelectionChanged.Clear();
		ResolutionDropdown->OnSelectionChanged.AddDynamic(this, &UPauseMenuWidget::OnResolutionChanged);
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->OnValueChanged.Clear();
		BrightnessSlider->OnValueChanged.AddDynamic(this, &UPauseMenuWidget::OnBrightnessChanged);
	}
	if (VolumeSlider)
	{
		VolumeSlider->OnValueChanged.Clear();
		VolumeSlider->OnValueChanged.AddDynamic(this, &UPauseMenuWidget::OnVolumeChanged);
	}
	if (Btn_ResetDefault)
	{
		Btn_ResetDefault->OnClicked.Clear();
		Btn_ResetDefault->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnResetDefault);
	}
	if (SettingsOverlay)
	{
		SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PauseOverlay)
	{
		PauseOverlay->SetVisibility(ESlateVisibility::Visible);
	}

	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UPauseMenuWidget::OnResumeClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Resume clicked"));
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ABryceCharacter* B = Cast<ABryceCharacter>(PC->GetPawn()))
		{
			B->ClosePauseMenu();
			return;
		}
	}
	PlayBtnClick();
	OnResumeRequested.Broadcast();
}

void UPauseMenuWidget::OnRestartClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Restart clicked"));

	UWorld* World = GetWorld();
	if (!World) return;

	UGameplayStatics::SetGamePaused(World, false);

	const FName CurrentLevel = FName(*UGameplayStatics::GetCurrentLevelName(World, true));
	UGameplayStatics::OpenLevel(World, CurrentLevel);
}

void UPauseMenuWidget::OnSettingsClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Settings clicked"));

	if (SettingsOverlay) SettingsOverlay->SetVisibility(ESlateVisibility::Visible);
	if (PauseOverlay) PauseOverlay->SetVisibility(ESlateVisibility::Collapsed);
}

void UPauseMenuWidget::OnBackClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Back clicked"));

	if (SettingsOverlay) SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);
	if (PauseOverlay) PauseOverlay->SetVisibility(ESlateVisibility::Visible);
}

void UPauseMenuWidget::OnQuitClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Quit clicked"));

	UWorld* World = GetWorld();
	if (!World) return;

	UGameplayStatics::SetGamePaused(World, false);

	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Opening level: %s"), *MainMenuLevelName.ToString());
	UGameplayStatics::OpenLevel(World, MainMenuLevelName);
}

void UPauseMenuWidget::OnResolutionChanged(FString Sel, ESelectInfo::Type Type)
{
	FString Cmd = "r.SetRes " + Sel + "f";
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Cmd);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UPauseMenuWidget::OnBrightnessChanged(float V)
{
	float Gamma = FMath::Lerp(0.5f, 3.0f, V);
	FString Cmd = "r.gamma " + FString::SanitizeFloat(Gamma);
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Cmd);
}

void UPauseMenuWidget::OnVolumeChanged(float V)
{
	UGameplayStatics::SetSoundMixClassOverride(
		this,
		nullptr,
		nullptr,
		V,
		1.0f,
		0.1f
	);
}

void UPauseMenuWidget::OnResetDefault()
{
	PlayBtnClick();
	if (ResolutionDropdown) ResolutionDropdown->SetSelectedOption("1920x1080");
	if (BrightnessSlider) BrightnessSlider->SetValue(0.5f);
	if (VolumeSlider) VolumeSlider->SetValue(0.75f);

	UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.SetRes 1920x1080f");
	UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.gamma 1.0");

	UGameplayStatics::SetSoundMixClassOverride(
		this,
		nullptr,
		nullptr,
		0.75f,
		1.0f,
		0.1f
	);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}


void UPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18);
}
