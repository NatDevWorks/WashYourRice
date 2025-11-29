#include "BryceCharacter.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "CrosshairWidget.h"
#include "Blueprint/UserWidget.h"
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
    CurrentBasePitch = IdlePitch;

    if (AController* C = GetController())
        C->SetControlRotation(FRotator(IdlePitch, BaseYawDeg, 0.f));

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = false;                // keep visible for click move
        PC->SetInputMode(FInputModeGameOnly());
    }

    // crosshair
    if (CrosshairClass)
    {
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            CrosshairInstance = CreateWidget<UCrosshairWidget>(PC, CrosshairClass);
            if (CrosshairInstance)
            {
                CrosshairInstance->AddToViewport(100); // below other UI
                CrosshairInstance->SetCrosshairVisible(true);
            }
        }
    }
}

void ABryceCharacter::RefreshCrosshairVisibility()
{
    const bool bUIBlockingAim = bIsPhoneOpen /* or ComputerWidgetOpen */ ;
    if (CrosshairInstance)
        CrosshairInstance->SetCrosshairVisible(!bUIBlockingAim);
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

    IC->BindAxis("TurnCamera", this, &ABryceCharacter::OnTurn);
    IC->BindAxis("LookUp",     this, &ABryceCharacter::OnLookUp);

    /*
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    */

    /* Binds the developer mode toggle key. Pressing the key
   switches between normal gameplay controls and free-fly
   noclip controls. */
    IC->BindKey(
        EKeys::N,
        IE_Pressed,
        this,
        &ABryceCharacter::DevMode
    );
}

void ABryceCharacter::KeyW(bool P){ if (bMoving || bRequireKeyRepress) return; bW=P; }
void ABryceCharacter::KeyA(bool P){ if (bMoving || bRequireKeyRepress) return; bA=P; }
void ABryceCharacter::KeyS(bool P){ if (bMoving || bRequireKeyRepress) return; bS=P; }
void ABryceCharacter::KeyD(bool P){ if (bMoving || bRequireKeyRepress) return; bD=P; }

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
    return WorldTowardFace.Rotation().Yaw;
}

void ABryceCharacter::ClickInteract()
{
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }

    TArray<AActor*> Ignore;
    if (AInteractableZone* CurrentZone = GetOverlappedZone())
    {
        Ignore.Add(CurrentZone);
    }

    FHitResult Hit;
    if (!TraceCenter(Hit, Ignore)) return;

    AInteractableZone* ClickedZone = Cast<AInteractableZone>(Hit.GetActor());
    if (!ClickedZone) return;

    FVector Dest = ClickedZone->GetActorLocation();
    Dest.Z = GetActorLocation().Z;

    ActiveMoveZone    = ClickedZone;
    ApproachDirWorld  = ActiveMoveZone->GetActorLocation() - GetActorLocation(); // ZONE -> PLAYER

    FVector ToDest = Dest - GetActorLocation(); ToDest.Z = 0.f;
    TravelYawDeg   = ToDest.IsNearlyZero() ? GetControlRotation().Yaw : ToDest.Rotation().Yaw;
    ArrivalYawDeg  = ComputeFaceYawFromApproach(ActiveMoveZone, ApproachDirWorld);

    MoveTarget         = Dest;
    bMoving            = true;
    bRequireKeyRepress = true;
    bW=bA=bS=bD=false;
}

void ABryceCharacter::CancelMove()
{
    bMoving = false;
}

void ABryceCharacter::UpdateRotations(float DT)
{
    AController* C = GetController();
    if (!C) return;

    LookYawOffset   = TargetLookYaw;
    LookPitchOffset = TargetLookPitch;

    float TargetBase = bMoving ? RunningPitch : IdlePitch;
    CurrentBasePitch = FMath::FInterpTo(CurrentBasePitch, TargetBase, DT, BasePitchInterpSpeed);

    const FRotator Current = C->GetControlRotation();
    float DesiredYaw = Current.Yaw;
    const float TargetPitch = CurrentBasePitch + LookPitchOffset;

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

    FRotator Target(TargetPitch, DesiredYaw, 0.f);
    FRotator NewRot = FMath::RInterpTo(Current, Target, DT, YawInterpSpeed);
    NewRot.Pitch    = FMath::FInterpTo(Current.Pitch, TargetPitch, DT, PitchInterpSpeed);
    C->SetControlRotation(NewRot);
}

