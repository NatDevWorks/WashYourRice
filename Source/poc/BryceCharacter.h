#pragma once

#include "CoreMinimal.h"
#include "PlayerCharacter.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "Computer/ComputerInterfaceController.h"
#include "TimerManager.h"
#include "BryceCharacter.generated.h"

UENUM(BlueprintType)
enum class EGameOverReason : uint8
{
	Generic UMETA(DisplayName="Generic"),
	TimeRanOut UMETA(DisplayName="Time Ran Out"),
	RiceSpill UMETA(DisplayName="Rice Spill"),
	StalkerCaught UMETA(DisplayName="Stalker Caught")
};

class USpringArmComponent;
class AInteractableZone;
class UCrosshairWidget;
class ARadarEnemy;
class AJumpscareEnemy;
class AStalkerEnemy;
class URadarWidget;
class UBoxComponent;
class UInventoryComponent;
class AItemPickup;
class UInventoryAppWidget;
class USanityComponent;
class UDebugOverlay;
class USpotLightComponent;
class UPauseMenuControllerWidget;
class UGameNotificationWidget;
class UDialogueWidget;
class UElapsedTimeCounter;
class UTutorialSequence;
class UJumpscareWidget;
class UDevMenuWidget;
enum class EInteractableZoneType : uint8;

DECLARE_MULTICAST_DELEGATE(FOnPlayerAction);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerPuzzleResult, bool /*bCorrect*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnComputerInterfaceStateChanged, bool /*bIsOpen*/);

UCLASS()
class POC_API ABryceCharacter : public APlayerCharacter
{
    GENERATED_BODY()

public:
    ABryceCharacter();

    // crosshair stuff
    UFUNCTION(BlueprintCallable, Category="UI")
    void CrosshairOff();

    UFUNCTION(BlueprintCallable, Category="UI")
    void CrosshairOn();

    UFUNCTION(BlueprintCallable, Category="UI")
    void SetComputerUIOpen(bool bOpen);

    // inventory
    UFUNCTION(BlueprintCallable, Category="UI")
    void OpenInventoryApp(class APlayerController* PC = nullptr);
    UFUNCTION(BlueprintCallable, Category="UI")
    void CloseInventoryApp(class APlayerController* PC = nullptr);

    UFUNCTION()
    void ToggleInventory();
    UFUNCTION()
    void TogglePhone();
    
    // Dev mode toggle
    UFUNCTION()
    void ToggleDebugOverlay();
	// Dev mode gui
    UFUNCTION(BlueprintCallable, Category="Dev")
    void DevMode();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void ToggleDevMenu();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void OpenDevMenu();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void CloseDevMenu();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevToggleNoclip();
	/*
	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevPauseTimer();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevResumeTimer();
	*/
	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevAddTenSeconds();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevSubtractTenSeconds();
	
	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevSetTimerToZero();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevTriggerGameOver();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevToggleGodMode();

	UFUNCTION(BlueprintPure, Category="Dev")
	bool IsGodModeEnabled() const { return bGodModeEnabled; }

	UFUNCTION(BlueprintPure, Category="Dev")
	bool IsSanityDrainSuppressed() const { return bSanityDrainSuppressed; }

	UFUNCTION(BlueprintCallable, Category="Dev")
	bool DevSpawnRadarEnemy();

	UFUNCTION(BlueprintCallable, Category="Dev")
	bool DevSpawnJumpscareEnemy();

	UFUNCTION(BlueprintCallable, Category="Dev")
	bool DevSpawnStalkerEnemy();

	UFUNCTION(BlueprintCallable, Category="Dev")
	bool DevTriggerRiceSpillEvent();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevTogglePhone();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevToggleInventory();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevToggleFlashlight();

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevGiveFlashlight();

	UFUNCTION(BlueprintPure, Category="Events|Rice Spill")
	TSubclassOf<AItemPickup> GetRiceSpillPickupClassOverride() const { return RiceSpillPickupClassOverride; }

	UFUNCTION(BlueprintCallable, Category="Dev")
	void DevTogglePauseGame();

	UFUNCTION(BlueprintCallable, Category="Dev")
	bool IsGamePausedForDev() const;
	
	// Dev Menu
	UPROPERTY(EditDefaultsOnly, Category="DevMode")
	TSubclassOf<UDevMenuWidget> DevMenuWidgetClass;

	UPROPERTY()
	UDevMenuWidget* DevMenuWidgetInstance = nullptr;

	UPROPERTY(VisibleAnywhere, Category="DevMode")
	bool bIsDevMenuOpen = false;

	bool bDevMenuWasTimerRunning = false;
	
	// Inventory helpers
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool GiveItemById(FName ItemId, int32 Count = 1, const FText& DisplayName = FText());

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool HasItem(FName ItemId, int32 Count = 1) const;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	UInventoryComponent* GetInventoryComponent() const { return Inventory; }

	// flashlight crafting item accessors
	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FName GetBatteryItemId() const { return BatteryItemId; }

	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FText GetBatteryDisplayName() const { return BatteryDisplayName; }

	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FName GetBrokenFlashlightItemId() const { return BrokenFlashlightItemId; }

	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FText GetBrokenFlashlightDisplayName() const { return BrokenFlashlightDisplayName; }

	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FName GetFlashlightItemId() const { return FlashlightItemId; }

