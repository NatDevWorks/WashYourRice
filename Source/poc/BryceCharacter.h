#pragma once

#include "CoreMinimal.h"
#include "PlayerCharacter.h"                
#include "Engine/HitResult.h"
#include "BryceCharacter.generated.h"

class USpringArmComponent;
class AInteractableZone;

UCLASS()
class POC_API ABryceCharacter : public APlayerCharacter
{
    GENERATED_BODY()

public:
    ABryceCharacter();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // IMPORTANT: don't call Super::SetupPlayerInputComponent to avoid base free-move axes
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
    
    UPROPERTY(VisibleAnywhere, Category="Camera")
    USpringArmComponent* SpringArm = nullptr;
    
    bool bW=false, bA=false, bS=false, bD=false;
    void KeyW(bool Pressed);
    void KeyA(bool Pressed);
    void KeyS(bool Pressed);
    void KeyD(bool Pressed);

    bool ComputeDesiredYawFromKeys(float& OutYawDeg) const;
    
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float YawInterpSpeed   = 6.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float PitchInterpSpeed = 6.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float IdlePitch        = 0.f;
    UPROPERTY(EditAnywhere, Category="Camera|Tuning") float RunningPitch     = -12.f;
    
    float BaseYawDeg = 0.f;
    
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float RunSpeed         = 600.f;
    UPROPERTY(EditAnywhere, Category="Move|Tuning") float AcceptanceRadius = 60.f;

    bool    bMoving       = false;
    FVector MoveTarget    = FVector::ZeroVector;
    float   TravelYawDeg  = 0.f;

    void ClickInteract();       // LMB
    void CancelMove();          // RMB
    bool TraceCenter(FHitResult& OutHit, const TArray<AActor*>& ActorsToIgnore = {}) const;
    void UpdateRotations(float DT);
    AInteractableZone* GetOverlappedZone() const;

    UFUNCTION() void FaceForwardPressed();  UFUNCTION() void FaceForwardReleased();
    UFUNCTION() void FaceLeftPressed();     UFUNCTION() void FaceLeftReleased();
    UFUNCTION() void FaceBackPressed();     UFUNCTION() void FaceBackReleased();
    UFUNCTION() void FaceRightPressed();    UFUNCTION() void FaceRightReleased();
};