void ABryceCharacter::Tick(float DT)
{
    /* Handles free-fly noclip movement when developer mode is
       enabled. Uses the camera's forward and right vectors for
       movement and allows vertical movement with space and
       left control. Normal gameplay movement and rotation
       logic are skipped while developer mode is active. */
    if (bDevModeEnabled)
    {
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            /* Free look camera */
            float MouseX = PC->GetInputAnalogKeyState(EKeys::MouseX);
            float MouseY = PC->GetInputAnalogKeyState(EKeys::MouseY);

            if (!FMath::IsNearlyZero(MouseX))
                AddControllerYawInput(MouseX * 2.0f);  

            if (!FMath::IsNearlyZero(MouseY))
                AddControllerPitchInput(-MouseY * 2.0f);

            /* Free move */
            FVector MoveDir = FVector::ZeroVector;

            const FRotator CamRot = PC->PlayerCameraManager->GetCameraRotation();
            const FVector Forward = CamRot.Vector();
            const FVector Right   = FRotationMatrix(CamRot).GetScaledAxis(EAxis::Y);

            if (PC->IsInputKeyDown(EKeys::W)) MoveDir += Forward;
            if (PC->IsInputKeyDown(EKeys::S)) MoveDir -= Forward;
            if (PC->IsInputKeyDown(EKeys::A)) MoveDir -= Right;
            if (PC->IsInputKeyDown(EKeys::D)) MoveDir += Right;
            if (PC->IsInputKeyDown(EKeys::SpaceBar)) MoveDir.Z += 1.f;
            if (PC->IsInputKeyDown(EKeys::LeftControl)) MoveDir.Z -= 1.f;

            if (!MoveDir.IsNearlyZero())
            {
                MoveDir.Normalize();
                AddMovementInput(MoveDir, 1.f);
            } else {
                  // Stops gliding
                  GetCharacterMovement()->Velocity = FVector::ZeroVector;
             }
        }

        return; 
    }

    Super::Tick(DT);

    if (APlayerController* PC0 = Cast<APlayerController>(GetController()))
    {
        const bool WantCursor = bIsPhoneOpen;
        if (PC0->bShowMouseCursor != WantCursor)
            PC0->bShowMouseCursor = WantCursor;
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
                    PC->bShowMouseCursor = false;
                    PC->SetInputMode(FInputModeGameOnly());
                }

                return;
            }
        }

        if (Flat.Size() <= AcceptanceRadius)
        {
            bMoving = false;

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
                PC->bShowMouseCursor = false;
                PC->SetInputMode(FInputModeGameOnly());
            }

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

void ABryceCharacter::OnTurn(float AxisValue)
{
    if (!FMath::IsNearlyZero(AxisValue)) {
        UE_LOG(LogTemp, Warning, TEXT("Mouse X: %f"), AxisValue);
    }
    if (FMath::IsNearlyZero(AxisValue)) return;
    TargetLookYaw = FMath::Clamp(TargetLookYaw + AxisValue * LookSensitivityYaw,
                                 -MaxLookYawOffsetDeg, +MaxLookYawOffsetDeg);
}

void ABryceCharacter::OnLookUp(float AxisValue)
{
    if (!FMath::IsNearlyZero(AxisValue)) {
        UE_LOG(LogTemp, Warning, TEXT("Mouse Y: %f"), AxisValue);
    }
    
    if (FMath::IsNearlyZero(AxisValue)) return;
    TargetLookPitch = FMath::Clamp(
        TargetLookPitch + (-AxisValue) * LookSensitivityPitch,
        -MaxLookPitchDownDeg, +MaxLookPitchUpDeg
    );
}

/* Toggles developer noclip mode. When enabled, normal game
   controls are suspended and the character enters free-fly
   movement. Collision is disabled, movement mode switches to
   flying, and the mouse cursor is hidden. When disabled,
   restores all previous collision settings, movement mode,
   and cursor state. */
void ABryceCharacter::DevMode(){
    bDevModeEnabled = !bDevModeEnabled;

    if (bDevModeEnabled) {
        // Save Postion
        SavedLocation = GetActorLocation();
        // Save Rotation
        SavedRotation = GetControlRotation(); 
        
        PrevMoveMode = GetCharacterMovement()->MovementMode;
        PrevCollision = GetCapsuleComponent()->GetCollisionEnabled();

        GetCapsuleComponent()->SetCollisionEnabled(
            ECollisionEnabled::NoCollision);
        GetCharacterMovement()->SetMovementMode(
            MOVE_Flying);

        if (APlayerController* PC =
            Cast<APlayerController>(GetController())) {
            bPrevCursorVisible = PC->bShowMouseCursor;
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeGameOnly());
            PC->SetIgnoreLookInput(false);   
            PC->SetIgnoreMoveInput(false); 
        }
        bMoving = false;
        bW = bA = bS = bD = false;
        /* Collision is off */
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        
        UE_LOG(LogTemp, Error,
            TEXT("[DevMode] ENABLED: noclip active"));
    } else {
        /* Zero out velocit */ 
        GetCharacterMovement()->Velocity = FVector::ZeroVector;
        // Restore Position
        SetActorLocation(SavedLocation);      
        if (AController* C = GetController())
        {
            // Restore Position
            C->SetControlRotation(SavedRotation);   
        
            GetCapsuleComponent()->SetCollisionEnabled(
                PrevCollision);
            GetCharacterMovement()->SetMovementMode(
                PrevMoveMode);

            if (APlayerController* PC =
                Cast<APlayerController>(GetController())) {
                PC->bShowMouseCursor = bPrevCursorVisible;
                PC->SetInputMode(FInputModeGameOnly());
                }

            /* Collision is on */
            GetCapsuleComponent()->SetCollisionEnabled(PrevCollision);
            GetCharacterMovement()->SetMovementMode(PrevMoveMode);
            GetCharacterMovement()->Velocity = FVector::ZeroVector;
            UE_LOG(LogTemp, Error,
                TEXT("[DevMode] DISABLED: normal controls restored"));
        }
    }
}

