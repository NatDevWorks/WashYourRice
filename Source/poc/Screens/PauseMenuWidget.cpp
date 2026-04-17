#include "PauseMenuWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "poc/BryceCharacter.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "poc/UI/UIResponsiveUtils.h"

namespace
{
	static void ApplyPerformanceBudgetPauseMenu(UGameUserSettings* Settings, int32 OverallQualityLevel)
	{
		if (!Settings)
		{
			return;
		}

		const int32 ClampedLevel = FMath::Clamp(OverallQualityLevel, 0, 3);
		const float ScreenPercentage = (ClampedLevel <= 0) ? 70.f : (ClampedLevel == 1 ? 85.f : 100.f);
		const float FrameRateLimit = (ClampedLevel <= 1) ? 60.f : (ClampedLevel == 2 ? 90.f : 120.f);

		Settings->SetOverallScalabilityLevel(ClampedLevel);
		Settings->SetResolutionScaleValueEx(ScreenPercentage);
		Settings->SetFrameRateLimit(FrameRateLimit);
		Settings->SetVSyncEnabled(true);
		Settings->SetDynamicResolutionEnabled(false);
	}
}

void UPauseMenuWidget::Init(FName InMainMenuLevel)
{
	MainMenuLevelName = InMainMenuLevel;
}

void UPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] NativeConstruct ran"));

	{
    UObject* FontAsset = LoadObject<UObject>(nullptr, TEXT("/Script/Engine.Font'/Game/Assets/Fonts/SpecialElite-Regular_Font.SpecialElite-Regular_Font'"));

    auto ApplyFont = [&](UTextBlock* TB, int32 Size)
    {
        if (!TB) return;
        FSlateFontInfo FontInfo = TB->GetFont();
        if (FontAsset) FontInfo.FontObject = FontAsset;
        FontInfo.Size = Size;
        TB->SetFont(FontInfo);
    };

    ApplyFont(Text, 28);
    ApplyFont(TextBlock, 28);
    ApplyFont(Exit, 28);
}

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

	if (SettingsOverlay){SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);}
	if (PauseOverlay){PauseOverlay->SetVisibility(ESlateVisibility::Visible);}
	BuildSharedSettingsPanel();

	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);

	PopulateGraphicsOptions();
	ApplySavedGraphicsValuesToUI();

	if (WindowModeDropdown)
	{
		WindowModeDropdown->OnSelectionChanged.Clear();
		WindowModeDropdown->OnSelectionChanged.AddDynamic(
			this, &UPauseMenuWidget::OnWindowModeChanged);
	}

	if (QualityDropdown)
	{
		QualityDropdown->OnSelectionChanged.Clear();
		QualityDropdown->OnSelectionChanged.AddDynamic(
			this, &UPauseMenuWidget::OnQualityChanged);
	}
}


FReply UPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			if (ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr)
			{
				Bryce->ClosePauseMenu();
				return FReply::Handled();
			}
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UPauseMenuWidget::NativeDestruct()
{
	ClearPauseVisualOverrides();
	Super::NativeDestruct();
}

void UPauseMenuWidget::ApplyBrightnessSetting(float Value)
{
	APlayerController* PC = GetOwningPlayer();
	ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr;
	if (!Bryce || !Bryce->Camera)
	{
		Super::ApplyBrightnessSetting(Value);
		return;
	}

	UCameraComponent* Camera = Bryce->Camera;
	Camera->PostProcessBlendWeight = 1.0f;

	FPostProcessSettings& PPS = Camera->PostProcessSettings;
	PPS.bOverride_AutoExposureBias = true;
	PPS.AutoExposureBias = FMath::Lerp(-1.5f, 1.5f, Value);

	PPS.bOverride_ColorGamma = true;
	const float GammaScale = FMath::Lerp(0.8f, 1.2f, Value);
	PPS.ColorGamma = FVector4(GammaScale, GammaScale, GammaScale, 1.0f);
}

