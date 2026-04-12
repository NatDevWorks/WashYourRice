#include "TitleWidget.h"

#include "poc/GameFlow/NightFlowSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "poc/UI/UIResponsiveUtils.h"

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

	static void ApplyPerformanceBudgetTitle(UGameUserSettings* Settings, int32 OverallQualityLevel)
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

void UTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] NativeConstruct ran"));

	//font changes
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

		ApplyFont(LoadGameText, 28);
		ApplyFont(NewGameText, 28);
		ApplyFont(SettingGameText, 28);
		ApplyFont(ExitGameText, 28);
		ApplyFont(Exit, 28);
	}

	if (NewGameButton)
	{
		NewGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnNewGameClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding NewGameButton"));
	}

	if (LoadGameButton)
	{
		LoadGameButton->OnClicked.AddDynamic(this, &UTitleWidget::OnLoadGameClicked);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Binding LoadGameButton"));
		LoadGameButton->SetIsEnabled(true);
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

	if (Btn_Tutorial)
	{
		Btn_Tutorial->OnClicked.AddDynamic(this, &UTitleWidget::OnTutorialClicked);
	}

	if (BtnClickSound)
	{
		UE_LOG(LogTemp, Warning, TEXT("TEST: Playing button sound on construct"));
		UGameplayStatics::PlaySound2D(GetWorld(), BtnClickSound);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("TEST: BtnClickSound is NULL"));
	}
	
	EnsureNoticeUI();
	BuildSharedSettingsPanel();
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.42f, 220.f, 720.f, 18, true);

	PopulateGraphicsOptions();
	ApplySavedGraphicsValuesToUI();

	if (ResolutionDropdown)
	{
		ResolutionDropdown->OnSelectionChanged.Clear();
		ResolutionDropdown->OnSelectionChanged.AddDynamic(
			this, &UTitleWidget::OnResolutionChanged);
	}

	if (WindowModeDropdown)
	{
		WindowModeDropdown->OnSelectionChanged.Clear();
		WindowModeDropdown->OnSelectionChanged.AddDynamic(
			this, &UTitleWidget::OnWindowModeChanged);
	}

	if (QualityDropdown)
	{
		QualityDropdown->OnSelectionChanged.Clear();
		QualityDropdown->OnSelectionChanged.AddDynamic(
			this, &UTitleWidget::OnQualityChanged);
	}

	if (BrightnessSlider)
	{
		BrightnessSlider->OnValueChanged.Clear();
		BrightnessSlider->OnValueChanged.AddDynamic(
			this, &UTitleWidget::OnBrightnessChanged);
	}

	if (VolumeSlider)
	{
		VolumeSlider->OnValueChanged.Clear();
		VolumeSlider->OnValueChanged.AddDynamic(
			this, &UTitleWidget::OnVolumeChanged);
	}

	if (Btn_ResetDefault)
	{
		Btn_ResetDefault->OnClicked.Clear();
		Btn_ResetDefault->OnClicked.AddDynamic(
			this, &UTitleWidget::OnResetDefault);
	}
}

void UTitleWidget::EnsureNoticeUI()
{
	if (NoticeLayer || !WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!RootCanvas)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TitleWidget] Root widget is not a CanvasPanel; notice overlay disabled."));
		return;
	}

	NoticeLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("NoticeLayer"));
	if (UCanvasPanelSlot* LayerSlot = RootCanvas->AddChildToCanvas(NoticeLayer))
	{
		LayerSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		LayerSlot->SetOffsets(FMargin(0.f));
		LayerSlot->SetZOrder(9999);
	}
	NoticeLayer->SetVisibility(ESlateVisibility::Collapsed);
	
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("NoticeDim"));
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	if (UCanvasPanelSlot* DimSlot = NoticeLayer->AddChildToCanvas(Dim))
	{
		DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		DimSlot->SetOffsets(FMargin(0.f));
	}
	
	UBorder* Popup = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("NoticePopup"));
	Popup->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.05f, 0.95f));
	Popup->SetPadding(FMargin(24.f));
	if (UCanvasPanelSlot* PopupSlot = NoticeLayer->AddChildToCanvas(Popup))
	{
		PopupSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		PopupSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PopupSlot->SetSize(FVector2D(520.f, 200.f));
	}

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("NoticeVBox"));
	Popup->SetContent(VBox);

	NoticeTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NoticeText"));
	NoticeTextBlock->SetText(FText::FromString(TEXT("...")));
	NoticeTextBlock->SetAutoWrapText(true);
	NoticeTextBlock->SetJustification(ETextJustify::Center);
	{
		FSlateFontInfo Font = NoticeTextBlock->GetFont();
		Font.Size = 26;
		NoticeTextBlock->SetFont(Font);
	}
	NoticeTextBlock->SetColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 1.f));
	if (UVerticalBoxSlot* MsgSlot = VBox->AddChildToVerticalBox(NoticeTextBlock))
	{
		MsgSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
		MsgSlot->SetHorizontalAlignment(HAlign_Fill);
		MsgSlot->SetVerticalAlignment(VAlign_Fill);
	}

	NoticeOkButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("NoticeOkButton"));
	NoticeOkButton->OnClicked.AddDynamic(this, &UTitleWidget::OnNoticeOkClicked);
	NoticeOkButton->SetBackgroundColor(FLinearColor(0.9f, 0.9f, 0.9f, 1.f));
	if (UVerticalBoxSlot* OkSlot = VBox->AddChildToVerticalBox(NoticeOkButton))
	{
		OkSlot->SetHorizontalAlignment(HAlign_Center);
		OkSlot->SetVerticalAlignment(VAlign_Center);
	}

	UTextBlock* OkLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NoticeOkLabel"));
	OkLabel->SetText(FText::FromString(TEXT("OK")));
	OkLabel->SetJustification(ETextJustify::Center);
	{
		FSlateFontInfo Font = OkLabel->GetFont();
		Font.Size = 22;
		OkLabel->SetFont(Font);
	}
	OkLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
	NoticeOkButton->AddChild(OkLabel);

	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Notice overlay created"));
}

