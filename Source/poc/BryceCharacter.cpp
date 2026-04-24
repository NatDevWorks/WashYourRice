// BryceCharacter.cpp

#include "BryceCharacter.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/InputSettings.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/LightComponent.h"
#include "Components/SpotLightComponent.h"
#include "CrosshairWidget.h"
#include "Blueprint/UserWidget.h"
#include "InteractableZone.h"
#include "RadarEnemy.h"
#include "JumpscareEnemy.h"
#include "StalkerEnemy.h"
#include "StalkerSpawnPoint.h"
#include "EnemySpawnUtils.h"
#include "RadarWidget.h"
#include "Components/EditableTextBox.h"
#include "InventoryComponent.h"
#include "ItemPickup.h"
#include "InventoryAppWidget.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "SanityComponent.h"
#include "SanityWidget.h"
#include "HallucinationWidget.h"
#include "Notification/GameNotificationWidget.h"
#include "Notification/DialogueWidget.h"
#include "Tutorial/TutorialSequence.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Screens/PauseMenuWidget.h"
#include "Screens/DevMenuWidget.h"
#include "DebugOverlay.h"
#include "ElapsedTimeCounter.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Screens/GameOverWidget.h"
#include "JumpscareWidget.h"
#include "GameFlow/NightFlowSubsystem.h"
#include "Engine/GameInstance.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "poc/Audio/PocAudioUtils.h"

#ifndef SCREEN
#define SCREEN(MSG,COL) if(GEngine){ GEngine->AddOnScreenDebugMessage(-1,1.25f,COL,TEXT(MSG)); }
#endif

namespace
{
	float LoadSavedBrightnessValue()
	{
		float Value = 0.5f;
		if (GConfig)
		{
			GConfig->GetFloat(TEXT("WashYourRice.Settings"), TEXT("Brightness"), Value, GGameUserSettingsIni);
		}
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}

	float LoadSavedMasterVolumeValue()
	{
		float Value = 0.75f;
		if (GConfig)
		{
			GConfig->GetFloat(TEXT("WashYourRice.Settings"), TEXT("Volume"), Value, GGameUserSettingsIni);
		}
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}
}

ABryceCharacter::ABryceCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

	// Default to the built-in pure C++ jumpscare widget (can be overridden in BP)
	JumpscareWidgetClass = UJumpscareWidget::StaticClass();
	JumpscareEnemyClass = AJumpscareEnemy::StaticClass();
	StalkerEnemyClass = AStalkerEnemy::StaticClass();
    
    static ConstructorHelpers::FClassFinder<UUserWidget> PauseFind(
        TEXT("/Game/Ui/UserInterface/WBP_PauseMenu")
    );

    if (PauseFind.Succeeded())
    {
        PauseMenuClass = PauseFind.Class;
    }

	static ConstructorHelpers::FClassFinder<UDevMenuWidget> DevMenuBP(
		TEXT("/Game/Ui/UserInterface/WBP_DevMenu")
	);

	if (DevMenuBP.Succeeded())
	{
		DevMenuWidgetClass = DevMenuBP.Class;
	}
	
    // spring arm for camera stuff
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(GetCapsuleComponent());
    SpringArm->TargetArmLength = 0.f;                 // FP feel
    SpringArm->bUsePawnControlRotation = true;

    // got to reuse base class since we use it in PlayerCharacter already and we're inheriting
    if (Camera)
    {
        Camera->SetupAttachment(SpringArm);
        Camera->SetFieldOfView(CameraFieldOfView);
        // keep bUsePawnControlRotation = true as set in APlayerCharacter 
    }

    // flashlight construction -- always present but player has to craft it for it to work
    FlashlightLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightLight"));
    if (FlashlightLight)
    {
        FlashlightLight->SetupAttachment(Camera ? (USceneComponent*)Camera : (USceneComponent*)SpringArm);
        FlashlightLight->SetRelativeLocation(FVector(0.f, 0.f, 0.f));
        FlashlightLight->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
        FlashlightLight->Intensity = 30000.f;
        FlashlightLight->AttenuationRadius = 6000.f;
        FlashlightLight->InnerConeAngle = 10.f;
        FlashlightLight->OuterConeAngle = 18.f;
        FlashlightLight->bUseInverseSquaredFalloff = true;
        FlashlightLight->SetVisibility(false);
        FlashlightLight->SetHiddenInGame(true);
    }


    bUseControllerRotationYaw   = true;
    bUseControllerRotationPitch = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

    AutoPossessPlayer = EAutoReceiveInput::Player0;    // for testing

    Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
    
    DebugOverlay = CreateDefaultSubobject<UDebugOverlay>(TEXT("DebugOverlay"));

    SanityComponent = CreateDefaultSubobject<USanityComponent>(TEXT("SanityComponent"));
    SanityComponent->MaxSanity = 100.f;
    SanityComponent->CurrentSanity = 100.f;
    SanityComponent->BaseHallucinationInterval = 8.0f;

    

}
void ABryceCharacter::ShowJumpscare(const FText& Text, float DisplayDurationSeconds)
{
    if (!JumpscareWidgetInstance && JumpscareWidgetClass)
    {
        JumpscareWidgetInstance = CreateWidget<UJumpscareWidget>(GetWorld(), JumpscareWidgetClass);
    }

    if (!JumpscareWidgetInstance)
    {
        return;
    }

    JumpscareWidgetInstance->AddToViewport(1000);
    JumpscareWidgetInstance->SetVisibility(ESlateVisibility::Visible);
    JumpscareWidgetInstance->ForceLayoutPrepass();

    // WBP_Jumpscare plays the catch jumpscare sound inside its Blueprint event.
    // When the master volume slider is intentionally set to 0, do not call the
    // Blueprint event, otherwise that embedded sound can bypass the C++ spawn
    // sound scaling and still play at full volume. The widget still appears, but
    // the Blueprint-driven audio/animation event is suppressed while muted.
    if (!PocAudioUtils::IsMasterVolumeMuted())
    {
        JumpscareWidgetInstance->PlayJumpscare();
    }
}

/* void ABryceCharacter::ShowJumpscare(const FText& Text, float DisplayDurationSeconds)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}
    
	ForceCloseNonPausedUIForEnemyAttack(true);

	if (!JumpscareWidgetClass)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Red, Text.ToString());
		}
		return;
	}

	if (!JumpscareWidgetInstance)
	{
		JumpscareWidgetInstance = CreateWidget<UJumpscareWidget>(PC, JumpscareWidgetClass);
	}

	if (!JumpscareWidgetInstance)
	{
		return;
	}
    
	JumpscareWidgetInstance->SetMessage(Text);

	if (!JumpscareWidgetInstance->IsInViewport())
	{
		// high Z-order so nothing else covers it
		JumpscareWidgetInstance->AddToViewport(9999);
		JumpscareWidgetInstance->TakeWidget();
	}

	JumpscareWidgetInstance->SetVisibility(ESlateVisibility::Visible);
	JumpscareWidgetInstance->ForceLayoutPrepass();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Duration = (DisplayDurationSeconds >= 0.f)
		? DisplayDurationSeconds
		: FMath::Max(0.f, JumpscareWidgetDefaultDisplaySeconds);

	World->GetTimerManager().ClearTimer(JumpscareWidgetTimerHandle);
	if (Duration <= 0.f)
	{
		HideJumpscare();
		return;
	}

	World->GetTimerManager().SetTimer(JumpscareWidgetTimerHandle, this, &ABryceCharacter::HideJumpscare, Duration, false);
}
*/
void ABryceCharacter::HideJumpscare()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(JumpscareWidgetTimerHandle);
	}

	if (JumpscareWidgetInstance && JumpscareWidgetInstance->IsInViewport())
	{
		JumpscareWidgetInstance->RemoveFromParent();
	}
}

static EGameDifficulty GetCurrentDifficulty(UWorld* World)
{
	if (!World)
	{
		return EGameDifficulty::Normal;
	}

	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			return Flow->GetActiveDifficulty();
		}
	}

	return EGameDifficulty::Normal;
}

void ABryceCharacter::BeginPlay()
{
    Super::BeginPlay();

// basic item recipes that are default


	TutorialSequence = NewObject<UTutorialSequence>(this);
	TutorialSequence->Init(this);

    if (Inventory)
    {
        Inventory->RegisterDisplayName(BatteryItemId, BatteryDisplayName);
        Inventory->RegisterDisplayName(BrokenFlashlightItemId, BrokenFlashlightDisplayName);
        Inventory->RegisterDisplayName(FlashlightItemId, FlashlightDisplayName);
        Inventory->RegisterDisplayName(WoodenBoardsItemId, WoodenBoardsDisplayName);
        Inventory->RegisterDisplayName(BowlOfRiceItemId, BowlOfRiceDisplayName);
        Inventory->RegisterDisplayName(RiceSpillItemId, RiceSpillDisplayName);

        if (bAutoRegisterFlashlightRecipe)
        {
            Inventory->RegisterRecipe(BatteryItemId, BrokenFlashlightItemId, FlashlightItemId);
        }

        if (bStartWithBrokenFlashlight
            && !Inventory->Has(BrokenFlashlightItemId, 1)
            && !Inventory->Has(FlashlightItemId, 1))
        {
            Inventory->Add(BrokenFlashlightItemId, 1);
        }

        bHadFlashlightItem = Inventory->Has(FlashlightItemId, 1);
        Inventory->OnInventoryChanged.AddDynamic(this, &ABryceCharacter::HandleInventoryChanged);
    }

    // verify flashlight starts like this
    bFlashlightOn = false;
    if (FlashlightLight)
    {
        FlashlightLight->SetVisibility(false);
        FlashlightLight->SetHiddenInGame(true);
    }


    BaseYawDeg = 0.f;
    CurrentBasePitch = IdlePitch;

	if (Camera)
	{
		Camera->SetFieldOfView(CameraFieldOfView);
		DefaultCameraRelativeLocation = Camera->GetRelativeLocation();
		DefaultCameraRelativeRotation = Camera->GetRelativeRotation();

		const float BrightnessValue = LoadSavedBrightnessValue();
		Camera->PostProcessBlendWeight = 1.0f;

		FPostProcessSettings& PPS = Camera->PostProcessSettings;
		PPS.bOverride_AutoExposureBias = true;
		PPS.AutoExposureBias = FMath::Lerp(-1.5f, 1.5f, BrightnessValue);

		PPS.bOverride_ColorGamma = true;
		const float GammaScale = FMath::Lerp(0.8f, 1.2f, BrightnessValue);
		PPS.ColorGamma = FVector4(GammaScale, GammaScale, GammaScale, 1.0f);
	}

    if (AController* C = GetController())
        C->SetControlRotation(FRotator(IdlePitch, BaseYawDeg, 0.f));

    APlayerController* PC = Cast<APlayerController>(GetController());
    if (PC)
    {
        PC->bShowMouseCursor = false;                // keep visible for click move
        PC->SetInputMode(FInputModeGameOnly());
    }
    
    if (DebugOverlay)
    {
        DebugOverlay->SetDevModeEnabled(bDevModeEnabled);
    }

    // crosshair
    if (CrosshairClass)
    {
        if (PC)
        {
            CrosshairInstance = CreateWidget<UCrosshairWidget>(PC, CrosshairClass);
            if (CrosshairInstance)
            {
                CrosshairInstance->AddToViewport(100); // below other UI
                CrosshairInstance->SetCrosshairVisible(true);
            }
        }
    }

    if (SanityWidgetClass)
    {
        SCREEN("SanityWidgetClass is set", FColor::White);
        if (PC)
        {
            USanityWidget* SanityHUD = CreateWidget<USanityWidget>(PC, SanityWidgetClass);
            if (SanityHUD)
            {
                SanityWidgetInstance = SanityHUD;
                SanityWidgetInstance->SetVisibility(ESlateVisibility::HitTestInvisible);
                SanityWidgetInstance->AddToViewport(450);

                if (SanityComponent)
                {
                    SanityWidgetInstance->BindToSanityComponent(SanityComponent);
                }
            }

        }
    }

    // Game and Dialogue Widgets
	if (PC)
	{
		UClass* NotifClass = GameNotificationWidgetClass ? GameNotificationWidgetClass.Get() : UGameNotificationWidget::StaticClass();
		GameNotificationInstance = CreateWidget<UGameNotificationWidget>(PC, NotifClass);
		if (GameNotificationInstance)
		{
			GameNotificationInstance->AddToViewport(150);
			GameNotificationInstance->SetVisibility(ESlateVisibility::Hidden);
			GameNotificationInstance->TakeWidget();
			GameNotificationInstance->TextBuffer();
		}
		UClass* DialogueClass = DialogueWidgetClass ? DialogueWidgetClass.Get() : UDialogueWidget::StaticClass();
		DialogueInstance = CreateWidget<UDialogueWidget>(PC, DialogueClass);
		if (DialogueInstance)
		{
			DialogueInstance->AddToViewport(140);
			DialogueInstance->SetVisibility(ESlateVisibility::Hidden);
			DialogueInstance->TakeWidget();
			DialogueInstance->TextBuffer();
		}
	}
    
    // Once timer hits 6 events called
	// Tutorial is triggered by OnNightStarted when bTutorialRequested is set by NightFlowSubsystem
}

bool ABryceCharacter::IsTutorialActive() const
{
	// Treat "requested" as active so systems can safely suppress enemies/inputs during the startup frame.
	return bTutorialRequested || (TutorialSequence && TutorialSequence->IsActive());
}

bool ABryceCharacter::IsComputerLockedByTutorial() const
{
	return TutorialSequence && TutorialSequence->IsComputerLocked();
}

bool ABryceCharacter::ShouldBlockTutorialInteractable(EInteractableZoneType ZoneType, const FText& ZoneName)
{
	return TutorialSequence && TutorialSequence->HandleInteractableZoneAttempt(ZoneType, ZoneName);
}

void ABryceCharacter::ShowGameNotification(const FText& Text)
{
    if (!GameNotificationInstance) return;
    GameNotificationInstance->Show(Text);
}

void ABryceCharacter::ShowGameNotificationCentered(const FText& Text)
{
    if (!GameNotificationInstance) return;
    GameNotificationInstance->ShowCentered(Text);
}

void ABryceCharacter::ShowGameNotificationTutorialTitle(const FText& Text, float DisplayDuration)
{
	if (!GameNotificationInstance) return;
	GameNotificationInstance->ShowTutorialTitle(Text, DisplayDuration);
}

void ABryceCharacter::ShowGameNotificationOnce(FName Id, const FText& Text)
{
    if (Id.IsNone() || ShownNotificationIds.Contains(Id)) return;
    ShownNotificationIds.Add(Id);
    ShowGameNotification(Text);
}


