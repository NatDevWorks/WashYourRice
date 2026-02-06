#pragma once

#include "CoreMinimal.h"
#include "PlayerCharacter.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "ComputerInterfaceController.h"
#include "BryceCharacter.generated.h"

class USpringArmComponent;
class AInteractableZone;
class UCrosshairWidget;
class ARadarEnemy;
class URadarWidget;
class UBoxComponent;
class UInventoryComponent;
class AItemPickup;
class UInventoryAppWidget;
class USanityComponent;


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
    UFUNCTION(BlueprintCallable, Category="Dev")
    void DevMode();

    // Sanity testing functions
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestSanityDamage();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestSanityHeal();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestStartDrain();
    
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void TestStopDrain();

    /** Called when the player submits a puzzle answer in the computer UI. Applies sanity delta and briefly shows the sanity bar. */
    UFUNCTION(BlueprintCallable, Category="Sanity")
    void OnPuzzleAnswerValidated(bool bCorrect);

    /** Broadcast when sanity is below threshold while computer is open; listener should force-close the computer UI. */
    DECLARE_MULTICAST_DELEGATE(FOnRequestForceCloseComputer);
    FOnRequestForceCloseComputer OnRequestForceCloseComputer;

    // Invulnerability while in dev mode
    /*
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
                             AController* EventInstigator, AActor* DamageCauser) override;
    */
    bool bIsInvulnerable = false;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    bool GetZoneDockFromPlayerSide(const class AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    USpringArmComponent* SpringArm = nullptr;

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
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float BasePitchInterpSpeed = 8.f;

    float BaseYawDeg = 0.f;
    float CurrentBasePitch = 0.f;

    UPROPERTY(EditAnywhere, Category="Move|Tuning") float RunSpeed         = 600.f;
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float AcceptanceRadius = 60.f;
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float ZoneOverlapDepth = 6.f;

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

    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookYawOffsetDeg   = 35.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookPitchUpDeg     = 20.f;
    UPROPERTY(EditAnywhere, Category="Camera|FreeLook") float MaxLookPitchDownDeg   = 15.f;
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

    // inventory
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
    UInventoryComponent* Inventory = nullptr;
    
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

    /** Seconds to show the sanity bar after puzzle submit before hiding it again (while computer is open). */
    UPROPERTY(EditAnywhere, Category="Sanity|Computer")
    float SanityBarDisplayDurationAfterPuzzle = 3.f;

    /** When sanity fraction is below this (and computer is open), the computer UI is force-closed. */
    UPROPERTY(EditAnywhere, Category="Sanity|Computer", meta=(ClampMin="0", ClampMax="1"))
    float SanityForceCloseComputerThreshold = 0.15f;

    FTimerHandle SanityBarTemporaryShowTimerHandle;
    void HideSanityBarAfterPuzzleFeedback();

    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<class UHallucinationWidget> HallucinationWidgetClass;

    // Developer mode
    UPROPERTY(EditAnywhere, Category="DevMode")
    float DevFlySpeed = 3000.f;   // high-speed fly while in dev mode
    bool bDevModeEnabled = false;

    EMovementMode PrevMoveMode;
    TEnumAsByte<ECollisionEnabled::Type> PrevCollision;
    bool bPrevCursorVisible = false;

    FVector SavedLocation;
    FRotator SavedRotation;
};