void UTitleWidget::ShowNotice(const FString& Message)
{
	EnsureNoticeUI();
	if (!NoticeLayer)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TitleWidget] ShowNotice failed: NoticeLayer missing"));
		return;
	}

	if (NoticeTextBlock)
	{
		NoticeTextBlock->SetText(FText::FromString(Message));
	}
	NoticeLayer->SetVisibility(ESlateVisibility::Visible);
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Showing notice: %s"), *Message);
}

void UTitleWidget::OnNoticeOkClicked()
{
	PlayBtnClick();
	if (NoticeLayer)
	{
		NoticeLayer->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Notice dismissed"));
	}
}

void UTitleWidget::OnNewGameClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] New Game clicked"));
	PlayBtnClick();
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
	PlayBtnClick();
	UNightFlowSubsystem* Flow = GetFlow(this);
	if (!Flow)
	{
		return;
	}

	// If there's no save file, show a notice (works in Shipping builds).
	if (!Flow->HasSaveOnDisk())
	{
		ShowNotice(TEXT("No save found"));
		UE_LOG(LogTemp, Warning, TEXT("[TitleWidget] No save on disk."));
		return;
	}
	
	const int32 SavedNight = Flow->GetSavedNextNightToPlay();
	if (SavedNight > Flow->GetMaxImplementedNight())
	{
		ShowNotice(TEXT("All currently implemented nights are already complete."));
		UE_LOG(LogTemp, Warning, TEXT("[TitleWidget] Next night (%d) not implemented yet."), SavedNight);
		return;
	}

	Flow->BeginContinueFlow();
	Flow->QueueStartNightFromTitle(SavedNight, EGameDifficulty::Normal);

	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UGameplayStatics::OpenLevel(this, FName("LoadingScreen"));
}

void UTitleWidget::OnSettingsClicked()
{
	PlayBtnClick();
	if (SettingsOverlay)
	{
		SettingsOverlay->SetVisibility(ESlateVisibility::Visible);
	}
}

void UTitleWidget::OnExitClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Exit Game clicked"));

	UGameplayStatics::SetGamePaused(GetWorld(), true);
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void UTitleWidget::OnExitSettingsClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[TitleWidget] Settings Exit clicked"));
	PlayBtnClick();
	if (SettingsOverlay)
	{
		SettingsOverlay->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogTemp, Log, TEXT("[TitleWidget] SettingsOverlay collapsed"));
	}
}

void UTitleWidget::OnResolutionChanged(FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings) return;

	Settings->LoadSettings(false);
	ApplyPerformanceBudgetTitle(Settings, Settings->GetOverallScalabilityLevel());

	FString L, R;
	if (!Sel.Split(TEXT("x"), &L, &R)) return;

	int32 W = FCString::Atoi(*L);
	int32 H = FCString::Atoi(*R);

	Settings->SetScreenResolution(FIntPoint(W, H));
	Settings->ApplySettings(false);
	Settings->SaveSettings();
}

