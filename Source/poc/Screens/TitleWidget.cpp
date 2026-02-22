#include "TitleWidget.h"

#include "poc/GameFlow/NightFlowSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"

namespace
{
	static UNightFlowSubsystem* GetFlow(UUserWidget* Widget)
	{
		if (!Widget)
		{
			return nullptr;
		}
		if (UGameInstance* GI = Widget->GetGameInstance())
		{
			return GI->GetSubsystem<UNightFlowSubsystem>();
		}
		return nullptr;
	}
}

void UTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] NativeConstruct ran"));

	if (NewGameButton)
	{
		NewGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnNewGameClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding NewGameButton"));
	}

	if (LoadGameButton)
	{
		LoadGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnLoadGameClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding LoadGameButton"));	
	}

	if (SettingGameButton)
	{
		SettingGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnSettingsClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding SettingGameButton"));
	}

	if (ExitGameButton)
	{
		ExitGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnExitClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding ExitGameButton"));
	}

	if (Btn_Exit)
	{
		Btn_Exit->OnClicked.AddDynamic(this, &UTitleWidget::OnExitSettingsClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding Btn_Exit"));
	}

	if (ResolutionDropdown)
	{
		ResolutionDropdown->OnSelectionChanged.AddDynamic(this, &UTitleWidget::OnResolutionChanged);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding ResolutionDropdown"));
	}

	if (BrightnessSlider)
	{
		BrightnessSlider->OnValueChanged.AddDynamic(this, &UTitleWidget::OnBrightnessChanged);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding BrightnessSlider"));
	}

	if (VolumeSlider)
	{
		VolumeSlider->OnValueChanged.AddDynamic(this, &UTitleWidget::OnVolumeChanged);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding VolumeSlider"));
	}

	if (Btn_ResetDefault)
	{
		Btn_ResetDefault->OnClicked.AddDynamic(this, &UTitleWidget::OnResetDefault);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding Btn_ResetDefault"));
	}

	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Btn_Easy)
	{
		Btn_Easy->OnClicked.AddDynamic(this, &UTitleWidget::OnDifficultyEasy);
	}
	if (Btn_Normal)
	{
		Btn_Normal->OnClicked.AddDynamic(this, &UTitleWidget::OnDifficultyNormal);
	}
	if (Btn_Hard)
	{
		Btn_Hard->OnClicked.AddDynamic(this, &UTitleWidget::OnDifficultyHard);
	}
	if (Btn_DifficultyBack)
	{
		Btn_DifficultyBack->OnClicked.AddDynamic(this, &UTitleWidget::OnDifficultyBack);
	}
<<<<<<< HEAD
=======
	if (Btn_Tutorial)
	{
		Btn_Tutorial->OnClicked.AddDynamic(this, &UTitleWidget::OnTutorialClicked);
	}
>>>>>>> tutorial-safety
	
	if (LoadGameButton)
	{
		if (UNightFlowSubsystem* Flow = GetFlow(this))
		{
			LoadGameButton->SetIsEnabled(Flow->CanContinueGame());
		}
		else
		{
			LoadGameButton->SetIsEnabled(false);
		}
	}
}

void UTitleWidget::OnNewGameClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] New Game clicked"));

	if (UNightFlowSubsystem* Flow = GetFlow(this))
	{
		Flow->BeginNewGameFlow();
	}

	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Visible);
	}
}

void UTitleWidget::OnLoadGameClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Load Game clicked"));

	UNightFlowSubsystem* Flow = GetFlow(this);
	if (!Flow)
	{
		return;
	}
	
	if (!Flow->CanContinueGame())
	{
		UE_LOG(LogTemp, Warning, TEXT("[TitleWidget] Continue unavailable (no next night implemented)."));
		return;
	}

	Flow->BeginContinueFlow();
	const int32 SavedNight = Flow->GetSavedNextNightToPlay();
	Flow->QueueStartNightFromTitle(SavedNight, EGameDifficulty::Normal);

	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
}

void UTitleWidget::OnSettingsClicked()
{
	if (SettingsOverlay)
	{
		SettingsOverlay->SetVisibility(ESlateVisibility::Visible);
	}
}

void UTitleWidget::OnExitClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Exit Game clicked"));

	UGameplayStatics::SetGamePaused(GetWorld(), true);
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void UTitleWidget::OnExitSettingsClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Settings Exit clicked"));

	if (SettingsOverlay)
	{
		SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] SettingsOverlay collapsed"));
	}
}

void UTitleWidget::OnResolutionChanged(FString Sel, ESelectInfo::Type Type)
{
	FString Cmd = "r.SetRes " + Sel + "f";
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Cmd);
}

void UTitleWidget::OnBrightnessChanged(float V)
{
	float Gamma = FMath::Lerp(0.5f, 3.0f, V);
	FString Cmd = "r.gamma " + FString::SanitizeFloat(Gamma);
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Cmd);
}

void UTitleWidget::OnVolumeChanged(float V)
{
	UGameplayStatics::SetSoundMixClassOverride(this, nullptr, nullptr, V, 1.0f, 0.1f);
}

void UTitleWidget::OnResetDefault()
{
	if (ResolutionDropdown)
	{
		ResolutionDropdown->SetSelectedOption("1920x1080");
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->SetValue(0.5f);
	}
	if (VolumeSlider)
	{
		VolumeSlider->SetValue(0.75f);
	}

	UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.SetRes 1920x1080f");
	UKismetSystemLibrary::ExecuteConsoleCommand(this, "r.gamma 1.0");
	UGameplayStatics::SetSoundMixClassOverride(this, nullptr, nullptr, 0.75f, 1.0f, 0.1f);
<<<<<<< HEAD
=======
}

void UTitleWidget::OnTutorialClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Tutorial clicked"));
	if (UNightFlowSubsystem* Flow = GetFlow(this))
	{
		Flow->BeginNewGameFlow();
		Flow->bStartWithTutorial = true;
		Flow->QueueStartNightFromTitle(1, EGameDifficulty::Normal);
	}
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
>>>>>>> tutorial-safety
}

void UTitleWidget::OnDifficultyEasy()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Difficulty: Easy"));
	if (UNightFlowSubsystem* Flow = GetFlow(this))
	{
		Flow->QueueStartNightFromTitle(1, EGameDifficulty::Easy);
	}
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
}

void UTitleWidget::OnDifficultyNormal()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Difficulty: Normal"));
	if (UNightFlowSubsystem* Flow = GetFlow(this))
	{
		Flow->QueueStartNightFromTitle(1, EGameDifficulty::Normal);
	}
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
}

void UTitleWidget::OnDifficultyHard()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Difficulty: Hard"));
	if (UNightFlowSubsystem* Flow = GetFlow(this))
	{
		Flow->QueueStartNightFromTitle(1, EGameDifficulty::Hard);
	}
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
}

void UTitleWidget::OnDifficultyBack()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Difficulty Back clicked"));
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
}