void ABryceCharacter::ShowMutedAudioEnemySpawnNotification()
{
	// The volume slider saves the requested value, so an intentional 0 can also drive visual enemy spawn warnings.
	// Reading the saved slider value lets us treat an intentional 0 as muted.
	if (LoadSavedMasterVolumeValue() > KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (!GameNotificationInstance)
	{
		return;
	}

	GameNotificationInstance->ClearQueueAndHide();
	GameNotificationInstance->Show(FText::FromString(TEXT("An enemy has spawned.")), 4.f);
}
void ABryceCharacter::ShowDialogue(const FText& Text, float DisplayDuration, FLinearColor TextColor)
{
    if (!DialogueInstance) return;
    DialogueInstance->Show(Text, DisplayDuration, TextColor);
}

void ABryceCharacter::CrosshairOff()
{
    ComputerUI.SetCrosshairVisible(false);
    RefreshCrosshairVisibility();
}

void ABryceCharacter::CrosshairOn()
{
    ComputerUI.SetCrosshairVisible(true);
    RefreshCrosshairVisibility();
}

void ABryceCharacter::SetComputerUIOpen(bool bOpen)
{
	const bool bWasOpen = ComputerUI.IsOpen();

	if (GameNotificationInstance)
	{
		GameNotificationInstance->SetBottomCenterUsesBlackBackground(bOpen);
	}

    if (bOpen)
    {
        ComputerUI.Open();
        if (!bWasOpen)
        {
        	ComputerUI.IncrementCounter();
        	OnPlayerOpenedComputer.Broadcast();
        }
    }
    else
    {
        ComputerUI.Close();
    }

    RefreshCrosshairVisibility();

	if (bWasOpen != ComputerUI.IsOpen())
	{
		OnComputerInterfaceStateChanged.Broadcast(ComputerUI.IsOpen());
	}
}


void ABryceCharacter::RefreshCrosshairVisibility()
{
    const bool WantCursor  =
        bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen;

    const bool bShouldShow = !WantCursor  && ComputerUI.IsCrosshairVisible();

    if (CrosshairInstance)
    {
        CrosshairInstance->SetCrosshairVisible(bShouldShow);
    }
}


void ABryceCharacter::SetupPlayerInputComponent(UInputComponent* IC)
{
    // note!!!! DO NOT CALL SUPER
    // we still want tab button for phone from the base class:

	IC->BindAction("TogglePhone", IE_Pressed, this, &ABryceCharacter::TogglePhone);
	
    IC->BindAction("FaceForward", IE_Pressed,  this, &ABryceCharacter::FaceForwardPressed);
    IC->BindAction("FaceForward", IE_Released, this, &ABryceCharacter::FaceForwardReleased);
    IC->BindAction("FaceLeft",    IE_Pressed,  this, &ABryceCharacter::FaceLeftPressed);
    IC->BindAction("FaceLeft",    IE_Released, this, &ABryceCharacter::FaceLeftReleased);
    IC->BindAction("FaceBack",    IE_Pressed,  this, &ABryceCharacter::FaceBackPressed);
    IC->BindAction("FaceBack",    IE_Released, this, &ABryceCharacter::FaceBackReleased);
    IC->BindAction("FaceRight",   IE_Pressed,  this, &ABryceCharacter::FaceRightPressed);
    IC->BindAction("FaceRight",   IE_Released, this, &ABryceCharacter::FaceRightReleased);

    IC->BindAction("ClickInteract", IE_Pressed, this, &ABryceCharacter::ClickInteract);
    IC->BindAction("CancelMove",    IE_Pressed, this, &ABryceCharacter::CancelMove);

    IC->BindAction("Interact", IE_Pressed, this, &ABryceCharacter::InteractPressed);

    {
        FInputActionBinding& InvBinding =
            IC->BindAction("ToggleInventory", IE_Pressed, this, &ABryceCharacter::ToggleInventory);
    
        InvBinding.bExecuteWhenPaused = true;
    }
    IC->BindAxis("TurnCamera", this, &ABryceCharacter::OnTurn);
    IC->BindAxis("LookUp",     this, &ABryceCharacter::OnLookUp);
    // flashlight toggle
    {
        FInputKeyBinding& FlashBind = IC->BindKey(EKeys::F, IE_Pressed, this, &ABryceCharacter::ToggleFlashlight);
        FlashBind.bExecuteWhenPaused = true;
    }


	FInputKeyBinding& DevMenuBind = IC->BindKey(EKeys::N, IE_Pressed, this, &ABryceCharacter::ToggleDevMenu);
	DevMenuBind.bExecuteWhenPaused = true;

    IC->BindKey(EKeys::O, IE_Pressed, this, &ABryceCharacter::TestStartDrain);
    IC->BindKey(EKeys::P, IE_Pressed, this, &ABryceCharacter::TestStopDrain);

    // Pause menu
    auto& PauseBind =
        IC->BindKey(EKeys::Escape, IE_Pressed, this, &ABryceCharacter::TogglePauseMenu);
    PauseBind.bExecuteWhenPaused = true;
    
    IC->BindKey(EKeys::F12, IE_Pressed, this, &ABryceCharacter::ToggleDebugOverlay);

	// Any keyboard key -> click sound (works while paused)
	FInputKeyBinding& AnyKeyBind =
		IC->BindKey(EKeys::AnyKey, IE_Pressed, this, &ABryceCharacter::OnAnyKeyPressed);

	AnyKeyBind.bExecuteWhenPaused = true;
	
    // Game over if in Dev mode
    // Game over debug key (works even while paused)
    {
        FInputKeyBinding& GameOverBind = IC->BindKey(EKeys::G, IE_Pressed, this, &ABryceCharacter::DevTriggerGameOver);
        GameOverBind.bExecuteWhenPaused = true;
    }
    // Testing Keys
    /*
    IC->BindKey(EKeys::One,   IE_Pressed, this, &ABryceCharacter::DemoTimeStart);
    IC->BindKey(EKeys::Two,   IE_Pressed, this, &ABryceCharacter::DemoTimePause);
    IC->BindKey(EKeys::Three, IE_Pressed, this, &ABryceCharacter::DemoTimeResume);
    IC->BindKey(EKeys::Four,  IE_Pressed, this, &ABryceCharacter::DemoTimeReset);
    IC->BindKey(EKeys::Five,   IE_Pressed, this, &ABryceCharacter::DemoTimeAdd15Min);
    IC->BindKey(EKeys::Six, IE_Pressed, this, &ABryceCharacter::DemoTimeSub15Min);
    IC->BindKey(EKeys::Seven, IE_Pressed, this, &ABryceCharacter::DemoTimeStartNextNight);
    IC->BindKey(EKeys::Eight,  IE_Pressed, this, &ABryceCharacter::DemoTimeAdd30RealSeconds);
    */
}

void ABryceCharacter::KeyW(bool P){ if (bIsResting) return; if (bMoving || bRequireKeyRepress) return; if (TutorialSequence && TutorialSequence->IsFullyLocked()) return; bW=P; if (P) OnPlayerWASDPressed.Broadcast(); }
void ABryceCharacter::KeyA(bool P){ if (bIsResting) return; if (bMoving || bRequireKeyRepress) return; if (TutorialSequence && TutorialSequence->IsFullyLocked()) return; bA=P; if (P) OnPlayerWASDPressed.Broadcast(); }
void ABryceCharacter::KeyS(bool P){ if (bIsResting) return; if (bMoving || bRequireKeyRepress) return; if (TutorialSequence && TutorialSequence->IsFullyLocked()) return; bS=P; if (P) OnPlayerWASDPressed.Broadcast(); }
void ABryceCharacter::KeyD(bool P){ if (bIsResting) return; if (bMoving || bRequireKeyRepress) return; if (TutorialSequence && TutorialSequence->IsFullyLocked()) return; bD=P; if (P) OnPlayerWASDPressed.Broadcast(); }

void ABryceCharacter::FaceForwardPressed(){ KeyW(true); }
void ABryceCharacter::FaceForwardReleased(){ if (bRequireKeyRepress) bRequireKeyRepress=false; bW=false; }
void ABryceCharacter::FaceLeftPressed(){ KeyA(true); }
void ABryceCharacter::FaceLeftReleased(){ if (bRequireKeyRepress) bRequireKeyRepress=false; bA=false; }
void ABryceCharacter::FaceBackPressed(){ KeyS(true); }
void ABryceCharacter::FaceBackReleased(){ if (bRequireKeyRepress) bRequireKeyRepress=false; bS=false; }
void ABryceCharacter::FaceRightPressed(){ KeyD(true); }
void ABryceCharacter::FaceRightReleased(){ if (bRequireKeyRepress) bRequireKeyRepress=false; bD=false; }

bool ABryceCharacter::ComputeDesiredYawFromKeys(float& OutYawDeg) const
{
    const int32 vx = (bW ? 1 : 0) + (bS ? -1 : 0); // forward/back
    const int32 vy = (bD ? 1 : 0) + (bA ? -1 : 0); // right/left

    if (vx == 0 && vy == 0)
    {
        OutYawDeg = BaseYawDeg;
        return true;
    }

    const float angle   = FMath::RadiansToDegrees(FMath::Atan2((float)vy, (float)vx));
    const int32 snapped = FMath::RoundToInt(angle / 45.f) * 45;
    OutYawDeg = BaseYawDeg + (float)snapped;
    return true;
}

bool ABryceCharacter::TraceCenter(FHitResult& OutHit, const TArray<AActor*>& ActorsToIgnore) const
{
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        int32 SX=0, SY=0; PC->GetViewportSize(SX,SY);

        FVector Origin, Dir;
        if (!PC->DeprojectScreenPositionToWorld(float(SX)*0.5f, float(SY)*0.5f, Origin, Dir))
            return false;

        const FVector Start = Origin;
        const FVector End   = Start + Dir * 20000.f;

        FCollisionQueryParams Params(SCENE_QUERY_STAT(BryceTrace), true, this);
        for (AActor* Ign : ActorsToIgnore)
        {
            if (Ign) Params.AddIgnoredActor(Ign);
        }
        return GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, Params);
    }
    return false;
}

void ABryceCharacter::ClearInteractableZoneHighlight()
{
    if (FocusedHighlightZone.IsValid())
    {
        FocusedHighlightZone->SetHighlightedSimple(false);
    }
    if (FocusedHighlightPickup.IsValid())
    {
        FocusedHighlightPickup->SetHighlightedSimple(false);
    }
    FocusedHighlightZone = nullptr;
    FocusedHighlightPickup = nullptr;
}

void ABryceCharacter::UpdateInteractableZoneHighlight()
{
    if (!bEnableInteractableZoneHighlight)
    {
        ClearInteractableZoneHighlight();
        return;
    }

    // don't highlight while any UI that uses the cursor is open
    const bool bUIActive = bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen || bIsPauseMenuOpen;
    if (bUIActive)
    {
        ClearInteractableZoneHighlight();
        return;
    }
    // same gate for tutorial in case it needs to be disabled
    if (TutorialSequence && TutorialSequence->IsClickToMoveLocked())
    {
        ClearInteractableZoneHighlight();
        return;
    }

    // don't highlight where we are
    TArray<AActor*> Ignore;
    {
        TArray<AActor*> Overlaps;
        GetOverlappingActors(Overlaps, AInteractableZone::StaticClass());
        for (AActor* A : Overlaps)
        {
            Ignore.Add(A);
        }
    }

    FHitResult Hit;
    if (!TraceCenter(Hit, Ignore))
    {
        ClearInteractableZoneHighlight();
        return;
    }

    AInteractableZone* HitZone = nullptr;
    AItemPickup* HitPickup = nullptr;
    if (AActor* HitActor = Hit.GetActor())
    {
        HitZone = Cast<AInteractableZone>(HitActor);
        HitPickup = Cast<AItemPickup>(HitActor);
        if (!HitZone && Hit.GetComponent())
        {
            HitZone = Cast<AInteractableZone>(Hit.GetComponent()->GetOwner());
        }
        if (!HitPickup && Hit.GetComponent())
        {
            HitPickup = Cast<AItemPickup>(Hit.GetComponent()->GetOwner());
        }
    }

    if (HitZone && InteractableZoneHighlightMaxDistance > 0.f && Hit.Distance > InteractableZoneHighlightMaxDistance)
    {
        HitZone = nullptr;
    }
    if (HitPickup && InteractableZoneHighlightMaxDistance > 0.f && Hit.Distance > InteractableZoneHighlightMaxDistance)
    {
        HitPickup = nullptr;
    }

    AInteractableZone* Prev = FocusedHighlightZone.Get();
    AItemPickup* PrevPickup = FocusedHighlightPickup.Get();
    if (Prev == HitZone && PrevPickup == HitPickup)
    {
        if (Prev)
        {
            if (bUseZoneDefaultHighlightColor)
            {
                Prev->SetHighlighted(true, FLinearColor::White, false);
            }
            else
            {
                Prev->SetHighlighted(true, InteractableZoneHighlightColor, true);
            }
        }
        if (PrevPickup)
        {
            if (bUseZoneDefaultHighlightColor)
            {
                PrevPickup->SetHighlighted(true, FLinearColor::White, false);
            }
            else
            {
                PrevPickup->SetHighlighted(true, InteractableZoneHighlightColor, true);
            }
        }
        return;
    }

    if (Prev)
    {
        Prev->SetHighlightedSimple(false);
    }
    if (PrevPickup)
    {
        PrevPickup->SetHighlightedSimple(false);
    }

    FocusedHighlightZone = HitZone;
    FocusedHighlightPickup = HitPickup;
    if (HitZone)
    {
        if (bUseZoneDefaultHighlightColor)
        {
            HitZone->SetHighlighted(true, FLinearColor::White, false);
        }
        else
        {
            HitZone->SetHighlighted(true, InteractableZoneHighlightColor, true);
        }
    }
    if (HitPickup)
    {
        if (bUseZoneDefaultHighlightColor)
        {
            HitPickup->SetHighlighted(true, FLinearColor::White, false);
        }
        else
        {
            HitPickup->SetHighlighted(true, InteractableZoneHighlightColor, true);
        }
    }
}

AInteractableZone* ABryceCharacter::GetOverlappedZone() const
{
    TArray<AActor*> Overlaps;
    GetOverlappingActors(Overlaps, AInteractableZone::StaticClass());
    for (AActor* A : Overlaps)
    {
        if (AInteractableZone* Z = Cast<AInteractableZone>(A))
            return Z;
    }
    return nullptr;
}

float ABryceCharacter::ComputeFaceYawFromApproach(AInteractableZone* Zone, const FVector& ApproachDir) const
{
    if (!Zone) return GetControlRotation().Yaw;

    const FTransform T = Zone->GetActorTransform();

    const FVector Local = T.InverseTransformVectorNoScale(ApproachDir.GetSafeNormal());
    const float ax = FMath::Abs(Local.X);
    const float ay = FMath::Abs(Local.Y);

    FVector LocalFaceNormal(0,0,0);
    if (ax >= ay)
    {
        LocalFaceNormal = (Local.X >= 0.f) ? FVector(1,0,0) : FVector(-1,0,0);
    }
    else
    {
        LocalFaceNormal = (Local.Y >= 0.f) ? FVector(0,1,0) : FVector(0,-1,0);
    }

    const FVector WorldTowardFace = T.TransformVectorNoScale(LocalFaceNormal);
    return (-WorldTowardFace).Rotation().Yaw;
}

