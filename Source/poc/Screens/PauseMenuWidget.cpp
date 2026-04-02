#include "PauseMenuWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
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

	{
    UObject* FontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/Fonts/SpecialElite-Regular_Font"));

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

	UGameplayStatics::SetGamePaused(World, false);

	const FName CurrentLevel = FName(*UGameplayStatics::GetCurrentLevelName(World, true));
	UGameplayStatics::OpenLevel(World, CurrentLevel);
}

void UPauseMenuWidget::OnSettingsClicked()
{
	PlayBtnClick();
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Settings clicked"));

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

	UGameplayStatics::SetGamePaused(World, false);
	UE_LOG(LogTemp, Log, TEXT("[PauseMenuWidget] Opening level: %s"), *MainMenuLevelName.ToString());
	UGameplayStatics::OpenLevel(World, MainMenuLevelName);
}

void UPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.35f, 1.0f, 0.40f, 220.f, 680.f, 18);
}