void UPauseMenuWidget::ClearPauseVisualOverrides() const
{
	APlayerController* PC = GetOwningPlayer();
	ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr;
	if (!Bryce || !Bryce->Camera)
	{
		return;
	}

	FPostProcessSettings& PPS = Bryce->Camera->PostProcessSettings;
	PPS.bOverride_AutoExposureBias = false;
	PPS.bOverride_ColorGamma = false;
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
	if (!World){return;}

	ClearPauseVisualOverrides();
	UGameplayStatics::SetGamePaused(World, false);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			bool bRestartTutorial = false;
			if (APlayerController* PC = GetOwningPlayer())
			{
				if (const ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr)
				{
					bRestartTutorial = Bryce->IsTutorialActive();
				}
			}

			Flow->bStartWithTutorial = bRestartTutorial;
		}
	}

	const FName CurrentLevel = FName(*UGameplayStatics::GetCurrentLevelName(World, true));
	UGameplayStatics::OpenLevel(World, CurrentLevel);
}

void UPauseMenuWidget::OnSettingsClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Settings clicked"));

	ApplySavedGraphicsValuesToUI();

	if (SettingsOverlay){SettingsOverlay->SetVisibility(ESlateVisibility::Visible);}
	if (PauseOverlay){PauseOverlay->SetVisibility(ESlateVisibility::Collapsed);}
}

void UPauseMenuWidget::OnBackClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Back clicked"));

	if (SettingsOverlay){SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);}
	if (PauseOverlay){PauseOverlay->SetVisibility(ESlateVisibility::Visible);}
}

void UPauseMenuWidget::OnQuitClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Quit clicked"));

	UWorld* World = GetWorld();
	if (!World){return;}

	ClearPauseVisualOverrides();
	UGameplayStatics::SetGamePaused(World, false);
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Opening level: %s"), *MainMenuLevelName.ToString());
	UGameplayStatics::OpenLevel(World, MainMenuLevelName);
}