// manual coordinates
bool ABryceCharacter::GetFixedZoneTarget(const AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const
{
    if (!Zone)
    {
        return false;
    }

    FVector FixedTarget = FVector::ZeroVector;
    switch (Zone->GetZoneType())
    {
    case EInteractableZoneType::BedRest:
        FixedTarget = BedZoneTargetWorld;
        break;
    case EInteractableZoneType::Computer:
        FixedTarget = ComputerZoneTargetWorld;
        break;
    case EInteractableZoneType::WindowBarricade:
        FixedTarget = WindowZoneTargetWorld;
        break;
    case EInteractableZoneType::Server:
        FixedTarget = ServerZoneTargetWorld;
        break;
    case EInteractableZoneType::Door:
        FixedTarget = DoorZoneTargetWorld;
        break;
    default:
        return false;
    }

    const UBoxComponent* Box = Zone->FindComponentByClass<UBoxComponent>();
    if (!Box)
    {
        OutPos = FixedTarget;

        FVector ToZone = Zone->GetActorLocation() - FixedTarget;
        ToZone.Z = 0.f;
        OutYaw = ToZone.IsNearlyZero() ? GetControlRotation().Yaw : ToZone.Rotation().Yaw;
        return true;
    }

    const FTransform T = Box->GetComponentTransform();
    const FVector TargetLocal = T.InverseTransformPositionNoScale(FixedTarget);

    const float AbsX = FMath::Abs(TargetLocal.X);
    const float AbsY = FMath::Abs(TargetLocal.Y);
    const int32 Axis = (AbsX >= AbsY) ? 0 : 1;
    const float Sign = (Axis == 0)
        ? (TargetLocal.X >= 0.f ? 1.f : -1.f)
        : (TargetLocal.Y >= 0.f ? 1.f : -1.f);

    FVector FaceNormalLocal(0.f, 0.f, 0.f);
    FaceNormalLocal[Axis] = Sign;
    const FVector FaceNormalWorld = T.TransformVectorNoScale(FaceNormalLocal).GetSafeNormal();

    OutPos = FixedTarget;
    OutYaw = (-FaceNormalWorld).Rotation().Yaw;
    return true;
}

bool ABryceCharacter::GetZoneDockFromPlayerSide(const AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const
{
    if (!Zone) return false;

    if (GetFixedZoneTarget(Zone, OutPos, OutYaw))
    {
        return true;
    }

    const UBoxComponent* Box = Zone->FindComponentByClass<UBoxComponent>();
    if (!Box) return false;

    const FTransform T = Box->GetComponentTransform();
    const FVector    Ext = Box->GetScaledBoxExtent();

    const FVector PlayerLocal = T.InverseTransformPositionNoScale(GetActorLocation());

    const float ax = FMath::Abs(PlayerLocal.X);
    const float ay = FMath::Abs(PlayerLocal.Y);
    const int   Axis = (ax >= ay) ? 0 : 1;
    const float Sign = (Axis == 0 ? (PlayerLocal.X >= 0.f ? 1.f : -1.f)
                                  : (PlayerLocal.Y >= 0.f ? 1.f : -1.f));

    FVector FaceCenterLocal(0,0,0); FaceCenterLocal[Axis] = Sign * Ext[Axis];
    const FVector FaceCenterWorld = T.TransformPositionNoScale(FaceCenterLocal);

    FVector FaceNormalLocal(0,0,0); FaceNormalLocal[Axis] = Sign;
    const FVector FaceNormalWorld = T.TransformVectorNoScale(FaceNormalLocal).GetSafeNormal();

    FVector Dock = FaceCenterWorld - FaceNormalWorld * FMath::Max(0.0f, ZoneOverlapDepth);
    Dock.Z = GetActorLocation().Z;

    OutYaw = (-FaceNormalWorld).Rotation().Yaw;  // face into the face, prevents 180 flip
    OutPos = Dock;
    return true;
}

bool ABryceCharacter::GetDockFromBox(const UBoxComponent* Box, FVector& OutPos, float& OutYaw) const
{
    if (!Box) return false;

    const FTransform T = Box->GetComponentTransform();
    const FVector    Ext = Box->GetScaledBoxExtent();

    const FVector PlayerLocal = T.InverseTransformPositionNoScale(GetActorLocation());

    const float ax = FMath::Abs(PlayerLocal.X);
    const float ay = FMath::Abs(PlayerLocal.Y);
    const int   Axis = (ax >= ay) ? 0 : 1;
    const float Sign = (Axis == 0 ? (PlayerLocal.X >= 0.f ? 1.f : -1.f)
                                  : (PlayerLocal.Y >= 0.f ? 1.f : -1.f));

    FVector FaceCenterLocal(0,0,0); FaceCenterLocal[Axis] = Sign * Ext[Axis];
    const FVector FaceCenterWorld = T.TransformPositionNoScale(FaceCenterLocal);

    FVector FaceNormalLocal(0,0,0); FaceNormalLocal[Axis] = Sign;
    const FVector FaceNormalWorld = T.TransformVectorNoScale(FaceNormalLocal).GetSafeNormal();

    float CapR, CapH;
    GetCapsuleComponent()->GetScaledCapsuleSize(CapR, CapH);
    const float Epsilon = FMath::Clamp(ZoneOverlapDepth, 0.f, CapR - 0.1f);

    FVector Dock = FaceCenterWorld + FaceNormalWorld * FMath::Max(0.f, CapR - Epsilon);
    Dock.Z = GetActorLocation().Z;

    OutYaw = (-FaceNormalWorld).Rotation().Yaw;
    OutPos = Dock;
    return true;
}

void ABryceCharacter::ClickInteract()
{
	if (TutorialSequence && TutorialSequence->IsClickToMoveLocked())
	{
		return;
	}

	if (bIsResting)
	{
		return;
	}

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }

    TArray<AActor*> Ignore;
    {
        TArray<AActor*> Overlaps;
        GetOverlappingActors(Overlaps, AInteractableZone::StaticClass());
        for (AActor* A : Overlaps)
        {
            Ignore.Add(A);
        }
    }

    FHitResult Hit;
    if (!TraceCenter(Hit, Ignore)) return;
    
    if (AActor* HitActor = Hit.GetActor())
    {
        ARadarEnemy* RadarHit = Cast<ARadarEnemy>(HitActor);
        if (!RadarHit && Hit.GetComponent())
        {
            RadarHit = Cast<ARadarEnemy>(Hit.GetComponent()->GetOwner());
        }

        if (RadarHit)
        {
            TArray<AActor*> IgnoreRadar = Ignore;
            IgnoreRadar.Add(RadarHit);

            FHitResult Behind;
            if (!TraceCenter(Behind, IgnoreRadar))
            {
                return; // clicked only the enemy, do nothing
            }

            Hit = Behind; // use the hit behind the enemy
        }
    }
    // item pickup click-move
    if (AActor* HitActor = Hit.GetActor())
    {
        AItemPickup* Pickup = Cast<AItemPickup>(HitActor);
        if (!Pickup && Hit.GetComponent())
        {
            Pickup = Cast<AItemPickup>(Hit.GetComponent()->GetOwner());
        }

        if (Pickup)
        {
            FVector DockPos;
            float   DockYaw = GetControlRotation().Yaw;

            if (!GetDockFromBox(Pickup->InteractBox, DockPos, DockYaw))
            {
                DockPos = Pickup->GetActorLocation();
                DockPos.Z = GetActorLocation().Z;

                FVector ToP = Pickup->GetActorLocation() - GetActorLocation();
                ToP.Z = 0.f;
                DockYaw = ToP.IsNearlyZero() ? GetControlRotation().Yaw : ToP.Rotation().Yaw;
            }

            PendingPickup = Pickup;

            ApproachDirWorld = FRotationMatrix(FRotator(0.f, DockYaw, 0.f)).GetUnitAxis(EAxis::X);
            ArrivalYawDeg    = DockYaw;

            FVector ToDest = DockPos - GetActorLocation(); ToDest.Z = 0.f;
            TravelYawDeg   = ToDest.IsNearlyZero() ? GetControlRotation().Yaw : ToDest.Rotation().Yaw;

            MoveTarget         = DockPos;
            bMoving            = true;
            bRequireKeyRepress = true;
            bW=bA=bS=bD=false;
            return;
        }

        // zone click-move
        if (AInteractableZone* Zone = Cast<AInteractableZone>(HitActor))
        {
            FVector DockPos;
            float   DockYaw = GetControlRotation().Yaw;

            if (!GetZoneDockFromPlayerSide(Zone, DockPos, DockYaw))
            {
                DockPos = Zone->GetActorLocation();
                DockPos.Z = GetActorLocation().Z;

                FVector ToZone = Zone->GetActorLocation() - GetActorLocation();
                ToZone.Z = 0.f;
                DockYaw = ToZone.IsNearlyZero() ? GetControlRotation().Yaw : ToZone.Rotation().Yaw;
            }

            ActiveMoveZone = Zone;

            ApproachDirWorld = FRotationMatrix(FRotator(0.f, DockYaw, 0.f)).GetUnitAxis(EAxis::X);
            ArrivalYawDeg    = DockYaw;

            FVector ToDest = DockPos - GetActorLocation(); ToDest.Z = 0.f;
            TravelYawDeg   = ToDest.IsNearlyZero() ? GetControlRotation().Yaw : ToDest.Rotation().Yaw;

            MoveTarget         = DockPos;
            bMoving            = true;
            bRequireKeyRepress = true;
            bW=bA=bS=bD=false;
            OnPlayerClickedToMove.Broadcast();
            return;
        }
    }

    // Anything else: do nothing
}


void ABryceCharacter::InteractPressed()
{
    SCREEN("Interact pressed", FColor::Yellow);

	if (bIsResting)
	{
		if (TutorialSequence && TutorialSequence->IsActive()) return;
		EndResting();
		return;
	}

    if (bIsInventoryOpen)
        return;
    
    if (UWorld* World = GetWorld())
    {
        const float PickupRadius = 120.f;
        const FVector Center = GetActorLocation();

        TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
        ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));

        TArray<AActor*> ActorsToIgnore;
        ActorsToIgnore.Add(this);

        TArray<AActor*> Hits;
        const bool bHitSomething = UKismetSystemLibrary::SphereOverlapActors(
            World,
            Center,
            PickupRadius,
            ObjectTypes,
            AItemPickup::StaticClass(),
            ActorsToIgnore,
            Hits
        );

        if (bHitSomething && Hits.Num() > 0)
        {
            SCREEN("Found pickup(s) in radius", FColor::Orange);

            for (AActor* A : Hits)
            {
                if (AItemPickup* Pickup = Cast<AItemPickup>(A))
                {
                    if (Pickup->TryPickup(this))
                    {
                    	return;
                    }
                    return;
                }
            }
        }
        else
        {
            SCREEN("No pickups in radius", FColor::Silver);
        }
    }
    
    if (bIsRadarOpen) return;
    return;
}


void ABryceCharacter::CancelMove()
{
	if (bIsResting)
	{
		return;
	}

    bMoving = false;
}

void ABryceCharacter::UpdateRotations(float DT)
{
    AController* C = GetController();
    if (!C) return;

    const FRotator Current = C->GetControlRotation();
    float DesiredYaw = Current.Yaw;
    float TargetPitch = Current.Pitch;

    if (bIsResting)
    {
        LookYawOffset = 0.f;
        LookPitchOffset = 0.f;
        TargetLookYaw = 0.f;
        TargetLookPitch = 0.f;

        CurrentBasePitch = FMath::FInterpTo(CurrentBasePitch, RestingPitch, DT, BasePitchInterpSpeed);
        DesiredYaw = BaseYawDeg;
        TargetPitch = CurrentBasePitch;
    }
    else
    {
        LookYawOffset   = TargetLookYaw;
        LookPitchOffset = TargetLookPitch;

        const float TargetBase = bMoving ? RunningPitch : IdlePitch;
        CurrentBasePitch = FMath::FInterpTo(CurrentBasePitch, TargetBase, DT, BasePitchInterpSpeed);
        TargetPitch = CurrentBasePitch + LookPitchOffset;

        if (bMoving)
        {
            DesiredYaw = TravelYawDeg + LookYawOffset; // face travel direction during move
        }
        else
        {
            float KeyYaw = BaseYawDeg;
            ComputeDesiredYawFromKeys(KeyYaw);
            DesiredYaw = KeyYaw + LookYawOffset;
        }
    }

    DesiredYaw += CurrentHallucinationShakeYaw;
    TargetPitch += CurrentHallucinationShakePitch;

    FRotator Target(TargetPitch, DesiredYaw, 0.f);
    FRotator NewRot = FMath::RInterpTo(Current, Target, DT, YawInterpSpeed);
    NewRot.Pitch    = FMath::FInterpTo(Current.Pitch, TargetPitch, DT, PitchInterpSpeed);
    C->SetControlRotation(NewRot);
}

void ABryceCharacter::OpenRadarUI(APlayerController* PC)
{
    if (!PC || bIsRadarOpen || !RadarWidgetClass) return;

    // Enemy UIs that do not pause time must not compete with phone/computer focus.
    // Close any non-pausing UI first to prevent focus/input bugs (e.g., missing/"invisible" AnswerBox).
    ForceCloseNonPausedUIForEnemyAttack(false);

    RadarWidgetInstance = CreateWidget<URadarWidget>(PC, RadarWidgetClass);
    if (!RadarWidgetInstance) return;

    RadarWidgetInstance->OnClosed.AddDynamic(this, &ABryceCharacter::HandleRadarClosed);
    RadarWidgetInstance->AddToViewport(10);

    bIsRadarOpen = true;

	// begin sanity drain while the player is inside the radar tuning puzzle
	bRadarPuzzleDrainActive = true;
	RadarPuzzleDrainAccumSeconds = 0.f;
	RadarPuzzleElapsedSeconds = 0.f;
	UE_LOG(LogTemp, Verbose, TEXT("[Radar] Opened radar puzzle. Starting sanity drain at %.3f / sec (tick=%.2fs)"),
		RadarPuzzleSanityDrainPerSecond,
		RadarPuzzleSanityDrainTickInterval);

    RefreshCrosshairVisibility();

    PC->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
	// focus the actual input box so keyboard entry is immediate and the box renders its focused style
	if (RadarWidgetInstance->AnswerBox)
	{
		Mode.SetWidgetToFocus(RadarWidgetInstance->AnswerBox->TakeWidget());
	}
	else
	{
		Mode.SetWidgetToFocus(RadarWidgetInstance->TakeWidget());
	}
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);

	if (RadarWidgetInstance->AnswerBox)
	{
		RadarWidgetInstance->AnswerBox->SetVisibility(ESlateVisibility::Visible);
		RadarWidgetInstance->AnswerBox->SetUserFocus(PC);
		RadarWidgetInstance->AnswerBox->SetKeyboardFocus();
	}
}