void UTitleWidget::OnResetDefault()
{
	PlayBtnClick();

	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (Settings)
	{
		Settings->SetScreenResolution(FIntPoint(1920, 1080));
		Settings->SetFullscreenMode(EWindowMode::Fullscreen);
		ApplyPerformanceBudgetTitle(Settings, 2);

		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}

	if (BrightnessSlider) BrightnessSlider->SetValue(0.5f);
	if (VolumeSlider) VolumeSlider->SetValue(0.75f);

	UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.gamma 1.0"));
	UGameplayStatics::SetSoundMixClassOverride(this, nullptr, nullptr, 0.75f, 1.0f, 0.1f);

	ApplySavedGraphicsValuesToUI();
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

void UTitleWidget::OnTutorialClicked()
{
	PlayBtnClick();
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
}

void UTitleWidget::OnDifficultyEasy()
{
	PlayBtnClick();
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
	PlayBtnClick();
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
	PlayBtnClick();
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
	PlayBtnClick();
	if (DifficultyOverlay)
	{
		DifficultyOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTitleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.42f, 220.f, 720.f, 18);
}

void UTitleWidget::PlayBtnClick()
{
	if (BtnClickSound)
	{
		UGameplayStatics::PlaySound2D(this, BtnClickSound);
	}
}


void UTitleWidget::PopulateGraphicsOptions()
{
	UE_LOG(LogTemp, Warning, TEXT("PopulateGraphicsOptions ran"));
	
	if (ResolutionDropdown)
	{
		UE_LOG(LogTemp, Warning, TEXT("WindowModeDropdown found"));
		ResolutionDropdown->ClearOptions();
		ResolutionDropdown->AddOption(TEXT("1280x720"));
		ResolutionDropdown->AddOption(TEXT("1600x900"));
		ResolutionDropdown->AddOption(TEXT("1920x1080"));
		ResolutionDropdown->AddOption(TEXT("2560x1440"));
		ResolutionDropdown->AddOption(TEXT("3840x2160"));
	}

	if (WindowModeDropdown)
	{
		UE_LOG(LogTemp, Warning, TEXT("QualityDropdown found"));
		WindowModeDropdown->ClearOptions();
		WindowModeDropdown->AddOption(TEXT("Fullscreen"));
		WindowModeDropdown->AddOption(TEXT("WindowedFullscreen"));
		WindowModeDropdown->AddOption(TEXT("Windowed"));
	}

	if (QualityDropdown)
	{
		UE_LOG(LogTemp, Warning, TEXT("QualityDropdown found"));
		QualityDropdown->ClearOptions();
		QualityDropdown->AddOption(TEXT("Low"));
		QualityDropdown->AddOption(TEXT("Medium"));
		QualityDropdown->AddOption(TEXT("High"));
		QualityDropdown->AddOption(TEXT("Epic"));
	}
}


void UTitleWidget::ApplySavedGraphicsValuesToUI()
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings) return;

	Settings->LoadSettings(false);
	ApplyPerformanceBudgetTitle(Settings, Settings->GetOverallScalabilityLevel());
	Settings->ApplySettings(false);

	if (ResolutionDropdown)
	{
		FIntPoint Res = Settings->GetScreenResolution();
		ResolutionDropdown->SetSelectedOption(FString::Printf(TEXT("%dx%d"), Res.X, Res.Y));
	}

	if (WindowModeDropdown)
	{
		FString Mode = TEXT("Fullscreen");
		switch (Settings->GetFullscreenMode())
		{
		case EWindowMode::WindowedFullscreen: Mode = TEXT("WindowedFullscreen"); break;
		case EWindowMode::Windowed: Mode = TEXT("Windowed"); break;
		}
		WindowModeDropdown->SetSelectedOption(Mode);
	}

	if (QualityDropdown)
	{
		int32 Q = Settings->GetOverallScalabilityLevel();
		FString Text = TEXT("High");
		if (Q == 0) Text = TEXT("Low");
		else if (Q == 1) Text = TEXT("Medium");
		else if (Q == 3) Text = TEXT("Epic");
		QualityDropdown->SetSelectedOption(Text);
	}

	if (BrightnessSlider) BrightnessSlider->SetValue(0.5f);
	if (VolumeSlider) VolumeSlider->SetValue(0.75f);
}

void UTitleWidget::OnWindowModeChanged(FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings) return;

	if (Sel == TEXT("Windowed"))
		Settings->SetFullscreenMode(EWindowMode::Windowed);
	else if (Sel == TEXT("WindowedFullscreen"))
		Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
	else
		Settings->SetFullscreenMode(EWindowMode::Fullscreen);

	Settings->ApplySettings(false);
	Settings->SaveSettings();
}

void UTitleWidget::OnQualityChanged(FString Sel, ESelectInfo::Type Type)
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings) return;

	int32 Level = 2;
	if (Sel == TEXT("Low")) Level = 0;
	else if (Sel == TEXT("Medium")) Level = 1;
	else if (Sel == TEXT("High")) Level = 2;
	else if (Sel == TEXT("Epic")) Level = 3;

	ApplyPerformanceBudgetTitle(Settings, Level);
	Settings->ApplySettings(false);
	Settings->SaveSettings();
}