void UPauseMenuWidget::OnResolutionChanged(FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine
		? GEngine->GetGameUserSettings()
		: nullptr;
	if (!Settings)
	{
		return;
	}

	FString Left;
	FString Right;
	if (!Sel.Split(TEXT("x"), &Left, &Right))
	{
		return;
	}

	const int32 Width = FCString::Atoi(*Left);
	const int32 Height = FCString::Atoi(*Right);

	Settings->SetScreenResolution(FIntPoint(Width, Height));
	Settings->ApplySettings(false);
	Settings->SaveSettings();
	
	PocUIResponsive::ApplyResponsiveWidget(
		this,
		FVector2D(1920.f, 1080.f),
		0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UPauseMenuWidget::OnWindowModeChanged(
	FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine
		? GEngine->GetGameUserSettings()
		: nullptr;
	if (!Settings)
	{
		return;
	}

	if (Sel == TEXT("Windowed"))
	{
		Settings->SetFullscreenMode(EWindowMode::Windowed);
	}
	else if (Sel == TEXT("WindowedFullscreen") || Sel == TEXT("Windowed Fullscreen"))
	{
		Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
	}
	else
	{
		Settings->SetFullscreenMode(EWindowMode::Fullscreen);
	}

	Settings->ApplySettings(false);
	Settings->SaveSettings();
}

void UPauseMenuWidget::OnQualityChanged(
	FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine
		? GEngine->GetGameUserSettings()
		: nullptr;
	if (!Settings)
	{
		return;
	}

	int32 QualityLevel = 2;

	if (Sel == TEXT("Low"))
	{
		QualityLevel = 0;
	}
	else if (Sel == TEXT("Medium"))
	{
		QualityLevel = 1;
	}
	else if (Sel == TEXT("High"))
	{
		QualityLevel = 2;
	}
	else if (Sel == TEXT("Epic"))
	{
		QualityLevel = 3;
	}

	ApplyPerformanceBudgetPauseMenu(Settings, QualityLevel);
	Settings->ApplySettings(false);
	Settings->SaveSettings();

	if (GConfig)
	{
		GConfig->SetInt(TEXT("WashYourRice.Settings"), TEXT("GraphicsQuality"), QualityLevel, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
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

	UGameUserSettings* Settings = GEngine
		? GEngine->GetGameUserSettings()
		: nullptr;
	if (Settings)
	{
		Settings->SetScreenResolution(FIntPoint(1920, 1080));
		Settings->SetFullscreenMode(EWindowMode::Fullscreen);
		ApplyPerformanceBudgetPauseMenu(Settings, 2);
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}

	if (BrightnessSlider)
	{
		BrightnessSlider->SetValue(0.5f);
	}
	if (VolumeSlider)
	{
		VolumeSlider->SetValue(0.75f);
	}

	UKismetSystemLibrary::ExecuteConsoleCommand(
		this, TEXT("r.gamma 1.0"));

	UGameplayStatics::SetSoundMixClassOverride(
		this,
		nullptr,
		nullptr,
		0.75f,
		1.0f,
		0.1f
	);

	ApplySavedGraphicsValuesToUI();

	PocUIResponsive::ApplyResponsiveWidget(
		this,
		FVector2D(1920.f, 1080.f),
		0.35f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
}

void UPauseMenuWidget::PopulateGraphicsOptions()
{
	if (ResolutionDropdown)
	{
		ResolutionDropdown->ClearOptions();
		ResolutionDropdown->AddOption(TEXT("1280x720"));
		ResolutionDropdown->AddOption(TEXT("1600x900"));
		ResolutionDropdown->AddOption(TEXT("1920x1080"));
		ResolutionDropdown->AddOption(TEXT("2560x1440"));
		ResolutionDropdown->AddOption(TEXT("3840x2160"));
	}

	if (WindowModeDropdown)
	{
		WindowModeDropdown->ClearOptions();
		WindowModeDropdown->AddOption(TEXT("Fullscreen"));
		WindowModeDropdown->AddOption(TEXT("Windowed Fullscreen"));
		WindowModeDropdown->AddOption(TEXT("Windowed"));
	}

	if (QualityDropdown)
	{
		QualityDropdown->ClearOptions();
		QualityDropdown->AddOption(TEXT("Low"));
		QualityDropdown->AddOption(TEXT("Medium"));
		QualityDropdown->AddOption(TEXT("High"));
		QualityDropdown->AddOption(TEXT("Epic"));
	}
}

void UPauseMenuWidget::ApplySavedGraphicsValuesToUI()
{
	UGameUserSettings* Settings = GEngine
		? GEngine->GetGameUserSettings()
		: nullptr;
	if (!Settings)
	{
		return;
	}

	Settings->LoadSettings(false);
	ApplyPerformanceBudgetPauseMenu(Settings, Settings->GetOverallScalabilityLevel());
	Settings->ApplySettings(false);

	if (ResolutionDropdown)
	{
		const FIntPoint Res = Settings->GetScreenResolution();
		const FString ResText = FString::Printf(
			TEXT("%dx%d"), Res.X, Res.Y);
		ResolutionDropdown->SetSelectedOption(ResText);
	}

	if (WindowModeDropdown)
	{
		FString ModeText = TEXT("Fullscreen");

		switch (Settings->GetFullscreenMode())
		{
		case EWindowMode::WindowedFullscreen:
			ModeText = TEXT("Windowed Fullscreen");
			break;
		case EWindowMode::Windowed:
			ModeText = TEXT("Windowed");
			break;
		default:
			ModeText = TEXT("Fullscreen");
			break;
		}

		WindowModeDropdown->SetSelectedOption(ModeText);
	}

	if (QualityDropdown)
	{
		int32 Quality = Settings->GetOverallScalabilityLevel();
		if (GConfig)
		{
			GConfig->GetInt(TEXT("WashYourRice.Settings"), TEXT("GraphicsQuality"), Quality, GGameUserSettingsIni);
		}
		Quality = FMath::Clamp(Quality, 0, 3);

		FString QualityText = TEXT("High");
		switch (Quality)
		{
		case 0:
			QualityText = TEXT("Low");
			break;
		case 1:
			QualityText = TEXT("Medium");
			break;
		case 3:
			QualityText = TEXT("Epic");
			break;
		case 2:
		default:
			QualityText = TEXT("High");
			break;
		}

		QualityDropdown->SetSelectedOption(QualityText);
	}
}

void UPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18);
}