void ABryceCharacter::CloseRadarUI(APlayerController* PC)
{
    if (RadarWidgetInstance)
    {
        RadarWidgetInstance->RemoveFromParent();
        RadarWidgetInstance = nullptr;
    }
    bIsRadarOpen = false;
    // stop drain if ui closes
	bRadarPuzzleDrainActive = false;
	RadarPuzzleDrainAccumSeconds = 0.f;
	RadarPuzzleElapsedSeconds = 0.f;

    RefreshCrosshairVisibility();

    if (PC)
    {
        PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen);
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void ABryceCharacter::HandleRadarClosed()
{
	const float Elapsed = RadarPuzzleElapsedSeconds;
	const float ApproxDrain = RadarPuzzleSanityDrainPerSecond * Elapsed;

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        CloseRadarUI(PC);
    }
    if (RadarEnemyForWidget.IsValid())
    {
        RadarEnemyForWidget->Destroy();
        RadarEnemyForWidget = nullptr;
    }

	UE_LOG(LogTemp, Log, TEXT("[Radar] Puzzle closed. Time inside: %.2fs (approx drain: %.2f)"), Elapsed, ApproxDrain);
}


void ABryceCharacter::OpenInventoryApp(APlayerController* PC)
{
    if (!PC) PC = Cast<APlayerController>(GetController());
    if (!PC || bIsInventoryOpen || !InventoryWidgetClass) return;

    InventoryWidgetInstance = CreateWidget<UInventoryAppWidget>(PC, InventoryWidgetClass);
    if (!InventoryWidgetInstance) return;

    InventoryWidgetInstance->AddToViewport(10);

    bIsInventoryOpen = true;
    RefreshCrosshairVisibility();

    PC->bShowMouseCursor = true;

    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetWidgetToFocus(InventoryWidgetInstance->TakeWidget());
    PC->SetInputMode(Mode);
    PC->SetPause(true);

	OnPlayerOpenedInventory.Broadcast();
}


void ABryceCharacter::CloseInventoryApp(APlayerController* PC)
{
    if (InventoryWidgetInstance)
    {
        InventoryWidgetInstance->RemoveFromParent();
        InventoryWidgetInstance = nullptr;
    }
    bIsInventoryOpen = false;
    RefreshCrosshairVisibility();

    if (!PC) PC = Cast<APlayerController>(GetController());
    if (PC)
    {
        PC->SetPause(false);

        PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen || bIsGameOver);

        if (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen)
        {
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            PC->SetInputMode(Mode);
        }
        else
        {
            PC->SetInputMode(FInputModeGameOnly());
        }
    }

	OnPlayerClosedInventory.Broadcast();
}

// Setting up the point to TimeCounter
UElapsedTimeCounter* ABryceCharacter::TimeCounter() const
{
    if (UWorld* World = GetWorld())
    {
        return World->GetSubsystem<UElapsedTimeCounter>();
    }
    return nullptr;
}


bool ABryceCharacter::IsRadarNightEnabled(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return bEnableRadarNight2;
	case 3: return bEnableRadarNight3;
	case 1:
	default: return bEnableRadarNight1;
	}
}

TSubclassOf<ARadarEnemy> ABryceCharacter::GetRadarEnemyClassForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarEnemyNight2Class ? RadarEnemyNight2Class : RadarEnemyClass;
	case 3: return RadarEnemyNight3Class ? RadarEnemyNight3Class : RadarEnemyClass;
	case 1:
	default: return RadarEnemyClass;
	}
}

int32 ABryceCharacter::GetRadarStartHourForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2StartHour24;
	case 3: return RadarNight3StartHour24;
	case 1:
	default: return RadarNight1StartHour24;
	}
}

int32 ABryceCharacter::GetRadarStartMinuteForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2StartMinute;
	case 3: return RadarNight3StartMinute;
	case 1:
	default: return RadarNight1StartMinute;
	}
}

float ABryceCharacter::GetRadarForcePuzzleAfterSecondsForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2ForcePuzzleAfterSeconds;
	case 3: return RadarNight3ForcePuzzleAfterSeconds;
	case 1:
	default: return RadarNight1ForcePuzzleAfterSeconds;
	}
}

float ABryceCharacter::GetRadarFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2FirstSpawnDelayMinMinutes;
	case 3: return RadarNight3FirstSpawnDelayMinMinutes;
	case 1:
	default: return RadarNight1FirstSpawnDelayMinMinutes;
	}
}

float ABryceCharacter::GetRadarFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2FirstSpawnDelayMaxMinutes;
	case 3: return RadarNight3FirstSpawnDelayMaxMinutes;
	case 1:
	default: return RadarNight1FirstSpawnDelayMaxMinutes;
	}
}

float ABryceCharacter::GetRadarSpawnIntervalMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnIntervalMinMinutes;
	case 3: return RadarNight3SpawnIntervalMinMinutes;
	case 1:
	default: return RadarNight1SpawnIntervalMinMinutes;
	}
}

float ABryceCharacter::GetRadarSpawnIntervalMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnIntervalMaxMinutes;
	case 3: return RadarNight3SpawnIntervalMaxMinutes;
	case 1:
	default: return RadarNight1SpawnIntervalMaxMinutes;
	}
}

float ABryceCharacter::GetRadarSpawnMinDistanceForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnMinDistance;
	case 3: return RadarNight3SpawnMinDistance;
	case 1:
	default: return RadarSpawnMinDistance;
	}
}

float ABryceCharacter::GetRadarSpawnMaxDistanceForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnMaxDistance;
	case 3: return RadarNight3SpawnMaxDistance;
	case 1:
	default: return RadarSpawnMaxDistance;
	}
}

float ABryceCharacter::GetRadarSpawnCollisionRadiusForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnCollisionRadius;
	case 3: return RadarNight3SpawnCollisionRadius;
	case 1:
	default: return RadarSpawnCollisionRadius;
	}
}

int32 ABryceCharacter::GetRadarSpawnMaxAttemptsForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return RadarNight2SpawnMaxAttempts;
	case 3: return RadarNight3SpawnMaxAttempts;
	case 1:
	default: return RadarSpawnMaxAttempts;
	}
}

bool ABryceCharacter::IsJumpscareNightEnabled(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return bEnableJumpscareNight2;
	case 3: return bEnableJumpscareNight3;
	case 1:
	default: return bEnableJumpscareNight1;
	}
}

TSubclassOf<AJumpscareEnemy> ABryceCharacter::GetJumpscareEnemyClassForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareEnemyNight2Class ? JumpscareEnemyNight2Class : JumpscareEnemyClass;
	case 3: return JumpscareEnemyNight3Class ? JumpscareEnemyNight3Class : JumpscareEnemyClass;
	case 1:
	default: return JumpscareEnemyClass;
	}
}

int32 ABryceCharacter::GetJumpscareStartHourForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2StartHour24;
	case 3: return JumpscareNight3StartHour24;
	case 1:
	default: return JumpscareNight1StartHour24;
	}
}

int32 ABryceCharacter::GetJumpscareStartMinuteForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2StartMinute;
	case 3: return JumpscareNight3StartMinute;
	case 1:
	default: return JumpscareNight1StartMinute;
	}
}

float ABryceCharacter::GetJumpscareBeginApproachAfterSecondsForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2BeginApproachAfterSeconds;
	case 3: return JumpscareNight3BeginApproachAfterSeconds;
	case 1:
	default: return JumpscareNight1BeginApproachAfterSeconds;
	}
}

float ABryceCharacter::GetJumpscareFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2FirstSpawnDelayMinMinutes;
	case 3: return JumpscareNight3FirstSpawnDelayMinMinutes;
	case 1:
	default: return JumpscareNight1FirstSpawnDelayMinMinutes;
	}
}

float ABryceCharacter::GetJumpscareFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2FirstSpawnDelayMaxMinutes;
	case 3: return JumpscareNight3FirstSpawnDelayMaxMinutes;
	case 1:
	default: return JumpscareNight1FirstSpawnDelayMaxMinutes;
	}
}

float ABryceCharacter::GetJumpscareSpawnIntervalMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnIntervalMinMinutes;
	case 3: return JumpscareNight3SpawnIntervalMinMinutes;
	case 1:
	default: return JumpscareNight1SpawnIntervalMinMinutes;
	}
}

float ABryceCharacter::GetJumpscareSpawnIntervalMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnIntervalMaxMinutes;
	case 3: return JumpscareNight3SpawnIntervalMaxMinutes;
	case 1:
	default: return JumpscareNight1SpawnIntervalMaxMinutes;
	}
}

float ABryceCharacter::GetJumpscareSpawnMinDistanceForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnMinDistance;
	case 3: return JumpscareNight3SpawnMinDistance;
	case 1:
	default: return JumpscareSpawnMinDistance;
	}
}

float ABryceCharacter::GetJumpscareSpawnMaxDistanceForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnMaxDistance;
	case 3: return JumpscareNight3SpawnMaxDistance;
	case 1:
	default: return JumpscareSpawnMaxDistance;
	}
}

float ABryceCharacter::GetJumpscareSpawnCollisionRadiusForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnCollisionRadius;
	case 3: return JumpscareNight3SpawnCollisionRadius;
	case 1:
	default: return JumpscareSpawnCollisionRadius;
	}
}

int32 ABryceCharacter::GetJumpscareSpawnMaxAttemptsForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return JumpscareNight2SpawnMaxAttempts;
	case 3: return JumpscareNight3SpawnMaxAttempts;
	case 1:
	default: return JumpscareSpawnMaxAttempts;
	}
}


bool ABryceCharacter::IsStalkerNightEnabled(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return bEnableStalkerNight2;
	case 3: return bEnableStalkerNight3;
	case 1:
	default: return bEnableStalkerNight1;
	}
}

TSubclassOf<AStalkerEnemy> ABryceCharacter::GetStalkerEnemyClassForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerEnemyNight2Class ? StalkerEnemyNight2Class : StalkerEnemyClass;
	case 3: return StalkerEnemyNight3Class ? StalkerEnemyNight3Class : StalkerEnemyClass;
	case 1:
	default: return StalkerEnemyClass;
	}
}

int32 ABryceCharacter::GetStalkerStartHourForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2StartHour24;
	case 3: return StalkerNight3StartHour24;
	case 1:
	default: return StalkerNight1StartHour24;
	}
}

int32 ABryceCharacter::GetStalkerStartMinuteForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2StartMinute;
	case 3: return StalkerNight3StartMinute;
	case 1:
	default: return StalkerNight1StartMinute;
	}
}

float ABryceCharacter::GetStalkerWarningDurationSecondsForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2WarningDurationSeconds;
	case 3: return StalkerNight3WarningDurationSeconds;
	case 1:
	default: return StalkerNight1WarningDurationSeconds;
	}
}

float ABryceCharacter::GetStalkerFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2FirstSpawnDelayMinMinutes;
	case 3: return StalkerNight3FirstSpawnDelayMinMinutes;
	case 1:
	default: return StalkerNight1FirstSpawnDelayMinMinutes;
	}
}

float ABryceCharacter::GetStalkerFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2FirstSpawnDelayMaxMinutes;
	case 3: return StalkerNight3FirstSpawnDelayMaxMinutes;
	case 1:
	default: return StalkerNight1FirstSpawnDelayMaxMinutes;
	}
}

float ABryceCharacter::GetStalkerSpawnIntervalMinMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2SpawnIntervalMinMinutes;
	case 3: return StalkerNight3SpawnIntervalMinMinutes;
	case 1:
	default: return StalkerNight1SpawnIntervalMinMinutes;
	}
}

float ABryceCharacter::GetStalkerSpawnIntervalMaxMinutesForNight(int32 NightNumber) const
{
	switch (NightNumber)
	{
	case 2: return StalkerNight2SpawnIntervalMaxMinutes;
	case 3: return StalkerNight3SpawnIntervalMaxMinutes;
	case 1:
	default: return StalkerNight1SpawnIntervalMaxMinutes;
	}
}

void ABryceCharacter::OnNightStarted(int32 NightNumber)
{
    CurrentNightNumber = FMath::Max(1, NightNumber);

    if (bIsPauseMenuOpen)
    {
        ClosePauseMenu();
    }

    if (bIsDevMenuOpen)
    {
        CloseDevMenu();
    }

    APlayerController* PC = Cast<APlayerController>(GetController());
    
    if (bIsInventoryOpen)
    {
        CloseInventoryApp(PC);
    }
    
    if (bIsRadarOpen)
    {
        CloseRadarUI(PC);
    }
    if (PC)
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }

    if (bTutorialRequested && TutorialSequence)
    {
        bTutorialRequested = false;
        if (Inventory->Has(BrokenFlashlightItemId, 1))
        {
            Inventory->Remove(BrokenFlashlightItemId, 1);
        }
        TutorialSequence->ForceStart();
    }

    if (TutorialSequence && TutorialSequence->IsActive())
    {
        TutorialSequence->PauseGameSystems();
    }

    // Start natural sanity drain driver for the night (drain only runs while the night clock is running)
	bSanityNightActive = true;
	NaturalDrainUpdateAccumSeconds = NaturalSanityDrainUpdateIntervalSeconds; // force an immediate rate update
	if (SanityComponent)
	{
		SanityComponent->SetPersistentDrainActive(true);
	}

	UE_LOG(LogTemp, Log, TEXT("[Night] Started Night %d"), NightNumber);
}


void ABryceCharacter::ForceOpenRadarPuzzle(ARadarEnemy* Enemy)
{
    if (!Enemy)
    {
        return;
    }

	if (bGodModeEnabled)
	{
		UE_LOG(LogTemp, Log, TEXT("[Dev] God Mode blocked Radar puzzle force-open."));
		return;
	}

    if (bIsRadarOpen)
    {
        return;
    }

    // Radar puzzle does NOT pause time
    ForceCloseNonPausedUIForEnemyAttack(false);

    RadarEnemyForWidget = Enemy;
    OpenRadarUI(Cast<APlayerController>(GetController()));
}

