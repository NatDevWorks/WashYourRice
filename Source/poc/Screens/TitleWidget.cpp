#include "TitleWidget.h"

#include "poc/GameFlow/NightFlowSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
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
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.42f, 220.f, 720.f, 18, true);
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
	FString Cmd = "r.SetRes " + Sel + "f";
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Cmd);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.42f, 220.f, 720.f, 18, true);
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
	PlayBtnClick();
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
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.42f, 220.f, 720.f, 18, true);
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