	UFUNCTION(BlueprintCallable, Category="Flashlight|Items")
	FText GetFlashlightDisplayName() const { return FlashlightDisplayName; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FName GetWoodenBoardsItemId() const { return WoodenBoardsItemId; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FText GetWoodenBoardsDisplayName() const { return WoodenBoardsDisplayName; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FName GetBowlOfRiceItemId() const { return BowlOfRiceItemId; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FText GetBowlOfRiceDisplayName() const { return BowlOfRiceDisplayName; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FName GetRiceSpillItemId() const { return RiceSpillItemId; }

	UFUNCTION(BlueprintCallable, Category="Inventory|Items")
	FText GetRiceSpillDisplayName() const { return RiceSpillDisplayName; }

	UFUNCTION(BlueprintCallable, Category="GameOver")
	void TriggerGameOver();

	UFUNCTION(BlueprintCallable, Category="GameOver")
	void TriggerGameOverForReason(EGameOverReason Reason);

	// flashlight
	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void ToggleFlashlight();

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	bool IsFlashlightOn() const { return bFlashlightOn; }



    // Sanity testing functions
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestSanityDamage();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestSanityHeal();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestStartDrain();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestStopDrain();

	/** Called by the computer zone after the player checks an answer.
	 *  bCorrect=true should slightly reward, false should penalize. */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void OnPuzzleAnswerValidated(bool bCorrect);

	UFUNCTION(BlueprintCallable, Category="Sanity")
	void ApplySanityDelta(float Delta);

	UFUNCTION(BlueprintPure, Category="Sanity")
	float GetCurrentSanity() const;

	UFUNCTION(BlueprintPure, Category="Sanity")
	float GetMaxSanity() const;

	UFUNCTION(BlueprintPure, Category="Sanity")
	float GetSanityFraction() const;

	UFUNCTION(BlueprintCallable, Category="Sanity")
	bool IsSanityDepleted() const;


	// bed rest
	UFUNCTION(BlueprintCallable, Category="Sanity|Rest")
	bool IsResting() const { return bIsResting; }

	UFUNCTION(BlueprintCallable, Category="Sanity|Rest")	void BeginResting(float MinRecoverPerSecond, float MaxRecoverPerSecond, float TickIntervalSeconds = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Sanity|Rest")	void EndResting();

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnRestingStateChanged, bool /*bIsResting*/);
	FOnRestingStateChanged OnRestingStateChanged;


    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<class UPauseMenuWidget> PauseMenuClass;

    UPROPERTY()
    UPauseMenuWidget* PauseMenuInstance = nullptr;
    
    /** Open the pause menu. */
    void OpenPauseMenu();
    /** Closes the pause menu. */
    UFUNCTION()
    void ClosePauseMenu();
    // Toggles the visibility of the pause menu */
    void TogglePauseMenu();

	/** Force close the computer UI when sanity is too low. */
	DECLARE_MULTICAST_DELEGATE(FOnRequestForceCloseComputer);
	FOnRequestForceCloseComputer OnRequestForceCloseComputer;

	FOnPlayerAction OnPlayerWASDPressed;
	FOnPlayerAction OnPlayerClickedToMove;
	FOnPlayerAction OnPlayerOpenedInventory;
	FOnPlayerAction OnPlayerClosedInventory;
	FOnPlayerAction OnPlayerOpenedComputer;
	FOnComputerInterfaceStateChanged OnComputerInterfaceStateChanged;
	FOnPlayerAction OnPlayerInventoryChanged;
	FOnPlayerPuzzleResult OnPlayerPuzzleResult;

	bool IsTutorialActive() const;
	bool IsComputerLockedByTutorial() const;
	bool ShouldBlockTutorialInteractable(EInteractableZoneType ZoneType, const FText& ZoneName);
	UTutorialSequence* GetTutorialSequence() { return TutorialSequence; }
	const UTutorialSequence* GetTutorialSequence() const { return TutorialSequence; }

	FString GetBoundActionKeyName(FName ActionName, const FString& Fallback = FString()) const;
	FString GetInteractKeyName() const;
	FString GetInventoryKeyName() const;
	void RefreshInputHintVisuals();

	UPROPERTY(EditAnywhere, Category="Tutorial")
	FVector TutorialEndPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category="Tutorial")
	float TutorialEndYaw = 0.f;

	void SetPositionAndYaw(const FVector& Position, float YawDeg);
	void SetFacingYaw(float YawDeg);
	void DimWorldLights(float Factor);

	void HideSanityBar();
	void ShowSanityBar();

	/** Game notifciations and Dialogue */
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowGameNotification(const FText& Text);
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowGameNotificationCentered(const FText& Text);
	/** Left-aligned, vertically centered, black background. Use only for "Tutorial" and "Night 1" titles. */
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowGameNotificationTutorialTitle(const FText& Text, float DisplayDuration = 5.f);
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowGameNotificationOnce(FName Id, const FText& Text);
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowMutedAudioEnemySpawnNotification();
	UFUNCTION(BlueprintCallable, Category = "UI|Popups")
	void ShowDialogue(const FText& Text, float DisplayDuration = 6.f, FLinearColor TextColor = FLinearColor::White);

	UGameNotificationWidget* GetGameNotificationWidget() const { return GameNotificationInstance; }

	bool bTutorialRequested = false;

    // Invulnerability while in dev mode
    /*
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
                             AController* EventInstigator, AActor* DamageCauser) override;
    */
    bool bIsInvulnerable = false;
	
	// Night/Time Progression
	UElapsedTimeCounter* TimeCounter() const;
	
	// testing
	/*
	void DemoTimeStart();
	void DemoTimePause();
	void DemoTimeResume();
	void DemoTimeReset();
	void DemoTimeAdd15Min();
	void DemoTimeSub15Min();
	void DemoTimeStartNextNight();
	void DemoTimeAdd30RealSeconds();
	*/
	
	// Night scripting hooks (driven by UNightFlowSubsystem / scenario classes)
	UFUNCTION(BlueprintCallable, Category="Night")
	void OnNightStarted(int32 NightNumber);

	// Radar puzzle control (scenario-driven)
	UFUNCTION(BlueprintCallable, Category="Enemies|Radar")
	void ForceOpenRadarPuzzle(ARadarEnemy* Enemy);
	
	void ForceCloseNonPausedUIForEnemyAttack(bool bCloseRadarUIIfOpen = true);

	UFUNCTION(BlueprintCallable, Category="Enemies|Radar")
	bool IsRadarUIOpen() const { return bIsRadarOpen; }

	// sanity interaction for the radar tuning puzzle
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sanity|Radar", meta=(ClampMin="0.0"))
	float RadarPuzzleSanityDrainPerSecond = 0.25f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sanity|Radar", meta=(ClampMin="0.01"))
	float RadarPuzzleSanityDrainTickInterval = 1.0f;
	
	int32 GetCurrentNightNumber() const { return CurrentNightNumber; }

	bool IsRadarNightEnabled(int32 NightNumber) const;
	TSubclassOf<ARadarEnemy> GetRadarEnemyClassForNight(int32 NightNumber) const;
	int32 GetRadarStartHourForNight(int32 NightNumber) const;
	int32 GetRadarStartMinuteForNight(int32 NightNumber) const;
	float GetRadarForcePuzzleAfterSecondsForNight(int32 NightNumber) const;
	float GetRadarFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const;
	float GetRadarFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const;
	float GetRadarSpawnIntervalMinMinutesForNight(int32 NightNumber) const;
	float GetRadarSpawnIntervalMaxMinutesForNight(int32 NightNumber) const;
	float GetRadarSpawnMinDistanceForNight(int32 NightNumber) const;
	float GetRadarSpawnMaxDistanceForNight(int32 NightNumber) const;
	float GetRadarSpawnCollisionRadiusForNight(int32 NightNumber) const;
	int32 GetRadarSpawnMaxAttemptsForNight(int32 NightNumber) const;

	bool IsRadarNight1Enabled() const { return IsRadarNightEnabled(1); }
	TSubclassOf<ARadarEnemy> GetRadarEnemyNight1Class() const { return GetRadarEnemyClassForNight(1); }
	int32 GetRadarNight1StartHour() const { return GetRadarStartHourForNight(1); }
	int32 GetRadarNight1StartMinute() const { return GetRadarStartMinuteForNight(1); }
	float GetRadarNight1ForcePuzzleAfterSeconds() const { return GetRadarForcePuzzleAfterSecondsForNight(1); }
	float GetRadarNight1FirstSpawnDelayMinMinutes() const { return GetRadarFirstSpawnDelayMinMinutesForNight(1); }
	float GetRadarNight1FirstSpawnDelayMaxMinutes() const { return GetRadarFirstSpawnDelayMaxMinutesForNight(1); }
	float GetRadarNight1SpawnIntervalMinMinutes() const { return GetRadarSpawnIntervalMinMinutesForNight(1); }
	float GetRadarNight1SpawnIntervalMaxMinutes() const { return GetRadarSpawnIntervalMaxMinutesForNight(1); }
	float GetRadarSpawnMinDistance() const { return GetRadarSpawnMinDistanceForNight(1); }
	float GetRadarSpawnMaxDistance() const { return GetRadarSpawnMaxDistanceForNight(1); }
	float GetRadarSpawnCollisionRadius() const { return GetRadarSpawnCollisionRadiusForNight(1); }
	int32 GetRadarSpawnMaxAttempts() const { return GetRadarSpawnMaxAttemptsForNight(1); }

	// Jumpscare enemy tuning accessors
	bool IsJumpscareNightEnabled(int32 NightNumber) const;
	TSubclassOf<AJumpscareEnemy> GetJumpscareEnemyClassForNight(int32 NightNumber) const;
	int32 GetJumpscareStartHourForNight(int32 NightNumber) const;
	int32 GetJumpscareStartMinuteForNight(int32 NightNumber) const;
	float GetJumpscareBeginApproachAfterSecondsForNight(int32 NightNumber) const;
	float GetJumpscareFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const;
	float GetJumpscareFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const;
	float GetJumpscareSpawnIntervalMinMinutesForNight(int32 NightNumber) const;
	float GetJumpscareSpawnIntervalMaxMinutesForNight(int32 NightNumber) const;
	float GetJumpscareSpawnMinDistanceForNight(int32 NightNumber) const;
	float GetJumpscareSpawnMaxDistanceForNight(int32 NightNumber) const;
	float GetJumpscareSpawnCollisionRadiusForNight(int32 NightNumber) const;
	int32 GetJumpscareSpawnMaxAttemptsForNight(int32 NightNumber) const;

	bool IsJumpscareNight1Enabled() const { return IsJumpscareNightEnabled(1); }
	TSubclassOf<AJumpscareEnemy> GetJumpscareEnemyNight1Class() const { return GetJumpscareEnemyClassForNight(1); }
	int32 GetJumpscareNight1StartHour() const { return GetJumpscareStartHourForNight(1); }
	int32 GetJumpscareNight1StartMinute() const { return GetJumpscareStartMinuteForNight(1); }
	float GetJumpscareNight1BeginApproachAfterSeconds() const { return GetJumpscareBeginApproachAfterSecondsForNight(1); }
	float GetJumpscareNight1FirstSpawnDelayMinMinutes() const { return GetJumpscareFirstSpawnDelayMinMinutesForNight(1); }
	float GetJumpscareNight1FirstSpawnDelayMaxMinutes() const { return GetJumpscareFirstSpawnDelayMaxMinutesForNight(1); }
	float GetJumpscareNight1SpawnIntervalMinMinutes() const { return GetJumpscareSpawnIntervalMinMinutesForNight(1); }
	float GetJumpscareNight1SpawnIntervalMaxMinutes() const { return GetJumpscareSpawnIntervalMaxMinutesForNight(1); }
	float GetJumpscareSpawnMinDistance() const { return GetJumpscareSpawnMinDistanceForNight(1); }
	float GetJumpscareSpawnMaxDistance() const { return GetJumpscareSpawnMaxDistanceForNight(1); }
	float GetJumpscareSpawnCollisionRadius() const { return GetJumpscareSpawnCollisionRadiusForNight(1); }
	int32 GetJumpscareSpawnMaxAttempts() const { return GetJumpscareSpawnMaxAttemptsForNight(1); }

	// Stalker enemy tuning accessors
	bool IsStalkerNightEnabled(int32 NightNumber) const;
	TSubclassOf<AStalkerEnemy> GetStalkerEnemyClassForNight(int32 NightNumber) const;
	int32 GetStalkerStartHourForNight(int32 NightNumber) const;
	int32 GetStalkerStartMinuteForNight(int32 NightNumber) const;
	float GetStalkerWarningDurationSecondsForNight(int32 NightNumber) const;
	float GetStalkerFirstSpawnDelayMinMinutesForNight(int32 NightNumber) const;
	float GetStalkerFirstSpawnDelayMaxMinutesForNight(int32 NightNumber) const;
	float GetStalkerSpawnIntervalMinMinutesForNight(int32 NightNumber) const;
	float GetStalkerSpawnIntervalMaxMinutesForNight(int32 NightNumber) const;

	// Jumpscare UI
	UFUNCTION(BlueprintCallable, Category="UI|Jumpscare")
	void ShowJumpscare(const FText& Text, float DisplayDurationSeconds = -1.f);

	// Keyboard click SFX (AnyKey)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|UI")
	USoundBase* KeyboardClickSound = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Audio|UI", meta=(ClampMin="0.0"))
	float KeyboardClickCooldownSeconds = 0.05f;

	double LastKeyboardClickTimeSeconds = -1.0;

	void OnAnyKeyPressed(FKey Key);
	// Enable Dev mode
	UFUNCTION(BlueprintCallable, Category="Dev")
	bool IsDevModeEnabled() const;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

  // zone highlight stuff
    UPROPERTY(EditAnywhere, Category="Interaction|Highlight")
    bool bEnableInteractableZoneHighlight = true;
	
	// max distance for highlighting zones under the crosshair. 0 or negative = unlimited
    UPROPERTY(EditAnywhere, Category="Interaction|Highlight")
    float InteractableZoneHighlightMaxDistance = 3500.f;

    /** highlight color */
    UPROPERTY(EditAnywhere, Category="Interaction|Highlight")
    FLinearColor InteractableZoneHighlightColor = FLinearColor(0.f, 1.f, 0.f, 1.f);

    /** if true, use each zone's DefaultHighlightColor instead of the player override color */
    UPROPERTY(EditAnywhere, Category="Interaction|Highlight")
    bool bUseZoneDefaultHighlightColor = false;

    UPROPERTY()
    TWeakObjectPtr<AInteractableZone> FocusedHighlightZone;

    UPROPERTY()
    TWeakObjectPtr<AItemPickup> FocusedHighlightPickup;

	UPROPERTY(EditAnywhere, Category="Performance|Interaction", meta=(ClampMin="0.01"))
	float InteractableZoneHighlightUpdateIntervalSeconds = 0.05f;

	float InteractableZoneHighlightAccumSeconds = 0.f;

    void UpdateInteractableZoneHighlight();
    void ClearInteractableZoneHighlight();

    bool GetZoneDockFromPlayerSide(const class AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    USpringArmComponent* SpringArm = nullptr;
	// flashlight component (always exists; only usable when FlashlightItemId is in inventory)
	UPROPERTY(VisibleAnywhere, Category="Flashlight")
	USpotLightComponent* FlashlightLight = nullptr;

	UPROPERTY(VisibleAnywhere, Category="Flashlight")
	bool bFlashlightOn = false;

	bool bHadFlashlightItem = false;

	// tracks continuous exposure time on an enemy
	UPROPERTY()
	TWeakObjectPtr<AActor> FlashlightTrackedEnemy;

	float FlashlightEnemyExposureSeconds = 0.f;

	UPROPERTY(EditAnywhere, Category="Performance|Flashlight", meta=(ClampMin="0.01"))
	float FlashlightEnemyCheckIntervalSeconds = 0.05f;

	float FlashlightEnemyCheckAccumSeconds = 0.f;

	UFUNCTION()
	void HandleInventoryChanged();

	void UpdateFlashlightEnemyCheck(float DeltaSeconds);


    bool bW=false, bA=false, bS=false, bD=false;
    bool bRequireKeyRepress=false;

    void KeyW(bool Pressed);
    void KeyA(bool Pressed);
    void KeyS(bool Pressed);
    void KeyD(bool Pressed);

    bool ComputeDesiredYawFromKeys(float& OutYawDeg) const;

    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float YawInterpSpeed   = 6.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float PitchInterpSpeed = 6.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float IdlePitch        = 0.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float RunningPitch     = -12.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning", meta=(ClampMin="-89.0", ClampMax="89.0")) float RestingPitch = 80.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float BasePitchInterpSpeed = 8.f;

    float BaseYawDeg = 0.f;
    float CurrentBasePitch = 0.f;

    UPROPERTY(EditAnywhere, Category="Move|Tuning") float RunSpeed         = 600.f;
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float AcceptanceRadius = 60.f;
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float ZoneOverlapDepth = 6.f;

	// manual coords since math isnt working
    UPROPERTY(EditAnywhere, Category="Move|Fixed Zone Targets") FVector BedZoneTargetWorld = FVector(330.f, 170.f, 108.f);
    UPROPERTY(EditAnywhere, Category="Move|Fixed Zone Targets") FVector ComputerZoneTargetWorld = FVector(810.f, 170.f, 108.f);
    UPROPERTY(EditAnywhere, Category="Move|Fixed Zone Targets") FVector WindowZoneTargetWorld = FVector(680.f, 720.f, 108.f);
    UPROPERTY(EditAnywhere, Category="Move|Fixed Zone Targets") FVector ServerZoneTargetWorld = FVector(750.f, -330.f, 108.f);
    UPROPERTY(EditAnywhere, Category="Move|Fixed Zone Targets") FVector DoorZoneTargetWorld = FVector(460.f, -340.f, 108.f);

    bool    bMoving       = false;
    FVector MoveTarget    = FVector::ZeroVector;
    float   TravelYawDeg  = 0.f;

    void ClickInteract();
    void InteractPressed();
    void CancelMove();
    bool TraceCenter(FHitResult& OutHit, const TArray<AActor*>& ActorsToIgnore = {}) const;
    void UpdateRotations(float DT);
    AInteractableZone* GetOverlappedZone() const;

    UFUNCTION() void FaceForwardPressed();  
    UFUNCTION() void FaceForwardReleased();
    UFUNCTION() void FaceLeftPressed();     
    UFUNCTION() void FaceLeftReleased();
    UFUNCTION() void FaceBackPressed();     
    UFUNCTION() void FaceBackReleased();
    UFUNCTION() void FaceRightPressed();    
    UFUNCTION() void FaceRightReleased();

    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<class UCrosshairWidget> CrosshairClass;

    UPROPERTY()
    UCrosshairWidget* CrosshairInstance = nullptr;

    void RefreshCrosshairVisibility();

    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookYawOffsetDeg   = 55.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookPitchUpDeg     = 28.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookPitchDownDeg   = 22.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook", meta=(ClampMin="60.0", ClampMax="120.0")) float CameraFieldOfView = 100.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float LookSensitivityYaw    = 1.0f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float LookSensitivityPitch  = 1.0f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float LookInterpSpeed       = 10.f;

    float LookYawOffset   = 0.f;
    float LookPitchOffset = 0.f;
    float TargetLookYaw   = 0.f;
    float TargetLookPitch = 0.f;

    void OnTurn(float AxisValue);
    void OnLookUp(float AxisValue);

    UPROPERTY() AInteractableZone* ActiveMoveZone = nullptr;
    FVector ApproachDirWorld = FVector::ZeroVector;
    float ComputeFaceYawFromApproach(AInteractableZone* Zone, const FVector& ApproachDir) const;
    bool GetFixedZoneTarget(const class AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const;

    float ArrivalYawDeg = 0.f;
    
    ComputerInterfaceController ComputerUI;

    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<URadarWidget> RadarWidgetClass;

    UPROPERTY()
    URadarWidget* RadarWidgetInstance = nullptr;

    UPROPERTY()
    bool bIsRadarOpen = false;

    UPROPERTY()
    ARadarEnemy* PendingRadarEnemy = nullptr;

    bool GetDockFromBox(const UBoxComponent* Box, FVector& OutPos, float& OutYaw) const;

    void OpenRadarUI(class APlayerController* PC);
    void CloseRadarUI(class APlayerController* PC);

    UFUNCTION()
    void HandleRadarClosed();

	// Radar puzzle sanity drain runtime state
	float RadarPuzzleDrainAccumSeconds = 0.f;
	float RadarPuzzleElapsedSeconds = 0.f;
	bool  bRadarPuzzleDrainActive = false;

    // inventory
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
    UInventoryComponent* Inventory = nullptr;
    
	// flashlight item IDs
	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FName BatteryItemId = TEXT("battery");

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FName BrokenFlashlightItemId = TEXT("broken_flashlight");

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FName FlashlightItemId = TEXT("flashlight");

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	bool bStartWithBrokenFlashlight = true;

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	bool bAutoRegisterFlashlightRecipe = true;

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	bool bAutoTurnOnFlashlightWhenCrafted = true;

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FText BatteryDisplayName = FText::FromString(TEXT("Battery"));

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FText BrokenFlashlightDisplayName = FText::FromString(TEXT("Broken Flashlight"));

	UPROPERTY(EditAnywhere, Category="Flashlight|Items")
	FText FlashlightDisplayName = FText::FromString(TEXT("Flashlight"));

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FName WoodenBoardsItemId = TEXT("wooden_boards");

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FText WoodenBoardsDisplayName = FText::FromString(TEXT("Wooden Boards"));

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FName BowlOfRiceItemId = TEXT("bowl_of_rice");

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FText BowlOfRiceDisplayName = FText::FromString(TEXT("Bowl of Rice"));

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FName RiceSpillItemId = TEXT("rice_spill");

	UPROPERTY(EditAnywhere, Category="Inventory|Items")
	FText RiceSpillDisplayName = FText::FromString(TEXT("Rice Pile"));

	UPROPERTY(EditAnywhere, Category="Events|Rice Spill")
	TSubclassOf<AItemPickup> RiceSpillPickupClassOverride;

    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<UInventoryAppWidget> InventoryWidgetClass;

    UPROPERTY()
    UInventoryAppWidget* InventoryWidgetInstance = nullptr;

    UPROPERTY()
    bool bIsInventoryOpen = false;
    
    UPROPERTY()
    AItemPickup* PendingPickup = nullptr;

    //Sanity
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sanity")
    USanityComponent* SanityComponent = nullptr;
    
    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<class USanityWidget> SanityWidgetClass;

    UPROPERTY()
    class USanityWidget* SanityWidgetInstance = nullptr;
	
	UPROPERTY(EditAnywhere, Category="Sanity|Computer", meta=(ClampMin="0.0"))
	float SanityForceCloseComputerThreshold = 0.0f;

	// natural sanity drain
	UPROPERTY(EditAnywhere, Category="Sanity|PassiveDrain")	bool bEnableNaturalSanityDrain = true;
	UPROPERTY(EditAnywhere, Category="Sanity|PassiveDrain", meta=(ClampMin="0.0"))	float NaturalSanityDrainStartPerSecond = 0.02f;
	UPROPERTY(EditAnywhere, Category="Sanity|PassiveDrain", meta=(ClampMin="0.0"))	float NaturalSanityDrainEndPerSecond = 0.12f;
	UPROPERTY(EditAnywhere, Category="Sanity|PassiveDrain", meta=(ClampMin="0.0"))	float NaturalSanityDrainJitterPerSecond = 0.02f;
	UPROPERTY(EditAnywhere, Category="Sanity|PassiveDrain", meta=(ClampMin="0.1"))	float NaturalSanityDrainUpdateIntervalSeconds = 4.0f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake")
	bool bEnableLowSanityHallucinationShake = true;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.0", ClampMax="1.0"))
	float LowSanityHallucinationShakeStartFraction = 0.10f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.0"))
	float LowSanityHallucinationMaxYawDegrees = 1.0f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.0"))
	float LowSanityHallucinationMaxPitchDegrees = 0.75f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.0"))
	float LowSanityHallucinationMaxCameraOffset = 4.0f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.1"))
	float LowSanityHallucinationNoiseSpeed = 10.0f;

	UPROPERTY(EditAnywhere, Category="Sanity|HallucinationShake", meta=(ClampMin="0.1"))
	float LowSanityHallucinationInterpSpeed = 12.0f;

	// runtime state for natural drain
	bool bSanityNightActive = false;
	float NaturalDrainUpdateAccumSeconds = 0.f;
	float LowSanityHallucinationTime = 0.f;
	float CurrentHallucinationShakeYaw = 0.f;
	float CurrentHallucinationShakePitch = 0.f;
	FVector CurrentHallucinationCameraOffset = FVector::ZeroVector;
	FVector DefaultCameraRelativeLocation = FVector::ZeroVector;
	FRotator DefaultCameraRelativeRotation = FRotator::ZeroRotator;

	// bed resting state
	bool bIsResting = false;

	void UpdateNaturalSanityDrain(float DeltaSeconds);
	void UpdateLowSanityHallucinationShake(float DeltaSeconds);
	float GetLowSanityHallucinationShakeStrength() const;
	bool HasAnyActiveEnemyActors() const;
	bool TryFindManualRadarSpawnLocation(FVector& OutLocation) const;
	bool TryFindManualGroundSpawnLocation(float MinDistance, float MaxDistance, float CollisionRadius, float CollisionHalfHeight, FVector& OutLocation) const;
	void SetGodModeEnabled(bool bEnabled);


    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<class UHallucinationWidget> HallucinationWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Popups")
	TSubclassOf<UGameNotificationWidget> GameNotificationWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Popups")
	TSubclassOf<UDialogueWidget> DialogueWidgetClass;

	UPROPERTY()
	UGameNotificationWidget* GameNotificationInstance = nullptr;

	UPROPERTY()
	UDialogueWidget* DialogueInstance = nullptr;

	TSet<FName> ShownNotificationIds;

	// Tutorial flow (delegated to UTutorialSequence in Tutorial/)
	UPROPERTY()
	UTutorialSequence* TutorialSequence = nullptr;

	// Developer mode
    UPROPERTY(VisibleAnywhere, Category="Debug")
    UDebugOverlay* DebugOverlay = nullptr;
    
    UPROPERTY(EditAnywhere, Category="DevMode")
    float DevFlySpeed = 3000.f;   // high-speed fly while in dev mode
    bool bDevModeEnabled = false;
    bool bGodModeEnabled = false;
    bool bSanityDrainSuppressed = false;
    bool bGodModePausedTimer = false;

    EMovementMode PrevMoveMode;
    TEnumAsByte<ECollisionEnabled::Type> PrevCollision;
    bool bPrevCursorVisible = false;

    FVector SavedLocation;
    FRotator SavedRotation;

    // Pause Menu

    UPROPERTY(EditDefaultsOnly, Category="UI")
    FName MainMenuLevelName = "TitleScreen";

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Night")
	int32 CurrentNightNumber = 1;
    
    UPROPERTY()
    bool bIsPauseMenuOpen = false;
	

	// NIGHT 1 - RADAR ENEMY (TUNING ONLY; SPAWN LOGIC IS IN UNight1Scenario)

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1")
	bool bEnableRadarNight1 = true;
	
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1")
	TSubclassOf<ARadarEnemy> RadarEnemyClass;

	// radar enemy may begin spawning at 1:30 AM
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1")
	int32 RadarNight1StartHour24 = 1;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1")
	int32 RadarNight1StartMinute = 30;

	// counter for how long has elapsed without killing enemy
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0.1"))
	float RadarNight1ForcePuzzleAfterSeconds = 10.0f;

	// spawn delay
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarNight1FirstSpawnDelayMinMinutes = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarNight1FirstSpawnDelayMaxMinutes = 45.0f;
	
	// spawn interval
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarNight1SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarNight1SpawnIntervalMaxMinutes = 180.0f;

	// spawn distance
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarSpawnMinDistance = 180.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarSpawnMaxDistance = 420.0f;
	
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="0"))
	float RadarSpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night1", meta=(ClampMin="1"))
	int32 RadarSpawnMaxAttempts = 16;
	

	// NIGHT 2 - RADAR ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2")
	bool bEnableRadarNight2 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2")
	TSubclassOf<ARadarEnemy> RadarEnemyNight2Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2")
	int32 RadarNight2StartHour24 = 1;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2")
	int32 RadarNight2StartMinute = 30;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0.1"))
	float RadarNight2ForcePuzzleAfterSeconds = 10.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2FirstSpawnDelayMinMinutes = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2FirstSpawnDelayMaxMinutes = 45.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2SpawnIntervalMaxMinutes = 180.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2SpawnMinDistance = 180.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2SpawnMaxDistance = 420.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="0"))
	float RadarNight2SpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night2", meta=(ClampMin="1"))
	int32 RadarNight2SpawnMaxAttempts = 16;

	// NIGHT 3 - RADAR ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3")
	bool bEnableRadarNight3 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3")
	TSubclassOf<ARadarEnemy> RadarEnemyNight3Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3")
	int32 RadarNight3StartHour24 = 1;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3")
	int32 RadarNight3StartMinute = 30;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0.1"))
	float RadarNight3ForcePuzzleAfterSeconds = 10.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3FirstSpawnDelayMinMinutes = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3FirstSpawnDelayMaxMinutes = 45.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3SpawnIntervalMaxMinutes = 180.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3SpawnMinDistance = 180.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3SpawnMaxDistance = 420.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="0"))
	float RadarNight3SpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Radar|Night3", meta=(ClampMin="1"))
	int32 RadarNight3SpawnMaxAttempts = 16;