void ABryceCharacter::ForceCloseNonPausedUIForEnemyAttack(bool bCloseRadarUIIfOpen)
{
    APlayerController* PC = Cast<APlayerController>(GetController());

	// Popups (do not pause)
	if (GameNotificationInstance)
	{
		GameNotificationInstance->Hide();
	}
	if (DialogueInstance)
	{
		DialogueInstance->Hide();
	}

    // PHONE (does not pause)
    if (bIsPhoneOpen)
    {
        bIsPhoneOpen = false;
        if (PhoneWidgetInstance)
        {
            PhoneWidgetInstance->SetVisibility(ESlateVisibility::Hidden);
        }

        if (bIsNotesAppOpen)
        {
            CloseNotesApp();
        }
        if (bIsHealthAppOpen)
        {
            CloseHealthApp();
        }

        if (PC)
        {
            PC->bEnableClickEvents = false;
            PC->bEnableMouseOverEvents = false;
        }
    }

    // COMPUTER (does not pause)
    if (ComputerUI.IsOpen())
    {
        // InteractableZone binds to this and will close the active widget
        OnRequestForceCloseComputer.Broadcast();
        SetComputerUIOpen(false);
    }

    // RADAR PUZZLE (does not pause)
    if (bCloseRadarUIIfOpen && bIsRadarOpen)
    {
        CloseRadarUI(PC);
    }
    

    RefreshCrosshairVisibility();

    if (PC)
    {
        const bool WantCursor =
            bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen || bIsPauseMenuOpen || bIsGameOver;

        PC->bShowMouseCursor = WantCursor;

        if (!WantCursor)
        {
            PC->SetInputMode(FInputModeGameOnly());
        }
    }
}

// The actual night complete message

void ABryceCharacter::Tick(float DT)
{
   if (bDevModeEnabled)
    {

       if (AController* C = GetController())
       {
           LookYawOffset   = TargetLookYaw;
           LookPitchOffset = TargetLookPitch;

           FRotator Current = C->GetControlRotation();
           FRotator TargetRot = Current;

           TargetRot.Yaw   = Current.Yaw   + LookYawOffset;
           TargetRot.Pitch = Current.Pitch + LookPitchOffset;

           C->SetControlRotation(TargetRot);
           TargetLookYaw   = 0.f;
           TargetLookPitch = 0.f;
       }
       
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            FVector MoveDir = FVector::ZeroVector;

            const FRotator CamRot = PC->PlayerCameraManager->GetCameraRotation();
            const FVector Forward = CamRot.Vector();
            const FVector Right   = FRotationMatrix(CamRot).GetScaledAxis(EAxis::Y);

            if (PC->IsInputKeyDown(EKeys::W))         MoveDir += Forward;
            if (PC->IsInputKeyDown(EKeys::S))         MoveDir -= Forward;
            if (PC->IsInputKeyDown(EKeys::A))         MoveDir -= Right;
            if (PC->IsInputKeyDown(EKeys::D))         MoveDir += Right;
            if (PC->IsInputKeyDown(EKeys::SpaceBar))  MoveDir.Z += 1.f;
            if (PC->IsInputKeyDown(EKeys::LeftControl)) MoveDir.Z -= 1.f;

            if (!MoveDir.IsNearlyZero())
            {
                MoveDir.Normalize();
                AddMovementInput(MoveDir, 1.f);
            }
            else
            {
                GetCharacterMovement()->Velocity = FVector::ZeroVector;
            }
        }
        return;
    }
    
    Super::Tick(DT);

	if (bGodModeEnabled)
	{
		if (UElapsedTimeCounter* Counter = TimeCounter())
		{
			if (Counter->IsRunning())
			{
				Counter->PauseCounter();
			}
		}
	}

#if !UE_BUILD_SHIPPING
	// ensure debug game-over key works even when a UI has focus
	if (APlayerController* PC_Debug = Cast<APlayerController>(GetController()))
	{
		const bool bUIActive = bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen;
		if (bUIActive && PC_Debug->WasInputKeyJustPressed(EKeys::G))
		{
			DevTriggerGameOver();
		}
	}
#endif
	FlashlightEnemyCheckAccumSeconds += DT;
	const float FlashlightCheckInterval = FMath::Max(0.01f, FlashlightEnemyCheckIntervalSeconds);
	while (FlashlightEnemyCheckAccumSeconds >= FlashlightCheckInterval)
	{
		FlashlightEnemyCheckAccumSeconds -= FlashlightCheckInterval;
		UpdateFlashlightEnemyCheck(FlashlightCheckInterval);
	}

	UpdateNaturalSanityDrain(DT);
	UpdateLowSanityHallucinationShake(DT);
	if (bIsResting)
	{
		// prevent click-move drift while resting
		bMoving = false;
		PendingPickup = nullptr;
	}



    const bool WantCursor =
                    bIsPhoneOpen ||
                    ComputerUI.IsOpen() ||
                    bIsRadarOpen ||
                    bIsInventoryOpen ||
                    bIsPauseMenuOpen;
    if (APlayerController* PC0 = Cast<APlayerController>(GetController()))
    {
        if (PC0->bShowMouseCursor != WantCursor)
            PC0->bShowMouseCursor = WantCursor;
    }

    RefreshCrosshairVisibility();

	InteractableZoneHighlightAccumSeconds += DT;
	const float HighlightUpdateInterval = FMath::Max(0.01f, InteractableZoneHighlightUpdateIntervalSeconds);
	while (InteractableZoneHighlightAccumSeconds >= HighlightUpdateInterval)
	{
		InteractableZoneHighlightAccumSeconds -= HighlightUpdateInterval;
		UpdateInteractableZoneHighlight();
	}
	
	if (ComputerUI.IsOpen() && SanityComponent)
	{
		if (SanityComponent->CurrentSanity <= 0.f)
		{
			OnRequestForceCloseComputer.Broadcast();
		}
	}

	// drain a small amount of sanity while the player is stuck in the radar tuning puzzle
	if (!bGodModeEnabled && bIsRadarOpen && bRadarPuzzleDrainActive && SanityComponent && RadarPuzzleSanityDrainPerSecond > 0.f)
	{
		const float Interval = FMath::Max(0.01f, RadarPuzzleSanityDrainTickInterval);
		RadarPuzzleDrainAccumSeconds += DT;
		RadarPuzzleElapsedSeconds += DT;

		while (RadarPuzzleDrainAccumSeconds >= Interval)
		{
			RadarPuzzleDrainAccumSeconds -= Interval;
			SanityComponent->ApplySanityDelta(-(RadarPuzzleSanityDrainPerSecond * Interval));
		}
	}

    UpdateRotations(DT);

    if (bMoving)
    {
        FVector To = MoveTarget - GetActorLocation();
        FVector Flat = To; Flat.Z = 0.f;

        if (!Flat.IsNearlyZero())
        {
            FVector Dir = Flat.GetSafeNormal();
            TravelYawDeg = Dir.Rotation().Yaw;

            float Step = GetCharacterMovement()->MaxWalkSpeed * DT;
            UCapsuleComponent* Cap = GetCapsuleComponent();
            float Radius, Half;
            Cap->GetScaledCapsuleSize(Radius, Half);

            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(BryceMoveSweep), false, this);
            bool bHit = GetWorld()->SweepSingleByChannel(
                Hit,
                GetActorLocation(),
                GetActorLocation() + Dir * Step,
                FQuat::Identity,
                ECC_Pawn,
                FCollisionShape::MakeCapsule(Radius, Half),
                Params
            );

            if (bHit && Hit.bBlockingHit)
            {
                bMoving = false;

                if (ActiveMoveZone)
                {
                    BaseYawDeg = ArrivalYawDeg;
                    ActiveMoveZone = nullptr;
                }
                else
                {
                    BaseYawDeg = GetControlRotation().Yaw;
                }

                if (APlayerController* PC = Cast<APlayerController>(GetController()))
                {
                    PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen || bIsGameOver);
                    PC->SetInputMode(FInputModeGameOnly());
                }

                return;
            }
        }

        if (Flat.Size() <= AcceptanceRadius)
        {
            bMoving = false;
            SetActorLocation(MoveTarget);

            if (ActiveMoveZone)
            {
                BaseYawDeg = ArrivalYawDeg;
                ActiveMoveZone = nullptr;
            }
            else
            {
                BaseYawDeg = ArrivalYawDeg;
            }

            if (APlayerController* PC = Cast<APlayerController>(GetController()))
            {
                PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen || bIsGameOver);
                PC->SetInputMode(FInputModeGameOnly());
            }

            if (AController* C = GetController())
            {
                FRotator Final = C->GetControlRotation();
                Final.Yaw   = BaseYawDeg;
                Final.Pitch = IdlePitch;
                C->SetControlRotation(Final);
            }

            if (PendingRadarEnemy)
            {
                PendingRadarEnemy = nullptr;
            }
            if (PendingPickup)
            {
                PendingPickup = nullptr;
            }

            return;
        }

        AddMovementInput(Flat.GetSafeNormal(), 1.f);
    }
}

void ABryceCharacter::OnTurn(float AxisValue)
{
    if (FMath::IsNearlyZero(AxisValue)) return;
    if (bIsResting) return;
    if (TutorialSequence && TutorialSequence->IsFullyLocked()) return;
    TargetLookYaw = FMath::Clamp(TargetLookYaw + AxisValue * LookSensitivityYaw,
                                 -MaxLookYawOffsetDeg, +MaxLookYawOffsetDeg);
}

void ABryceCharacter::OnLookUp(float AxisValue)
{
    if (FMath::IsNearlyZero(AxisValue)) return;
    if (bIsResting) return;
    if (TutorialSequence && TutorialSequence->IsFullyLocked()) return;
    TargetLookPitch = FMath::Clamp(
        TargetLookPitch + (-AxisValue) * LookSensitivityPitch,
        -MaxLookPitchDownDeg, +MaxLookPitchUpDeg
    );
}

void ABryceCharacter::ToggleInventory()
{
	if (bIsResting) return;
    if (ComputerUI.IsOpen())
    {
        return;
    }
    if (!bIsInventoryOpen && bIsPhoneOpen)
    {
        return;
    }

    if (bIsInventoryOpen)
    {
        CloseInventoryApp();
    }
    else
    {
        OpenInventoryApp();
    }
}

void ABryceCharacter::TogglePhone()
{
	if (bIsResting) return;
    if (!bIsPhoneOpen && bIsInventoryOpen)
    {
        return;
    }

    APlayerCharacter::TogglePhone();
    
    RefreshCrosshairVisibility();
}

void ABryceCharacter::ToggleDebugOverlay()
{
    if (!DebugOverlay)
    {
        return;
    }

    DebugOverlay->SetOverlayEnabled(!DebugOverlay->IsOverlayEnabled());
}


void ABryceCharacter::DevMode()
{
    bDevModeEnabled = !bDevModeEnabled;
    
    if (DebugOverlay)
    {
        DebugOverlay->SetDevModeEnabled(bDevModeEnabled);
    }

    if (bDevModeEnabled)
    {
        SavedLocation = GetActorLocation();
        SavedRotation = GetControlRotation();
        
        PrevMoveMode  = GetCharacterMovement()->MovementMode;
        PrevCollision = GetCapsuleComponent()->GetCollisionEnabled();
        
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        GetCharacterMovement()->MaxFlySpeed = DevFlySpeed;
        GetCharacterMovement()->Velocity    = FVector::ZeroVector;
        
        bMoving = false;
        bW = bA = bS = bD = false;

    	if (APlayerController* PC = Cast<APlayerController>(GetController()))
    	{
    		bPrevCursorVisible = PC->bShowMouseCursor;

    		if (!bIsDevMenuOpen)
    		{
    			PC->bShowMouseCursor = false;
    			PC->SetInputMode(FInputModeGameOnly());
    			PC->SetIgnoreLookInput(false);
    			PC->SetIgnoreMoveInput(false);
    		}
    	}
        
        if (CrosshairInstance)
        {
            CrosshairInstance->SetCrosshairVisible(false);
        }

		CurrentHallucinationShakeYaw = 0.f;
		CurrentHallucinationShakePitch = 0.f;
		CurrentHallucinationCameraOffset = FVector::ZeroVector;
		if (Camera)
		{
			Camera->SetRelativeLocation(DefaultCameraRelativeLocation);
			Camera->SetRelativeRotation(DefaultCameraRelativeRotation);
		}
        
        UE_LOG(LogTemp, Log, TEXT("[DevMode] ENABLED"));
    }
    else
    {
        GetCharacterMovement()->Velocity = FVector::ZeroVector;
        
        SetActorLocation(SavedLocation);
        if (AController* C = GetController())
        {
            C->SetControlRotation(SavedRotation);
        }
        
        GetCapsuleComponent()->SetCollisionEnabled(PrevCollision);
        GetCharacterMovement()->SetMovementMode(PrevMoveMode);

    	if (APlayerController* PC = Cast<APlayerController>(GetController()))
    	{
    		if (!bIsDevMenuOpen)
    		{
    			PC->bShowMouseCursor = bPrevCursorVisible;
    			PC->SetInputMode(FInputModeGameOnly());
    		}
    	}
        
        RefreshCrosshairVisibility();

		CurrentHallucinationShakeYaw = 0.f;
		CurrentHallucinationShakePitch = 0.f;
		CurrentHallucinationCameraOffset = FVector::ZeroVector;
		if (Camera)
		{
			Camera->SetRelativeLocation(DefaultCameraRelativeLocation);
			Camera->SetRelativeRotation(DefaultCameraRelativeRotation);
		}

        UE_LOG(LogTemp, Log, TEXT("[DevMode] DISABLED"));
    }
}

void ABryceCharacter::TestSanityDamage()
{
    if (SanityComponent)
    {
        SanityComponent->ApplySanityDelta(-10.f);
        UE_LOG(LogTemp, Log, TEXT("Sanity Delta: %.1f (New: %.1f/%.1f)"),
               -10.f, SanityComponent->CurrentSanity, SanityComponent->MaxSanity);
    }
}

void ABryceCharacter::TestSanityHeal()
{
    if (SanityComponent)
    {
        SanityComponent->ApplySanityDelta(15.f);
        UE_LOG(LogTemp, Log, TEXT("Sanity Heal: %.1f (New: %.1f/%.1f)"), 
               15.f, SanityComponent->CurrentSanity, SanityComponent->MaxSanity);
    }
}

void ABryceCharacter::TestStartDrain()
{
    bSanityDrainSuppressed = false;

    if (SanityComponent)
    {
        SanityComponent->SetPersistentDrainActive(true, 5.0f);
        UE_LOG(LogTemp, Log, TEXT("Started sanity drain (5/sec)"));
    }
}

void ABryceCharacter::TestStopDrain()
{
    bSanityDrainSuppressed = true;

    if (SanityComponent)
    {
        SanityComponent->PassiveDrainPerSecond = 0.0f;
        SanityComponent->SetPersistentDrainActive(false, 0.0f);
        UE_LOG(LogTemp, Log, TEXT("Suppressed sanity drain"));
    }
}

