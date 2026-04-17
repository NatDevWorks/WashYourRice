#include "TitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TitleWidget.h"
#include "poc/UI/UIResponsiveUtils.h"
#include "Engine/PostProcessVolume.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
    float LoadSavedBrightnessValueForTitle()
    {
        float Value = 0.5f;
        if (GConfig)
        {
            GConfig->GetFloat(TEXT("WashYourRice.Settings"), TEXT("Brightness"), Value, GGameUserSettingsIni);
        }
        return FMath::Clamp(Value, 0.0f, 1.0f);
    }
}

ATitleGameMode::ATitleGameMode()
{

    TitleWidgetClass = LoadClass<UUserWidget>(
        nullptr,
        TEXT("/Game/Ui/UserInterface/"
             "WBP_TitleScreen.WBP_TitleScreen_C")
    );
    
    DefaultPawnClass = nullptr;
    
    PlayerControllerClass =
        APlayerController::StaticClass();
    
    UE_LOG(LogTemp, Display, TEXT("[TitleGameMode] Constructor ran"));

}

void ATitleGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log,
        TEXT("[TitleGameMode] BeginPlay called"));
    
    APlayerController* PC =
        GetWorld()->GetFirstPlayerController();

    if (!PC || !TitleWidgetClass) {
        return;
    }
    
    CreatedTitleWidget = CreateWidget<UUserWidget>(
        PC,
        TitleWidgetClass
    );
    if (!CreatedTitleWidget) {
        return;
    }


    UE_LOG(LogTemp, Log,
        TEXT("[TitleGameMode] Widget created: %s"),
        *CreatedTitleWidget->GetClass()->GetName());


    if (UTitleWidget* TW =
        Cast<UTitleWidget>(CreatedTitleWidget)) {

        UE_LOG(LogTemp, Log,
            TEXT("[TitleGameMode] Widget is UTitleWidget"));
    }


    CreatedTitleWidget->AddToViewport();
    PocUIResponsive::ApplyUniformRootScale(CreatedTitleWidget, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
    PocUIResponsive::ApplyTextWrappingToTree(CreatedTitleWidget, 0.42f, 220.f, 720.f, 18);

    PC->bShowMouseCursor = true;


    PC->SetInputMode(FInputModeUIOnly());

    EnsureTitleBrightnessVolume();
    ApplyTitleBrightness(LoadSavedBrightnessValueForTitle());
}

void ATitleGameMode::EnsureTitleBrightnessVolume()
{
    if (TitleBrightnessVolume || !GetWorld())
    {
        return;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.ObjectFlags |= RF_Transient;

    TitleBrightnessVolume = GetWorld()->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SpawnParams);
    if (!TitleBrightnessVolume)
    {
        return;
    }

    TitleBrightnessVolume->bUnbound = true;
    TitleBrightnessVolume->Priority = 1000.f;
    TitleBrightnessVolume->BlendWeight = 1.0f;
}

void ATitleGameMode::ApplyTitleBrightness(float Value)
{
    EnsureTitleBrightnessVolume();
    if (!TitleBrightnessVolume)
    {
        return;
    }

    const float ClampedValue = FMath::Clamp(Value, 0.0f, 1.0f);

    FPostProcessSettings& PPS = TitleBrightnessVolume->Settings;
    PPS.bOverride_AutoExposureBias = true;
    PPS.AutoExposureBias = FMath::Lerp(-1.5f, 1.5f, ClampedValue);

    PPS.bOverride_ColorGamma = true;
    const float GammaScale = FMath::Lerp(0.8f, 1.2f, ClampedValue);
    PPS.ColorGamma = FVector4(GammaScale, GammaScale, GammaScale, 1.0f);
}
