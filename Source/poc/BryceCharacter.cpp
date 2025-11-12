#include "BryceCharacter.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

#include "InteractableZone.h"

ABryceCharacter::ABryceCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    // spring arm for camera stuff
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(GetCapsuleComponent());
    SpringArm->TargetArmLength = 0.f;                 // FP feel
    SpringArm->bUsePawnControlRotation = true;

    // got to reuse base class since we use it in PlayerCharacter already and we're inheriting
    if (Camera)
    {
        Camera->SetupAttachment(SpringArm);
        // keep bUsePawnControlRotation = true as set in APlayerCharacter 
    }

    bUseControllerRotationYaw   = true;
    bUseControllerRotationPitch = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

    AutoPossessPlayer = EAutoReceiveInput::Player0;    // for testing
}

void ABryceCharacter::BeginPlay()
{
    Super::BeginPlay();

    BaseYawDeg = 0.f;

    if (AController* C = GetController())
        C->SetControlRotation(FRotator(IdlePitch, BaseYawDeg, 0.f));

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = true;                // keep visible for click move
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void ABryceCharacter::SetupPlayerInputComponent(UInputComponent* IC)
{
    // note!!!! DO NOT CALL SUPER
    // we still want tab button for phone from the base class:
    IC->BindAction("TogglePhone", IE_Pressed, this, &APlayerCharacter::TogglePhone);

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
}

void ABryceCharacter::KeyW(bool P){ bW=P; }
void ABryceCharacter::KeyA(bool P){ bA=P; }
void ABryceCharacter::KeyS(bool P){ bS=P; }
void ABryceCharacter::KeyD(bool P){ bD=P; }

void ABryceCharacter::FaceForwardPressed()  { KeyW(true);  }
void ABryceCharacter::FaceForwardReleased() { KeyW(false); }
void ABryceCharacter::FaceLeftPressed()     { KeyA(true);  }
void ABryceCharacter::FaceLeftReleased()    { KeyA(false); }
void ABryceCharacter::FaceBackPressed()     { KeyS(true);  }
void ABryceCharacter::FaceBackReleased()    { KeyS(false); }
void ABryceCharacter::FaceRightPressed()    { KeyD(true);  }
void ABryceCharacter::FaceRightReleased()   { KeyD(false); }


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

void ABryceCharacter::ClickInteract()
{
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeGameOnly());
    }

    // ignore the zone we stand in
    TArray<AActor*> Ignore;
    if (AInteractableZone* CurrentZone = GetOverlappedZone())
    {
        Ignore.Add(CurrentZone);
    }

    FHitResult Hit;
    if (!TraceCenter(Hit, Ignore))
        return;

    auto MakeFartherIfTooClose = [&](const FVector& RawTarget) -> FVector
    {
        FVector T = RawTarget; T.Z = GetActorLocation().Z;
        FVector Flat = T - GetActorLocation(); Flat.Z = 0.f;

        if (Flat.Size() <= AcceptanceRadius)
        {
            if (APlayerController* PC2 = Cast<APlayerController>(GetController()))
            {
                int32 SX=0, SY=0; PC2->GetViewportSize(SX,SY);
                FVector O, D;
                if (PC2->DeprojectScreenPositionToWorld(float(SX)*0.5f, float(SY)*0.5f, O, D))
                {
                    FVector Pushed = GetActorLocation() + D.GetSafeNormal() * (AcceptanceRadius * 2.f);
                    Pushed.Z = GetActorLocation().Z;
                    return Pushed;
                }
            }
            FVector Pushed = GetActorLocation() + GetActorForwardVector() * (AcceptanceRadius * 2.f);
            Pushed.Z = GetActorLocation().Z;
            return Pushed;
        }
        return T;
    };

    AInteractableZone* ClickedZone = Cast<AInteractableZone>(Hit.GetActor());
    if (ClickedZone && Ignore.Contains(ClickedZone))
    {
        // re-trace ignoring it
        Ignore.Add(ClickedZone);
        if (!TraceCenter(Hit, Ignore))
            return;
        ClickedZone = Cast<AInteractableZone>(Hit.GetActor());
    }

    FVector Dest;
    if (ClickedZone)
    {
        Dest = ClickedZone->GetActorLocation();
    }
    else
    {
        Dest = Hit.ImpactPoint.IsNearlyZero() ? Hit.Location : Hit.ImpactPoint;
    }
    Dest = MakeFartherIfTooClose(Dest);
    Dest.Z = GetActorLocation().Z;

    FVector To = Dest - GetActorLocation(); To.Z = 0.f;
    TravelYawDeg = To.IsNearlyZero() ? GetControlRotation().Yaw : To.Rotation().Yaw;

    MoveTarget   = Dest;
    bMoving      = true;
}

void ABryceCharacter::CancelMove()
{
    bMoving = false;
}

void ABryceCharacter::UpdateRotations(float DT)
{
    AController* C = GetController();
    if (!C) return;

    const FRotator Current = C->GetControlRotation();
    float DesiredYaw = Current.Yaw;
    const float TargetPitch = bMoving ? RunningPitch : IdlePitch;

    if (bMoving)
    {
        DesiredYaw = TravelYawDeg; // face travel direction during move
    }
    else
    {
        float KeyYaw = BaseYawDeg;
        ComputeDesiredYawFromKeys(KeyYaw);
        DesiredYaw = KeyYaw;
    }

    FRotator Target(TargetPitch, DesiredYaw, 0.f);
    FRotator NewRot = FMath::RInterpTo(Current, Target, DT, YawInterpSpeed);
    NewRot.Pitch    = FMath::FInterpTo(Current.Pitch, TargetPitch, DT, PitchInterpSpeed);
    C->SetControlRotation(NewRot);
}

void ABryceCharacter::Tick(float DT)
{
    Super::Tick(DT);

    UpdateRotations(DT);

    if (bMoving)
    {
        FVector To = MoveTarget - GetActorLocation();
        FVector Flat = To; Flat.Z = 0.f;

        if (Flat.Size() <= AcceptanceRadius)
        {
            bMoving = false;

            // re-align forward baseline to the direction we just traveled
            BaseYawDeg = TravelYawDeg;

            if (AController* C = GetController())
            {
                FRotator Final = C->GetControlRotation();
                Final.Yaw   = BaseYawDeg;
                Final.Pitch = IdlePitch;
                C->SetControlRotation(Final);
            }
            return;
        }

        AddMovementInput(Flat.GetSafeNormal(), 1.f);
    }
}