void ABryceCharacter::OnPuzzleAnswerValidated(bool bCorrect)
{
	OnPlayerPuzzleResult.Broadcast(bCorrect);

	// apply sanity changes
	if (SanityComponent)
	{
		// Health lost on normal
		float WrongAnswerPenalty = 10.0f;
		switch (GetCurrentDifficulty(GetWorld()))
		{
		case EGameDifficulty::Easy:
			WrongAnswerPenalty = 7.5f;
			break;

		case EGameDifficulty::Hard:
			WrongAnswerPenalty = 12.5f;
			break;

		case EGameDifficulty::Normal:
		default:
			break;
		}

		const float Delta = bCorrect ? 5.0f : -WrongAnswerPenalty;
		SanityComponent->ApplySanityDelta(Delta);
	}
}



bool ABryceCharacter::GiveItemById(FName ItemId, int32 Count, const FText& DisplayName)
{
    if (!Inventory) return false;
    Inventory->RegisterDisplayName(ItemId, DisplayName);
    return Inventory->Add(ItemId, Count);
}

bool ABryceCharacter::HasItem(FName ItemId, int32 Count) const
{
    return Inventory ? Inventory->Has(ItemId, Count) : false;
}

void ABryceCharacter::ToggleFlashlight()
{
    // only allow flashlight use if the repaired flashlight item exists
    if (!Inventory || !Inventory->Has(FlashlightItemId, 1))
    {
        if (GEngine)
        {
            const bool bHasBroken = Inventory && Inventory->Has(BrokenFlashlightItemId, 1);
            const FString Msg = bHasBroken ? TEXT("Flashlight is broken. Find a battery.") : TEXT("You don't have a flashlight.");
            GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Silver, Msg);
        }
        return;
    }

    bFlashlightOn = !bFlashlightOn;
    if (FlashlightLight)
    {
        FlashlightLight->SetVisibility(bFlashlightOn);
        FlashlightLight->SetHiddenInGame(!bFlashlightOn);
    }

    if (!bFlashlightOn)
    {
        FlashlightTrackedEnemy = nullptr;
        FlashlightEnemyExposureSeconds = 0.f;
    }
}

void ABryceCharacter::ApplySanityDelta(float Delta)
{
    if (SanityComponent)
    {
        SanityComponent->ApplySanityDelta(Delta);
    }
}

float ABryceCharacter::GetCurrentSanity() const
{
	return SanityComponent ? SanityComponent->CurrentSanity : 0.0f;
}

float ABryceCharacter::GetMaxSanity() const
{
	return SanityComponent ? SanityComponent->MaxSanity : 0.0f;
}

float ABryceCharacter::GetSanityFraction() const
{
	return SanityComponent ? SanityComponent->GetSanityFraction() : 0.0f;
}

bool ABryceCharacter::IsSanityDepleted() const
{
	return SanityComponent && SanityComponent->CurrentSanity <= 0.f;
}

void ABryceCharacter::BeginResting(float MinRecoverPerSecond, float MaxRecoverPerSecond, float TickIntervalSeconds)
{
	if (bIsResting)	return;
	if (!SanityComponent)	return;
	if (TutorialSequence && TutorialSequence->IsFullyLocked())	return;

	// don't allow player to dodge enemies with bed
	if (HasAnyActiveEnemyActors())
	{
		ShowGameNotification(FText::FromString(TEXT("Can't rest right now.")));
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	// ui close check
	if (bIsPauseMenuOpen)	ClosePauseMenu();
	if (bIsInventoryOpen)	CloseInventoryApp(PC);
	if (bIsRadarOpen)	CloseRadarUI(PC);
	if (ComputerUI.IsOpen())	OnRequestForceCloseComputer.Broadcast();
	ForceCloseNonPausedUIForEnemyAttack(true);

	// stop movement
	bMoving = false;
	bW = bA = bS = bD = false;
	PendingPickup = nullptr;
	TargetLookYaw = 0.f;
	TargetLookPitch = 0.f;
	LookYawOffset = 0.f;
	LookPitchOffset = 0.f;

	bIsResting = true;
	bIsInvulnerable = true;

	if (AController* C = GetController())
	{
		BaseYawDeg = C->GetControlRotation().Yaw;
		CurrentBasePitch = RestingPitch;
		C->SetControlRotation(FRotator(RestingPitch, BaseYawDeg, 0.f));
	}

	SanityComponent->SetRestingActive(true, MinRecoverPerSecond, MaxRecoverPerSecond, TickIntervalSeconds);
	
	if (GameNotificationInstance)
	{
		const FString KeyName = GetInteractKeyName();
		const FString Msg = FString::Printf(TEXT("Resting... Press %s to wake up."), *KeyName);
		GameNotificationInstance->ShowCentered(FText::FromString(Msg), 0.f);
	}

	OnRestingStateChanged.Broadcast(true);
}

void ABryceCharacter::EndResting()
{
	if (!bIsResting)	return;

	bIsResting = false;
	bIsInvulnerable = bGodModeEnabled;
	TargetLookYaw = 0.f;
	TargetLookPitch = 0.f;
	LookYawOffset = 0.f;
	LookPitchOffset = 0.f;
	CurrentBasePitch = IdlePitch;

	if (AController* C = GetController())
	{
		C->SetControlRotation(FRotator(IdlePitch, BaseYawDeg, 0.f));
	}

	if (SanityComponent)
	{
		SanityComponent->SetRestingActive(false);
	}

	if (GameNotificationInstance)
	{
		GameNotificationInstance->Hide();
	}

	OnRestingStateChanged.Broadcast(false);
}

float ABryceCharacter::GetLowSanityHallucinationShakeStrength() const
{
	if (!bEnableLowSanityHallucinationShake || !SanityComponent)
	{
		return 0.f;
	}

	const float StartFraction = FMath::Clamp(LowSanityHallucinationShakeStartFraction, 0.f, 1.f);
	if (StartFraction <= 0.f)
	{
		return 0.f;
	}

	const float SanityFraction = SanityComponent->GetSanityFraction();
	if (SanityFraction >= StartFraction)
	{
		return 0.f;
	}

	return FMath::Clamp((StartFraction - SanityFraction) / StartFraction, 0.f, 1.f);
}

void ABryceCharacter::UpdateLowSanityHallucinationShake(float DeltaSeconds)
{
	const float Strength = GetLowSanityHallucinationShakeStrength();
	const float InterpSpeed = FMath::Max(0.1f, LowSanityHallucinationInterpSpeed);

	float TargetYaw = 0.f;
	float TargetPitch = 0.f;
	FVector TargetCameraOffset = FVector::ZeroVector;

	if (Strength > 0.f)
	{
		LowSanityHallucinationTime += DeltaSeconds * FMath::Max(0.1f, LowSanityHallucinationNoiseSpeed);

		TargetYaw = FMath::PerlinNoise1D(LowSanityHallucinationTime * 0.97f + 13.7f)
			* LowSanityHallucinationMaxYawDegrees * Strength;
		TargetPitch = FMath::PerlinNoise1D(LowSanityHallucinationTime * 1.13f + 31.2f)
			* LowSanityHallucinationMaxPitchDegrees * Strength;

		const float SideOffset = FMath::PerlinNoise1D(LowSanityHallucinationTime * 1.21f + 57.4f)
			* LowSanityHallucinationMaxCameraOffset * Strength;
		const float VerticalOffset = FMath::PerlinNoise1D(LowSanityHallucinationTime * 1.36f + 89.1f)
			* LowSanityHallucinationMaxCameraOffset * Strength;

		TargetCameraOffset = FVector(0.f, SideOffset, VerticalOffset);
	}

	CurrentHallucinationShakeYaw = FMath::FInterpTo(CurrentHallucinationShakeYaw, TargetYaw, DeltaSeconds, InterpSpeed);
	CurrentHallucinationShakePitch = FMath::FInterpTo(CurrentHallucinationShakePitch, TargetPitch, DeltaSeconds, InterpSpeed);
	CurrentHallucinationCameraOffset = FMath::VInterpTo(CurrentHallucinationCameraOffset, TargetCameraOffset, DeltaSeconds, InterpSpeed);

	if (Camera)
	{
		Camera->SetRelativeLocation(DefaultCameraRelativeLocation + CurrentHallucinationCameraOffset);
		Camera->SetRelativeRotation(DefaultCameraRelativeRotation);
	}
}

void ABryceCharacter::UpdateNaturalSanityDrain(float DeltaSeconds)
{
	if (!bSanityNightActive || !SanityComponent)
	{
		return;
	}

	if (bSanityDrainSuppressed)
	{
		SanityComponent->PassiveDrainPerSecond = 0.0f;
		SanityComponent->SetPersistentDrainActive(false, 0.0f);
		return;
	}

	if (bIsResting)
	{
		SanityComponent->PassiveDrainPerSecond = 0.f;
		return;
	}
	UElapsedTimeCounter* Counter = TimeCounter();
	const bool bClockRunning = Counter && Counter->IsRunning();

	// pause drain in bed
	SanityComponent->SetPersistentDrainActive(true);

	if (!bEnableNaturalSanityDrain || !bClockRunning)
	{
		SanityComponent->PassiveDrainPerSecond = 0.f;
		return;
	}

	NaturalDrainUpdateAccumSeconds += DeltaSeconds;
	if (NaturalDrainUpdateAccumSeconds < FMath::Max(0.1f, NaturalSanityDrainUpdateIntervalSeconds))
	{
		return;
	}
	NaturalDrainUpdateAccumSeconds = 0.f;

	const float Progress = Counter ? Counter->GetProgress() : 0.f;
	float Rate = FMath::Lerp(NaturalSanityDrainStartPerSecond, NaturalSanityDrainEndPerSecond, Progress);
	if (NaturalSanityDrainJitterPerSecond > 0.f)
	{
		Rate += FMath::FRandRange(-NaturalSanityDrainJitterPerSecond, NaturalSanityDrainJitterPerSecond);
	}

	float DrainScale = 1.0f;
	switch (GetCurrentDifficulty(GetWorld()))
	{
	case EGameDifficulty::Easy:
		DrainScale = 0.75f;
		break;

	case EGameDifficulty::Hard:
		DrainScale = 1.25f;
		break;

	case EGameDifficulty::Normal:
	default:
		break;
	}

	Rate = FMath::Max(0.f, Rate) * DrainScale;
	SanityComponent->PassiveDrainPerSecond = Rate;
}

FString ABryceCharacter::GetBoundActionKeyName(FName ActionName, const FString& Fallback) const
{
	const UInputSettings* Settings = UInputSettings::GetInputSettings();
	if (!Settings)
	{
		return Fallback.IsEmpty() ? ActionName.ToString() : Fallback;
	}

	TArray<FInputActionKeyMapping> Mappings;
	Settings->GetActionMappingByName(ActionName, Mappings);
	if (Mappings.Num() > 0)
	{
		return Mappings[0].Key.GetDisplayName().ToString();
	}

	return Fallback.IsEmpty() ? ActionName.ToString() : Fallback;
}

FString ABryceCharacter::GetInteractKeyName() const
{
	return GetBoundActionKeyName(TEXT("Interact"), TEXT("E"));
}

FString ABryceCharacter::GetInventoryKeyName() const
{
	return GetBoundActionKeyName(TEXT("ToggleInventory"), TEXT("I"));
}

void ABryceCharacter::RefreshInputHintVisuals()
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AInteractableZone> It(World); It; ++It)
		{
			It->RefreshTutorialPresentation();
		}
	}

	if (TutorialSequence && TutorialSequence->IsActive())
	{
		TutorialSequence->RefreshInputHintVisuals();
	}
}

bool ABryceCharacter::HasAnyActiveEnemyActors() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			if (Flow->HasBlockingEnemyThreat())
			{
				return true;
			}
		}
	}

	for (TActorIterator<ARadarEnemy> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return true;
		}
	}
	for (TActorIterator<AJumpscareEnemy> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return true;
		}
	}
	for (TActorIterator<AStalkerEnemy> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return true;
		}
	}
	return false;
}

bool ABryceCharacter::TryFindManualRadarSpawnLocation(FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float MinDist = FMath::Max(120.0f, GetRadarSpawnMinDistanceForNight(CurrentNightNumber));
	const float MaxDist = FMath::Max(MinDist, GetRadarSpawnMaxDistanceForNight(CurrentNightNumber));
	const float CollisionRadius = FMath::Max(30.0f, GetRadarSpawnCollisionRadiusForNight(CurrentNightNumber));
	const float ClearanceZ = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const TArray<float> YawOffsets = {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f};

	for (const float YawOffset : YawOffsets)
	{
		const FVector Dir = FRotator(0.f, YawOffset, 0.f).RotateVector(Forward.IsNearlyZero() ? FVector::ForwardVector : Forward);
		const float Dist = FMath::Clamp((MinDist + MaxDist) * 0.5f, MinDist, MaxDist);
		const FVector Candidate = Origin + Dir * Dist;

		FVector FloorPoint;
		if (!EnemySpawnUtils::ProjectPointToFloor(World, this, Candidate, FloorPoint))
		{
			continue;
		}

		const FVector Center(FloorPoint.X, FloorPoint.Y, FloorPoint.Z + ClearanceZ);
		const bool bOverlaps = World->OverlapAnyTestByChannel(Center, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(CollisionRadius));
		if (!bOverlaps)
		{
			OutLocation = FloorPoint;
			return true;
		}
	}

	return false;
}

bool ABryceCharacter::TryFindManualGroundSpawnLocation(float MinDistance, float MaxDistance, float CollisionRadius, float CollisionHalfHeight, FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const TArray<float> YawOffsets = {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f};

	FCollisionObjectQueryParams SpawnObjectTypes;
	SpawnObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	SpawnObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams SpawnQueryParams(SCENE_QUERY_STAT(ManualEnemySpawn), false, this);

	for (const float YawOffset : YawOffsets)
	{
		const FVector Dir = FRotator(0.f, YawOffset, 0.f).RotateVector(Forward.IsNearlyZero() ? FVector::ForwardVector : Forward);
		const float Dist = FMath::Clamp((MinDistance + MaxDistance) * 0.5f, MinDistance, MaxDistance);
		const FVector Candidate = Origin + Dir * Dist;
		const FVector TraceStart(Candidate.X, Candidate.Y, Origin.Z + 250.0f);
		const FVector TraceEnd(Candidate.X, Candidate.Y, Origin.Z - 900.0f);

		FHitResult FloorHit;
		const bool bFoundFloor = World->LineTraceSingleByObjectType(FloorHit, TraceStart, TraceEnd, SpawnObjectTypes, SpawnQueryParams);
		if (!bFoundFloor || !FloorHit.bBlockingHit)
		{
			continue;
		}

		const FVector SpawnFloorPoint = FloorHit.ImpactPoint;
		const FVector Center = SpawnFloorPoint + FVector(0.0f, 0.0f, CollisionHalfHeight + 2.0f);
		const bool bOverlaps = World->OverlapAnyTestByObjectType(Center, FQuat::Identity, SpawnObjectTypes, FCollisionShape::MakeCapsule(CollisionRadius, CollisionHalfHeight), SpawnQueryParams);
		if (!bOverlaps)
		{
			OutLocation = SpawnFloorPoint;
			return true;
		}
	}

	return false;
}