	UPROPERTY()
	TWeakObjectPtr<ARadarEnemy> RadarEnemyForWidget;

	// NIGHT 1 - JUMPSCARE ENEMY (TUNING ONLY; SPAWN LOGIC IS IN UNight1Scenario)

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1")
	bool bEnableJumpscareNight1 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1")
	TSubclassOf<AJumpscareEnemy> JumpscareEnemyClass;

	// jumpscare enemy may begin spawning at 2:00 AM by default
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1")
	int32 JumpscareNight1StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1")
	int32 JumpscareNight1StartMinute = 0;

	// after being ignored for this many seconds, the enemy begins moving toward the player
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0.1"))
	float JumpscareNight1BeginApproachAfterSeconds = 10.0f;

	// spawn delay
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareNight1FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareNight1FirstSpawnDelayMaxMinutes = 60.0f;

	// spawn interval
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareNight1SpawnIntervalMinMinutes = 160.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareNight1SpawnIntervalMaxMinutes = 220.0f;

	// spawn distance
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareSpawnMinDistance = 200.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareSpawnMaxDistance = 460.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="0"))
	float JumpscareSpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night1", meta=(ClampMin="1"))
	int32 JumpscareSpawnMaxAttempts = 16;


	// NIGHT 2 - JUMPSCARE ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2")
	bool bEnableJumpscareNight2 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2")
	TSubclassOf<AJumpscareEnemy> JumpscareEnemyNight2Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2")
	int32 JumpscareNight2StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2")
	int32 JumpscareNight2StartMinute = 0;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0.1"))
	float JumpscareNight2BeginApproachAfterSeconds = 10.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2FirstSpawnDelayMaxMinutes = 60.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2SpawnIntervalMinMinutes = 160.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2SpawnIntervalMaxMinutes = 220.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2SpawnMinDistance = 200.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2SpawnMaxDistance = 460.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="0"))
	float JumpscareNight2SpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night2", meta=(ClampMin="1"))
	int32 JumpscareNight2SpawnMaxAttempts = 16;

	// NIGHT 3 - JUMPSCARE ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3")
	bool bEnableJumpscareNight3 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3")
	TSubclassOf<AJumpscareEnemy> JumpscareEnemyNight3Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3")
	int32 JumpscareNight3StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3")
	int32 JumpscareNight3StartMinute = 0;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0.1"))
	float JumpscareNight3BeginApproachAfterSeconds = 10.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3FirstSpawnDelayMaxMinutes = 60.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3SpawnIntervalMinMinutes = 160.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3SpawnIntervalMaxMinutes = 220.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3SpawnMinDistance = 200.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3SpawnMaxDistance = 460.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="0"))
	float JumpscareNight3SpawnCollisionRadius = 90.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Jumpscare|Night3", meta=(ClampMin="1"))
	int32 JumpscareNight3SpawnMaxAttempts = 16;

	// NIGHT 1 - STALKER ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1")
	bool bEnableStalkerNight1 = false;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1")
	TSubclassOf<AStalkerEnemy> StalkerEnemyClass;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1")
	int32 StalkerNight1StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1")
	int32 StalkerNight1StartMinute = 0;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1", meta=(ClampMin="0.1"))
	float StalkerNight1WarningDurationSeconds = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1", meta=(ClampMin="0"))
	float StalkerNight1FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1", meta=(ClampMin="0"))
	float StalkerNight1FirstSpawnDelayMaxMinutes = 40.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1", meta=(ClampMin="0"))
	float StalkerNight1SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night1", meta=(ClampMin="0"))
	float StalkerNight1SpawnIntervalMaxMinutes = 180.0f;

	// NIGHT 2 - STALKER ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2")
	bool bEnableStalkerNight2 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2")
	TSubclassOf<AStalkerEnemy> StalkerEnemyNight2Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2")
	int32 StalkerNight2StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2")
	int32 StalkerNight2StartMinute = 0;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2", meta=(ClampMin="0.1"))
	float StalkerNight2WarningDurationSeconds = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2", meta=(ClampMin="0"))
	float StalkerNight2FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2", meta=(ClampMin="0"))
	float StalkerNight2FirstSpawnDelayMaxMinutes = 40.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2", meta=(ClampMin="0"))
	float StalkerNight2SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night2", meta=(ClampMin="0"))
	float StalkerNight2SpawnIntervalMaxMinutes = 180.0f;

	// NIGHT 3 - STALKER ENEMY
	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3")
	bool bEnableStalkerNight3 = true;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3")
	TSubclassOf<AStalkerEnemy> StalkerEnemyNight3Class;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3")
	int32 StalkerNight3StartHour24 = 2;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3")
	int32 StalkerNight3StartMinute = 0;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3", meta=(ClampMin="0.1"))
	float StalkerNight3WarningDurationSeconds = 15.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3", meta=(ClampMin="0"))
	float StalkerNight3FirstSpawnDelayMinMinutes = 20.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3", meta=(ClampMin="0"))
	float StalkerNight3FirstSpawnDelayMaxMinutes = 40.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3", meta=(ClampMin="0"))
	float StalkerNight3SpawnIntervalMinMinutes = 120.0f;

	UPROPERTY(EditAnywhere, Category="Enemies|Stalker|Night3", meta=(ClampMin="0"))
	float StalkerNight3SpawnIntervalMaxMinutes = 180.0f;

	// Jumpscare UI classes
	UPROPERTY(EditDefaultsOnly, Category="UI|Jumpscare")
	TSubclassOf<UJumpscareWidget> JumpscareWidgetClass;

	UPROPERTY(EditAnywhere, Category="UI|Jumpscare", meta=(ClampMin="0.0"))
	float JumpscareWidgetDefaultDisplaySeconds = 1.0f;

	UPROPERTY()
	UJumpscareWidget* JumpscareWidgetInstance = nullptr;

	FTimerHandle JumpscareWidgetTimerHandle;
	void HideJumpscare();

	// Game Over
	UPROPERTY(EditAnywhere, Category="GameOver")
	TSubclassOf<class UGameOverWidget> GameOverWidgetClass;

	UPROPERTY()
	UGameOverWidget* GameOverWidgetInstance;

	UPROPERTY(EditAnywhere, Category="GameOver")
	float GameOverDelaySeconds = 180.0f;

	FTimerHandle GameOverTimerHandle;

	bool bIsGameOver = false;
	EGameOverReason PendingGameOverReason = EGameOverReason::Generic;
	FText PendingGameOverTitle;
	FText PendingGameOverMessage;

	void BuildGameOverDisplayTexts(EGameOverReason Reason, FText& OutTitle, FText& OutMessage) const;
	void TriggerGameOverWithText(const FText& Title, const FText& Message, EGameOverReason Reason = EGameOverReason::Generic);

	UFUNCTION()
	void EndGameAndShowGameOver();
};