bool ABryceCharacter::DevSpawnRadarEnemy()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const TSubclassOf<ARadarEnemy> EnemyClass = GetRadarEnemyClassForNight(CurrentNightNumber);
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dev] Radar enemy class is not set for Night %d."), CurrentNightNumber);
		return false;
	}

	FVector SpawnLocation = GetActorLocation() + GetActorForwardVector().GetSafeNormal2D() * 220.0f;
	TryFindManualRadarSpawnLocation(SpawnLocation);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ARadarEnemy* SpawnedEnemy = World->SpawnActor<ARadarEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!SpawnedEnemy)
	{
		return false;
	}

	const float ForceDelaySeconds = FMath::Max(0.f, GetRadarForcePuzzleAfterSecondsForNight(CurrentNightNumber));
	FTimerHandle DevRadarForcePuzzleTimerHandle;
	TWeakObjectPtr<ABryceCharacter> WeakBryce(this);
	TWeakObjectPtr<ARadarEnemy> WeakEnemy(SpawnedEnemy);
	World->GetTimerManager().SetTimer(
		DevRadarForcePuzzleTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [WeakBryce, WeakEnemy]()
		{
			if (!WeakBryce.IsValid() || !WeakEnemy.IsValid())
			{
				return;
			}

			WeakBryce->ForceOpenRadarPuzzle(WeakEnemy.Get());
		}),
		ForceDelaySeconds,
		false);

	ShowMutedAudioEnemySpawnNotification();

	UE_LOG(LogTemp, Log, TEXT("[Dev] Spawned Radar enemy and armed attack in %.2f seconds."), ForceDelaySeconds);
	return true;
}

bool ABryceCharacter::DevSpawnJumpscareEnemy()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const TSubclassOf<AJumpscareEnemy> EnemyClass = GetJumpscareEnemyClassForNight(CurrentNightNumber);
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dev] Jumpscare enemy class is not set for Night %d."), CurrentNightNumber);
		return false;
	}

	const AJumpscareEnemy* EnemyCDO = Cast<AJumpscareEnemy>(EnemyClass->GetDefaultObject());
	const float MinDistance = FMath::Max(140.0f, GetJumpscareSpawnMinDistanceForNight(CurrentNightNumber));
	const float MaxDistance = FMath::Max(MinDistance, GetJumpscareSpawnMaxDistanceForNight(CurrentNightNumber));
	const float CollisionRadius = FMath::Max(60.0f, EnemyCDO ? EnemyCDO->GetSpawnClearanceRadius() : GetJumpscareSpawnCollisionRadiusForNight(CurrentNightNumber));
	const float CollisionHalfHeight = FMath::Max(CollisionRadius, EnemyCDO ? EnemyCDO->GetSpawnClearanceHalfHeight() : CollisionRadius);

	FVector SpawnLocation;
	if (!TryFindManualGroundSpawnLocation(MinDistance, MaxDistance, CollisionRadius, CollisionHalfHeight, SpawnLocation))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dev] Failed to find manual Jumpscare spawn location."));
		return false;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AJumpscareEnemy* Enemy = World->SpawnActor<AJumpscareEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!Enemy)
	{
		return false;
	}

	Enemy->BeginApproach();
	ShowMutedAudioEnemySpawnNotification();
	return true;
}

bool ABryceCharacter::DevSpawnStalkerEnemy()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const TSubclassOf<AStalkerEnemy> EnemyClass = GetStalkerEnemyClassForNight(CurrentNightNumber);
	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dev] Stalker enemy class is not set for Night %d."), CurrentNightNumber);
		return false;
	}

	FVector SpawnLocation = GetActorLocation() + GetActorForwardVector().GetSafeNormal2D() * 260.0f;
	FRotator SpawnRotation = FRotator::ZeroRotator;
	bool bFoundSpawnPoint = false;

	for (TActorIterator<AStalkerSpawnPoint> It(World); It; ++It)
	{
		AStalkerSpawnPoint* SpawnPoint = *It;
		if (IsValid(SpawnPoint) && SpawnPoint->IsEnabled())
		{
			SpawnLocation = SpawnPoint->GetActorLocation();
			SpawnRotation = SpawnPoint->GetActorRotation();
			bFoundSpawnPoint = true;
			break;
		}
	}

	if (!bFoundSpawnPoint)
	{
		FVector GroundLocation;
		if (TryFindManualGroundSpawnLocation(180.0f, 320.0f, 60.0f, 100.0f, GroundLocation))
		{
			SpawnLocation = GroundLocation;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStalkerEnemy* Enemy = World->SpawnActor<AStalkerEnemy>(EnemyClass, SpawnLocation, SpawnRotation, Params);
	if (!Enemy)
	{
		return false;
	}

	Enemy->BeginApproach();
	ShowMutedAudioEnemySpawnNotification();
	return true;
}

bool ABryceCharacter::DevTriggerRiceSpillEvent()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			return Flow->DevTriggerRiceSpillEvent();
		}
	}

	return false;
}

void ABryceCharacter::HandleInventoryChanged()
{
	OnPlayerInventoryChanged.Broadcast();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			Flow->SaveRuntimeProgressCheckpoint(this);
		}
	}

    const bool bHasFlashlightNow = Inventory && Inventory->Has(FlashlightItemId, 1);
    if (bHasFlashlightNow && !bHadFlashlightItem)
    {
        if (bAutoTurnOnFlashlightWhenCrafted && !bFlashlightOn)
        {
            bFlashlightOn = true;
            if (FlashlightLight)
            {
                FlashlightLight->SetVisibility(true);
                FlashlightLight->SetHiddenInGame(false);
            }
        }
    }
    bHadFlashlightItem = bHasFlashlightNow;
}

void ABryceCharacter::UpdateFlashlightEnemyCheck(float DeltaSeconds)
{
    if (!bFlashlightOn || !FlashlightLight)
    {
        FlashlightTrackedEnemy = nullptr;
        FlashlightEnemyExposureSeconds = 0.f;
        return;
    }

    UWorld* World = GetWorld();
    if (!World) return;

    const FVector Start = FlashlightLight->GetComponentLocation();
    const FVector Forward = FlashlightLight->GetForwardVector();
    const float Range = FlashlightLight->AttenuationRadius;
    const float ConeHalfAngleRad = FMath::DegreesToRadians(FlashlightLight->OuterConeAngle);

    AActor* BestActor = nullptr;
    float BestRequiredSeconds = 0.f;
    float BestDist = FLT_MAX;

	auto EvaluateCandidate = [&](AActor* A, float RequiredSeconds)
	{
		if (!A)
		{
			return;
		}

		FVector TargetOrigin = A->GetActorLocation();
		FVector TargetExtent = FVector::ZeroVector;
		A->GetActorBounds(true, TargetOrigin, TargetExtent);

		const FVector To = TargetOrigin - Start;
		const float Dist = To.Size();
		if (Dist <= KINDA_SMALL_NUMBER || Dist > Range)
		{
			return;
		}

		const FVector Dir = To / Dist;
		const float Dot = FVector::DotProduct(Forward, Dir);
		if (Dot <= 0.f)
		{
			return;
		}

		const float Angle = FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f));
		if (Angle > ConeHalfAngleRad)
		{
			return;
		}

		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(FlashlightLOS), true, this);
		Params.AddIgnoredActor(this);

		const bool bHit = World->LineTraceSingleByChannel(Hit, Start, TargetOrigin, ECC_Visibility, Params);
		if (bHit && Hit.GetActor() && Hit.GetActor() != A)
		{
			return;
		}

		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestActor = A;
			BestRequiredSeconds = RequiredSeconds;
		}
	};

	for (TActorIterator<ARadarEnemy> It(World); It; ++It)
	{
		ARadarEnemy* Radar = *It;
		if (!IsValid(Radar) || !Radar->bCanBeClearedByFlashlight)
		{
			continue;
		}

		EvaluateCandidate(Radar, Radar->FlashlightClearTimeSeconds);
	}

	for (TActorIterator<AJumpscareEnemy> It(World); It; ++It)
	{
		AJumpscareEnemy* Jump = *It;
		if (!IsValid(Jump) || !Jump->bCanBeClearedByFlashlight)
		{
			continue;
		}

		EvaluateCandidate(Jump, Jump->FlashlightClearTimeSeconds);
	}

    if (!BestActor)
    {
        FlashlightTrackedEnemy = nullptr;
        FlashlightEnemyExposureSeconds = 0.f;
        return;
    }

    if (FlashlightTrackedEnemy.Get() != BestActor)
    {
        FlashlightTrackedEnemy = BestActor;
        FlashlightEnemyExposureSeconds = 0.f;
    }

    FlashlightEnemyExposureSeconds += DeltaSeconds;
    const float Required = FMath::Max(0.f, BestRequiredSeconds);

    if (FlashlightEnemyExposureSeconds >= Required)
    {
        if (ARadarEnemy* R = Cast<ARadarEnemy>(BestActor))
        {
            R->ClearByFlashlight();
        }
        else if (AJumpscareEnemy* J = Cast<AJumpscareEnemy>(BestActor))
        {
            J->ClearByFlashlight();
        }
        FlashlightTrackedEnemy = nullptr;
        FlashlightEnemyExposureSeconds = 0.f;
    }
}


void ABryceCharacter::TogglePauseMenu()
{
    UE_LOG(LogTemp, Warning, TEXT("TogglePauseMenu called"));

    if (PauseMenuInstance)
    {
        ClosePauseMenu();
    }
    else
    {
        OpenPauseMenu();
    }
}

void ABryceCharacter::OpenPauseMenu()
{
    UE_LOG(LogTemp, Warning, TEXT("OpenPauseMenu called"));

    if (PauseMenuInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("Pause menu already open"));
        return;
    }

    APlayerController* PC = Cast<APlayerController>(GetController());

    UE_LOG(LogTemp, Warning, TEXT("PC=%s PauseMenuClass=%s World=%s"),
        *GetNameSafe(PC),
        *GetNameSafe(PauseMenuClass),
        *GetNameSafe(GetWorld())
    );

    if (!PC || !PauseMenuClass) return;

    PauseMenuInstance = CreateWidget<UPauseMenuWidget>(PC, PauseMenuClass);

    UE_LOG(LogTemp, Warning, TEXT("CreateWidget result: %s"),
        *GetNameSafe(PauseMenuInstance)
    );

    if (!PauseMenuInstance) return;

    bIsPauseMenuOpen = true;

    PauseMenuInstance->Init(MainMenuLevelName);
    PauseMenuInstance->OnResumeRequested.AddDynamic(this, &ABryceCharacter::ClosePauseMenu);
    PauseMenuInstance->AddToViewport(500);

    UE_LOG(LogTemp, Warning, TEXT("Added to viewport. IsInViewport=%d"),
        PauseMenuInstance->IsInViewport() ? 1 : 0
    );

    UGameplayStatics::SetGamePaused(GetWorld(), true);

    PC->bShowMouseCursor = true;
    PC->bEnableClickEvents = true;
    PC->bEnableMouseOverEvents = true;

    PauseMenuInstance->SetIsFocusable(true);

    FInputModeUIOnly Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetWidgetToFocus(PauseMenuInstance->TakeWidget());
    PC->SetInputMode(Mode);
    PauseMenuInstance->SetKeyboardFocus();
}

void ABryceCharacter::ClosePauseMenu()
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (PauseMenuInstance)
    {
        PauseMenuInstance->RemoveFromParent();
        PauseMenuInstance = nullptr;
    }

    bIsPauseMenuOpen = false;

    const bool bShouldRemainPausedForInventory = bIsInventoryOpen && InventoryWidgetInstance != nullptr;
    UGameplayStatics::SetGamePaused(GetWorld(), bShouldRemainPausedForInventory);
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimerForNextTick([this]()
        {
            if (!Camera)
            {
                return;
            }

            const float BrightnessValue = LoadSavedBrightnessValue();
            Camera->PostProcessBlendWeight = 1.0f;

            FPostProcessSettings& PPS = Camera->PostProcessSettings;
            PPS.bOverride_AutoExposureBias = true;
            PPS.AutoExposureBias = FMath::Lerp(-1.5f, 1.5f, BrightnessValue);

            PPS.bOverride_ColorGamma = true;
            const float GammaScale = FMath::Lerp(0.8f, 1.2f, BrightnessValue);
            PPS.ColorGamma = FVector4(GammaScale, GammaScale, GammaScale, 1.0f);
        });
    }

    if (PC)
    {
        if (bShouldRemainPausedForInventory)
        {
            PC->bShowMouseCursor = true;

            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            Mode.SetWidgetToFocus(InventoryWidgetInstance->TakeWidget());
            PC->SetInputMode(Mode);
        }
        else
        {
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeGameOnly());
        }
    }
}

void ABryceCharacter::BuildGameOverDisplayTexts(EGameOverReason Reason, FText& OutTitle, FText& OutMessage) const
{
	OutTitle = FText::FromString(TEXT("Game Over"));

	switch (Reason)
	{
	case EGameOverReason::TimeRanOut:
		OutMessage = FText::FromString(FString::Printf(TEXT("You failed Night %d. You ran out of time!"), FMath::Max(1, CurrentNightNumber)));
		break;

	case EGameOverReason::RiceSpill:
		OutMessage = FText::FromString(TEXT("You left the spilled rice on the floor for too long."));
		break;

	case EGameOverReason::StalkerCaught:
		OutMessage = FText::FromString(TEXT("The Stalker caught you! Board up the windows next time you hear him break your window."));
		break;

	case EGameOverReason::Generic:
	default:
		OutMessage = FText::GetEmpty();
		break;
	}
}

void ABryceCharacter::TriggerGameOverWithText(const FText& Title, const FText& Message, EGameOverReason Reason)
{
	PendingGameOverReason = Reason;
	PendingGameOverTitle = Title;
	PendingGameOverMessage = Message;
	EndGameAndShowGameOver();
}

void ABryceCharacter::TriggerGameOver()
{
	TriggerGameOverForReason(EGameOverReason::Generic);
}

void ABryceCharacter::TriggerGameOverForReason(EGameOverReason Reason)
{
	FText Title;
	FText Message;
	BuildGameOverDisplayTexts(Reason, Title, Message);
	TriggerGameOverWithText(Title, Message, Reason);
}

void ABryceCharacter::DevTriggerGameOver()
{
	UE_LOG(LogTemp, Warning, TEXT("DevTriggerGameOver: Calling Game Over"));
	EndGameAndShowGameOver();
}

void ABryceCharacter::SetGodModeEnabled(bool bEnabled)
{
	if (bGodModeEnabled == bEnabled)
	{
		return;
	}

	bGodModeEnabled = bEnabled;
	bIsInvulnerable = bGodModeEnabled || bIsDevMenuOpen;

	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		if (bGodModeEnabled)
		{
			bGodModePausedTimer = Counter->IsRunning();
			Counter->PauseCounter();
		}
		else
		{
			if (bGodModePausedTimer)
			{
				Counter->ResumeCounter();
			}
			bGodModePausedTimer = false;
		}
	}
	else if (!bGodModeEnabled)
	{
		bGodModePausedTimer = false;
	}

	if (DebugOverlay && DebugOverlay->IsOverlayEnabled())
	{
		DebugOverlay->SetOverlayEnabled(true);
	}

	ShowGameNotification(FText::FromString(bGodModeEnabled ? TEXT("God Mode enabled.") : TEXT("God Mode disabled.")));
}

void ABryceCharacter::DevToggleGodMode()
{
	SetGodModeEnabled(!bGodModeEnabled);
}

void ABryceCharacter::EndGameAndShowGameOver()
{
    if (bIsGameOver) return;
    bIsGameOver = true;

    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(GameOverTimerHandle);
    }

    if (bIsPauseMenuOpen)
    {
        ClosePauseMenu();
    }

    if (bIsDevMenuOpen)
    {
        CloseDevMenu();
    }

    APlayerController* PC = Cast<APlayerController>(GetController());

    if (bIsInventoryOpen)
    {
        CloseInventoryApp(PC);
    }

    if (bIsRadarOpen)
    {
        CloseRadarUI(PC);
    }

    if (ComputerUI.IsOpen())
    {
        SetComputerUIOpen(false);
    }

    if (!PC || !GameOverWidgetClass) return;

    GameOverWidgetInstance = CreateWidget<UGameOverWidget>(PC, GameOverWidgetClass);
    if (!GameOverWidgetInstance) return;

    FText FinalTitle = PendingGameOverTitle;
    FText FinalMessage = PendingGameOverMessage;
    if (FinalTitle.IsEmpty() && FinalMessage.IsEmpty())
    {
    	BuildGameOverDisplayTexts(PendingGameOverReason, FinalTitle, FinalMessage);
    }

    GameOverWidgetInstance->SetGameOverText(FinalTitle, FinalMessage);
	GameOverWidgetInstance->SetIsFocusable(true);
    GameOverWidgetInstance->AddToViewport(600);

    UGameplayStatics::SetGamePaused(GetWorld(), true);

    PC->bShowMouseCursor = true;
	PC->bEnableClickEvents = true;
	PC->bEnableMouseOverEvents = true;

    FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetWidgetToFocus(GameOverWidgetInstance->TakeWidget());
	PC->SetInputMode(Mode);
	GameOverWidgetInstance->SetKeyboardFocus();
}


void ABryceCharacter::SetPositionAndYaw(const FVector& Position, float YawDeg)
{
    SetActorLocation(Position);
    BaseYawDeg = YawDeg;
    bMoving = false;
    bW = bA = bS = bD = false;
    TargetLookYaw = 0.f;
    TargetLookPitch = 0.f;
    LookYawOffset = 0.f;
    LookPitchOffset = 0.f;

    if (AController* C = GetController())
    {
        C->SetControlRotation(FRotator(IdlePitch, YawDeg, 0.f));
    }
}

void ABryceCharacter::SetFacingYaw(float YawDeg)
{
    BaseYawDeg = YawDeg;
    bMoving = false;
    bW = bA = bS = bD = false;
    TargetLookYaw = 0.f;
    TargetLookPitch = 0.f;
    LookYawOffset = 0.f;
    LookPitchOffset = 0.f;

    if (AController* C = GetController())
    {
        C->SetControlRotation(FRotator(IdlePitch, YawDeg, 0.f));
    }
}

void ABryceCharacter::HideSanityBar()
{
    if (SanityWidgetInstance)
    {
        SanityWidgetInstance->SetVisibility(ESlateVisibility::Hidden);
    }
}

void ABryceCharacter::ShowSanityBar()
{
    if (SanityWidgetInstance)
    {
        SanityWidgetInstance->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void ABryceCharacter::DimWorldLights(float Factor)
{
    UWorld* World = GetWorld();
    if (!World) return;

    for (TObjectIterator<ULightComponent> It; It; ++It)
    {
        ULightComponent* Light = *It;
        if (Light && Light->GetWorld() == World && Light != FlashlightLight)
        {
            Light->SetIntensity(Light->Intensity * Factor);
        }
    }
}

void ABryceCharacter::OnAnyKeyPressed(FKey Key)
{
	UE_LOG(LogTemp, Warning, TEXT("OnAnyKeyPressed: %s  DevMenuOpen=%s"),
		*Key.ToString(),
		bIsDevMenuOpen ? TEXT("true") : TEXT("false"));
	
	if (Key == EKeys::N)
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("OnAnyKeyPressed: Key is pressed"));

	const double NowSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	if (KeyboardClickSound && !PocAudioUtils::IsMasterVolumeMuted() && (LastKeyboardClickTimeSeconds < 0.0 || (NowSeconds - LastKeyboardClickTimeSeconds) >= KeyboardClickCooldownSeconds))
	{
		LastKeyboardClickTimeSeconds = NowSeconds;
		UGameplayStatics::PlaySound2D(this, KeyboardClickSound, PocAudioUtils::ScaleByMasterVolume(1.0f));
	}
}
bool ABryceCharacter::IsDevModeEnabled() const
{
	return bDevModeEnabled;
}
void ABryceCharacter::ToggleDevMenu()
{
	UE_LOG(LogTemp, Warning, TEXT("ToggleDevMenu called"));

	if (bIsGameOver)
	{
		if (bIsDevMenuOpen)
		{
			CloseDevMenu();
		}
		return;
	}
	
	if (bIsDevMenuOpen)
	{
		CloseDevMenu();
	}
	else
	{
		OpenDevMenu();
	}
}

void ABryceCharacter::OpenDevMenu()
{
	UE_LOG(LogTemp, Warning, TEXT("OpenDevMenu called"));
	UE_LOG(LogTemp, Warning, TEXT("DevMenuWidgetClass valid: %s"), DevMenuWidgetClass ? TEXT("Yes") : TEXT("No"));

	if (bIsDevMenuOpen)
	{
		UE_LOG(LogTemp, Warning, TEXT("OpenDevMenu blocked"));
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("No PlayerController"));
		return;
	}

	if (!DevMenuWidgetInstance && DevMenuWidgetClass)
	{
		DevMenuWidgetInstance = CreateWidget<UDevMenuWidget>(PC, DevMenuWidgetClass);
		UE_LOG(LogTemp, Warning, TEXT("CreateWidget attempted"));
	}

	UE_LOG(LogTemp, Warning, TEXT("DevMenuWidgetInstance valid: %s"), DevMenuWidgetInstance ? TEXT("Yes") : TEXT("No"));

	if (!DevMenuWidgetInstance)
	{
		return;
	}

	bIsDevMenuOpen = true;
	bIsInvulnerable = true;

	if (!DevMenuWidgetInstance->IsInViewport())
	{
		DevMenuWidgetInstance->AddToViewport(9000);
		UE_LOG(LogTemp, Warning, TEXT("DevMenu added to viewport"));
	}

	DevMenuWidgetInstance->SetIsFocusable(true);
	DevMenuWidgetInstance->SetKeyboardFocus();
	DevMenuWidgetInstance->RefreshButtonStates();

	PC->bShowMouseCursor = true;
	PC->bEnableClickEvents = true;
	PC->bEnableMouseOverEvents = true;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(DevMenuWidgetInstance->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);

	PC->SetIgnoreLookInput(true);
	PC->SetIgnoreMoveInput(true);

	RefreshCrosshairVisibility();
}

void ABryceCharacter::CloseDevMenu()
{
	UE_LOG(LogTemp, Warning, TEXT("CloseDevMenu called"));

	if (!bIsDevMenuOpen)
	{
		UE_LOG(LogTemp, Warning, TEXT("CloseDevMenu early return"));
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());

	bIsDevMenuOpen = false;
	bIsInvulnerable = bGodModeEnabled;

	if (DevMenuWidgetInstance && DevMenuWidgetInstance->IsInViewport())
	{
		UE_LOG(LogTemp, Warning, TEXT("Removing DevMenu from viewport"));
		DevMenuWidgetInstance->RemoveFromParent();
	}

	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		if (bDevMenuWasTimerRunning)
		{
			UE_LOG(LogTemp, Warning, TEXT("Resuming timer"));
			Counter->ResumeCounter();
		}
	}

	if (PC)
	{
		PC->SetIgnoreLookInput(false);
		PC->SetIgnoreMoveInput(false);

		if (bIsGameOver && GameOverWidgetInstance && GameOverWidgetInstance->IsInViewport())
		{
			UE_LOG(LogTemp, Warning, TEXT("Restoring game over input mode"));
			PC->bShowMouseCursor = true;
			PC->bEnableClickEvents = true;
			PC->bEnableMouseOverEvents = true;
			GameOverWidgetInstance->SetIsFocusable(true);

			FInputModeUIOnly GameOverInputMode;
			GameOverInputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			GameOverInputMode.SetWidgetToFocus(GameOverWidgetInstance->TakeWidget());
			PC->SetInputMode(GameOverInputMode);
			GameOverWidgetInstance->SetKeyboardFocus();
		}
		else if (bIsPauseMenuOpen && PauseMenuInstance)
		{
			UE_LOG(LogTemp, Warning, TEXT("Restoring pause menu input mode"));
			PC->bShowMouseCursor = true;
			PC->bEnableClickEvents = true;
			PC->bEnableMouseOverEvents = true;
			PauseMenuInstance->SetIsFocusable(true);

			FInputModeUIOnly PauseInputMode;
			PauseInputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PauseInputMode.SetWidgetToFocus(PauseMenuInstance->TakeWidget());
			PC->SetInputMode(PauseInputMode);
			PauseMenuInstance->SetKeyboardFocus();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Restoring game input mode"));
			PC->bShowMouseCursor = false;
			PC->SetInputMode(FInputModeGameOnly());
		}
	}

	RefreshCrosshairVisibility();
}

void ABryceCharacter::DevToggleNoclip()
{
	const bool bWasEnabled = bDevModeEnabled;

	DevMode();

	if (!bWasEnabled && bDevModeEnabled && bIsDevMenuOpen)
	{
		CloseDevMenu();
	}
}
/*
void ABryceCharacter::DevPauseTimer()
{
	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		Counter->PauseCounter();
	}
}

void ABryceCharacter::DevResumeTimer()
{
	if (bGodModeEnabled)
	{
		UE_LOG(LogTemp, Log, TEXT("[Dev] ResumeTimer ignored while God Mode is enabled."));
		return;
	}

	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		Counter->ResumeCounter();
	}
}
*/
void ABryceCharacter::DevAddTenSeconds()
{
	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		Counter->AddElapsedSeconds(-10.f);
	}
}

void ABryceCharacter::DevSubtractTenSeconds()
{
	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		Counter->AddElapsedSeconds(10.f);
	}
}

void ABryceCharacter::DevSetTimerToZero()
{
	if (UElapsedTimeCounter* Counter = TimeCounter())
	{
		Counter->AddElapsedSeconds(Counter->GetRemainingSeconds());
	}
}

void ABryceCharacter::DevTogglePauseGame()
{
	if (!GetWorld())
	{
		return;
	}

	const bool bPaused = UGameplayStatics::IsGamePaused(GetWorld());
	UGameplayStatics::SetGamePaused(GetWorld(), !bPaused);
}

bool ABryceCharacter::IsGamePausedForDev() const
{
	if (!GetWorld())
	{
		return false;
	}

	return UGameplayStatics::IsGamePaused(GetWorld());
}

void ABryceCharacter::DevTogglePhone()
{
	if (bIsDevMenuOpen)
	{
		CloseDevMenu();
	}

	TogglePhone();
}

void ABryceCharacter::DevToggleInventory()
{
	if (bIsDevMenuOpen)
	{
		CloseDevMenu();
	}

	ToggleInventory();
}

void ABryceCharacter::DevGiveFlashlight()
{
	if (!Inventory)
	{
		return;
	}

	Inventory->RegisterDisplayName(BrokenFlashlightItemId, BrokenFlashlightDisplayName);
	Inventory->RegisterDisplayName(FlashlightItemId, FlashlightDisplayName);

	if (Inventory->Has(BrokenFlashlightItemId, 1))
	{
		Inventory->Remove(BrokenFlashlightItemId, 1);
	}

	if (!Inventory->Has(FlashlightItemId, 1))
	{
		Inventory->Add(FlashlightItemId, 1);
	}

	bHadFlashlightItem = true;

	if (!bFlashlightOn)
	{
		bFlashlightOn = true;
		if (FlashlightLight)
		{
			FlashlightLight->SetVisibility(true);
			FlashlightLight->SetHiddenInGame(false);
		}
	}
}

void ABryceCharacter::DevToggleFlashlight()
{
	const bool bHadWorkingFlashlight = HasItem(FlashlightItemId, 1);
	DevGiveFlashlight();

	if (bHadWorkingFlashlight)
	{
		ToggleFlashlight();
	}
}
// NIGHT 1 STUFF

// debug toggle
static bool G_RadarNight1Debug = true;


// Testing code
/*
void ABryceCharacter::DemoTimeStart()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->StartCounter();
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("[Time Demo] StartCounter"));
    }
}

void ABryceCharacter::DemoTimePause()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->PauseCounter();
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("[Time Demo] PauseCounter"));
    }
}

void ABryceCharacter::DemoTimeResume()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->ResumeCounter();
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("[Time Demo] ResumeCounter"));
    }
}

void ABryceCharacter::DemoTimeReset()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->ResetCounter(false);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, TEXT("[Time Demo] ResetCounter(false)"));
    }
}

void ABryceCharacter::DemoTimeAdd15Min()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->AddInGameMinutes(15.f);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Silver, TEXT("[Time Demo] +15 in-game minutes"));
    }
}

void ABryceCharacter::DemoTimeSub15Min()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->AddInGameMinutes(-15.f);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Silver, TEXT("[Time Demo] -15 in-game minutes"));
    }
}

void ABryceCharacter::DemoTimeStartNextNight()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->StartNextNight();
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("[Time Demo] StartNextNight"));
    }
}

void ABryceCharacter::DemoTimeAdd30RealSeconds()
{
    if (UElapsedTimeCounter* Time = TimeCounter())
    {
        Time->AddElapsedSeconds(30.f);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Silver, TEXT("[Time Demo] +30 real seconds"));
    }
}
*/

/*
float ABryceCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
                                  AController* EventInstigator, AActor* DamageCauser)
{
    if (bDevModeEnabled)
    {
        UE_LOG(LogTemp, Verbose, TEXT("[DevMode] Damage ignored"));
        return 0.f;
    }

    return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}
*/
