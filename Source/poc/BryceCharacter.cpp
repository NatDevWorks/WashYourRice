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
#include "GameFramework/SpringArmComponent.h"
#include "CrosshairWidget.h"
#include "Blueprint/UserWidget.h"
#include "InteractableZone.h"
#include "RadarEnemy.h"
#include "RadarWidget.h"
#include "InventoryComponent.h"
#include "ItemPickup.h"
#include "InventoryAppWidget.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputCoreTypes.h"
#include "SanityComponent.h"
#include "SanityWidget.h"
#include "HallucinationWidget.h"
#include "EngineUtils.h"
#include "Components/SpotLightComponent.h"
#include "TimerManager.h"

#ifndef SCREEN
#define SCREEN(MSG,COL) if(GEngine){ GEngine->AddOnScreenDebugMessage(-1,1.25f,COL,TEXT(MSG)); }
#endif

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

    // flashlight (equipment)
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    if (Camera)
    {
        Flashlight->SetupAttachment(Camera);
    }
    else
    {
        Flashlight->SetupAttachment(SpringArm);
    }
    Flashlight->Intensity = 8000.f;
    Flashlight->AttenuationRadius = 800.f;
    Flashlight->InnerConeAngle = 10.f;
    Flashlight->OuterConeAngle = 18.f;
    Flashlight->bUseInverseSquaredFalloff = false;
    Flashlight->CastShadows = false;
    Flashlight->SetVisibility(false);
    Flashlight->SetHiddenInGame(true);

    bUseControllerRotationYaw   = true;
    bUseControllerRotationPitch = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

    AutoPossessPlayer = EAutoReceiveInput::Player0;    // for testing

    Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));

    SanityComponent = CreateDefaultSubobject<USanityComponent>(TEXT("SanityComponent"));
    SanityComponent->MaxSanity = 100.f;
    SanityComponent->CurrentSanity = 100.f;
    SanityComponent->BaseHallucinationInterval = 8.0f;

    FlashlightDisplayName = FText::FromString(TEXT("Flashlight"));

}

void ABryceCharacter::BeginPlay()
{
    Super::BeginPlay();

    BaseYawDeg = 0.f;
    CurrentBasePitch = IdlePitch;

    if (AController* C = GetController())
        C->SetControlRotation(FRotator(IdlePitch, BaseYawDeg, 0.f));

    APlayerController* PC = Cast<APlayerController>(GetController());
    if (PC)
    {
        PC->bShowMouseCursor = false;                // keep visible for click move
        PC->SetInputMode(FInputModeGameOnly());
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
                SanityWidgetInstance->AddToViewport(50);

                if (SanityComponent)
                {
                    SanityWidgetInstance->BindToSanityComponent(SanityComponent);
                }
            }

        }
    }
    
    if (bStartWithFlashlight)
    {
        GiveFlashlight(false);
    }
    SetFlashlightOn(false);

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
    if (bOpen)
    {
        ComputerUI.Open();
        ComputerUI.IncrementCounter();
    }
    else
    {
        ComputerUI.Close();
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(SanityBarTemporaryShowTimerHandle);
        }
    }

    if (SanityWidgetInstance)
    {
        SanityWidgetInstance->SetVisibility(
            bOpen ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible
        );
    }

    RefreshCrosshairVisibility();
}


void ABryceCharacter::RefreshCrosshairVisibility()
{
    const bool bAnyUIBlocking =
        bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen;

    const bool bShouldShow = !bAnyUIBlocking && ComputerUI.IsCrosshairVisible();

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

{
    FInputKeyBinding& FlashBinding =
        IC->BindKey(EKeys::F, IE_Pressed, this, &ABryceCharacter::ToggleFlashlight);
    FlashBinding.bExecuteWhenPaused = true;
}

    IC->BindAxis("TurnCamera", this, &ABryceCharacter::OnTurn);
    IC->BindAxis("LookUp",     this, &ABryceCharacter::OnLookUp);

    IC->BindKey(EKeys::N, IE_Pressed, this, &ABryceCharacter::DevMode);

    IC->BindKey(EKeys::K, IE_Pressed, this, &ABryceCharacter::TestSanityDamage);
    IC->BindKey(EKeys::L, IE_Pressed, this, &ABryceCharacter::TestSanityHeal);

    IC->BindKey(EKeys::O, IE_Pressed, this, &ABryceCharacter::TestStartDrain);
    IC->BindKey(EKeys::P, IE_Pressed, this, &ABryceCharacter::TestStopDrain);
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
    return (-WorldTowardFace).Rotation().Yaw;
}

bool ABryceCharacter::GetZoneDockFromPlayerSide(const AInteractableZone* Zone, FVector& OutPos, float& OutYaw) const
{
    if (!Zone) return false;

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

    ARadarEnemy* Radar = nullptr;
    if (Hit.GetActor())
    {
        Radar = Cast<ARadarEnemy>(Hit.GetActor());
        if (!Radar && Hit.GetComponent())
        {
            Radar = Cast<ARadarEnemy>(Hit.GetComponent()->GetOwner());
        }
    }

    if (!Radar)
    {
        AItemPickup* Pickup = nullptr;
        if (Hit.GetActor())
        {
            Pickup = Cast<AItemPickup>(Hit.GetActor());
            if (!Pickup && Hit.GetComponent())
            {
                Pickup = Cast<AItemPickup>(Hit.GetComponent()->GetOwner());
            }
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

        if (AInteractableZone* Zone = Cast<AInteractableZone>(Hit.GetActor()))
        {
            TArray<AActor*> Ignore2 = Ignore;
            Ignore2.Add(Zone);

            FHitResult Hit2;
            if (TraceCenter(Hit2, Ignore2))
            {
                if (Hit2.GetActor())
                {
                    Radar = Cast<ARadarEnemy>(Hit2.GetActor());
                    if (!Radar && Hit2.GetComponent())
                    {
                        Radar = Cast<ARadarEnemy>(Hit2.GetComponent()->GetOwner());
                    }
                }
            }

            if (!Radar)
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
                return;
            }
        }
        else
        {
            return;
        }
    }

    {
        FVector DockPos;
        float   DockYaw = GetControlRotation().Yaw;

        if (!GetDockFromBox(Radar->InteractBox, DockPos, DockYaw))
        {
            DockPos = Radar->GetActorLocation();
            DockPos.Z = GetActorLocation().Z;

            FVector ToR = Radar->GetActorLocation() - GetActorLocation();
            ToR.Z = 0.f;
            DockYaw = ToR.IsNearlyZero() ? GetControlRotation().Yaw : ToR.Rotation().Yaw;
        }

        PendingRadarEnemy = Radar;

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
}


void ABryceCharacter::InteractPressed()
{
    SCREEN("Interact pressed", FColor::Yellow);

  
    if (bIsInventoryOpen)
        return;
    
    if (UWorld* World = GetWorld())
    {
        // sphere around player
        const float PickupRadius = 120.f;         
        const FVector Center    = GetActorLocation();

     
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
                    if (Inventory)
                    {
                        Inventory->RegisterDisplayName(Pickup->ItemId, Pickup->DisplayName);
                        if (Inventory->Add(Pickup->ItemId, 1))
                        {
                            SCREEN("Picked up item", FColor::Cyan);
                            Pickup->Destroy();
                            return;                 
                        }
                        else
                        {
                            SCREEN("Inventory full", FColor::Red);
                            return;                    
                        }
                    }
                }
            }
        }
        else
        {
            SCREEN("No pickups in radius", FColor::Silver);
        }
    }
    
    if (bIsRadarOpen) return;

    FHitResult Hit;
    if (!TraceCenter(Hit, {})) return;

    ARadarEnemy* Radar = nullptr;
    if (Hit.GetActor())
    {
        Radar = Cast<ARadarEnemy>(Hit.GetActor());
        if (!Radar && Hit.GetComponent())
        {
            Radar = Cast<ARadarEnemy>(Hit.GetComponent()->GetOwner());
        }
    }
    if (!Radar) return;

    FVector DockPos;
    float   DockYaw = GetControlRotation().Yaw;

    if (!GetDockFromBox(Radar->InteractBox, DockPos, DockYaw))
    {
        DockPos = Radar->GetActorLocation();
        DockPos.Z = GetActorLocation().Z;

        FVector ToR = Radar->GetActorLocation() - GetActorLocation();
        ToR.Z = 0.f;
        DockYaw = ToR.IsNearlyZero() ? GetControlRotation().Yaw : ToR.Rotation().Yaw;
    }

    {
        FVector Flat = DockPos - GetActorLocation(); Flat.Z = 0.f;
        if (Flat.Size() <= AcceptanceRadius)
        {
            if (APlayerController* PC = Cast<APlayerController>(GetController()))
            {
                OpenRadarUI(PC);
            }
            return;
        }
    }

    PendingRadarEnemy = Radar;

    ApproachDirWorld = FRotationMatrix(FRotator(0.f, DockYaw, 0.f)).GetUnitAxis(EAxis::X);
    ArrivalYawDeg    = DockYaw;

    FVector ToDest = DockPos - GetActorLocation(); ToDest.Z = 0.f;
    TravelYawDeg   = ToDest.IsNearlyZero() ? GetControlRotation().Yaw : ToDest.Rotation().Yaw;

    MoveTarget         = DockPos;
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

void ABryceCharacter::OpenRadarUI(APlayerController* PC)
{
    if (!PC || bIsRadarOpen || !RadarWidgetClass) return;

    RadarWidgetInstance = CreateWidget<URadarWidget>(PC, RadarWidgetClass);
    if (!RadarWidgetInstance) return;

    RadarWidgetInstance->OnClosed.AddDynamic(this, &ABryceCharacter::HandleRadarClosed);
    RadarWidgetInstance->AddToViewport(10);

    bIsRadarOpen = true;
    RefreshCrosshairVisibility();

    PC->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(RadarWidgetInstance->TakeWidget());
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
}

void ABryceCharacter::CloseRadarUI(APlayerController* PC)
{
    if (RadarWidgetInstance)
    {
        RadarWidgetInstance->RemoveFromParent();
        RadarWidgetInstance = nullptr;
    }
    bIsRadarOpen = false;
    RefreshCrosshairVisibility();

    if (PC)
    {
        PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen);
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void ABryceCharacter::HandleRadarClosed()
{
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        CloseRadarUI(PC);
    }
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

        PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen);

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
}

bool ABryceCharacter::GiveItem(FName Id, int32 Count, const FText& DisplayName)
{
    if (!Inventory || Id.IsNone() || Count <= 0)
        return false;

    Inventory->RegisterDisplayName(Id, DisplayName);
    return Inventory->Add(Id, Count);
}

void ABryceCharacter::GiveFlashlight(bool bAutoEquip)
{
    if (FlashlightDisplayName.IsEmpty())
    {
        FlashlightDisplayName = FText::FromString(TEXT("Flashlight"));
    }

    const bool bAdded = GiveItem(FlashlightItemId, 1, FlashlightDisplayName);
    
    if (bAdded && bAutoEquip)
    {
        SetFlashlightOn(true);
    }
}

bool ABryceCharacter::HasFlashlight() const
{
    return (Inventory && Inventory->Has(FlashlightItemId, 1));
}

void ABryceCharacter::ToggleFlashlight()
{
    if (!HasFlashlight())
    {
        SCREEN("Flashlight not in inventory", FColor::Red);
        return;
    }

    SetFlashlightOn(!bFlashlightOn);
}

void ABryceCharacter::SetFlashlightOn(bool bOn)
{
    bFlashlightOn = bOn;

    if (Flashlight)
    {
        Flashlight->SetHiddenInGame(!bFlashlightOn);
        Flashlight->SetVisibility(bFlashlightOn, true);
    }

    if (!bFlashlightOn)
    {
        RadarEnemyExposureSeconds.Empty();
    }
}

void ABryceCharacter::UpdateFlashlightEnemyCheck(float DeltaSeconds)
{
    if (!bFlashlightOn || !Flashlight || !GetWorld())
    {
        RadarEnemyExposureSeconds.Empty();
        return;
    }

    const FVector Start   = Flashlight->GetComponentLocation();
    const FVector Forward = Flashlight->GetForwardVector().GetSafeNormal();
    
    const float MaxDist      = Flashlight->AttenuationRadius;
    const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(Flashlight->OuterConeAngle));
    
    TSet<TWeakObjectPtr<ARadarEnemy>> LitThisFrame;

    for (TActorIterator<ARadarEnemy> It(GetWorld()); It; ++It)
    {
        ARadarEnemy* Enemy = *It;
        if (!IsValid(Enemy)) continue;
        if (!Enemy->bCanBeClearedByFlashlight) continue;

        const FVector EnemyPos = Enemy->GetActorLocation();
        FVector ToEnemy = EnemyPos - Start;

        const float Dist = ToEnemy.Size();
        if (Dist <= KINDA_SMALL_NUMBER || Dist > MaxDist) continue;

        const FVector ToDir = ToEnemy / Dist;
        
        const float Dot = FVector::DotProduct(Forward, ToDir);
        if (Dot < CosHalfAngle) continue;
        
        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(FlashlightLOS), true, this);
        Params.AddIgnoredActor(this);

        const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, EnemyPos, ECC_Visibility, Params);
        if (bHit && Hit.GetActor() && Hit.GetActor() != Enemy)
        {
            continue;
        }

        TWeakObjectPtr<ARadarEnemy> Key(Enemy);
        LitThisFrame.Add(Key);

        float& Accum = RadarEnemyExposureSeconds.FindOrAdd(Key);
        Accum += DeltaSeconds;

        const float Required = (Enemy->FlashlightClearTimeSeconds > 0.f)
            ? Enemy->FlashlightClearTimeSeconds
            : FlashlightClearEnemySeconds;

        if (Accum >= Required)
        {
            Enemy->ClearByFlashlight();
            RadarEnemyExposureSeconds.Remove(Key);
        }
    }
    
    for (auto MapIt = RadarEnemyExposureSeconds.CreateIterator(); MapIt; ++MapIt)
    {
        if (!MapIt.Key().IsValid() || !LitThisFrame.Contains(MapIt.Key()))
        {
            MapIt.RemoveCurrent();
        }
    }
}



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
        UpdateFlashlightEnemyCheck(DT);
        return;
    }
    
    Super::Tick(DT);

    if (APlayerController* PC0 = Cast<APlayerController>(GetController()))
    {
        const bool WantCursor = bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen;
        if (PC0->bShowMouseCursor != WantCursor)
            PC0->bShowMouseCursor = WantCursor;
    }

    RefreshCrosshairVisibility();

    if (ComputerUI.IsOpen() && SanityComponent && SanityComponent->GetSanityFraction() < SanityForceCloseComputerThreshold)
    {
        OnRequestForceCloseComputer.Broadcast();
    }

    UpdateRotations(DT);

    UpdateFlashlightEnemyCheck(DT);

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
                    PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen);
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
                PC->bShowMouseCursor = (bIsPhoneOpen || ComputerUI.IsOpen() || bIsRadarOpen || bIsInventoryOpen);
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
    TargetLookYaw = FMath::Clamp(TargetLookYaw + AxisValue * LookSensitivityYaw,
                                 -MaxLookYawOffsetDeg, +MaxLookYawOffsetDeg);
}

void ABryceCharacter::OnLookUp(float AxisValue)
{
    if (FMath::IsNearlyZero(AxisValue)) return;
    TargetLookPitch = FMath::Clamp(
        TargetLookPitch + (-AxisValue) * LookSensitivityPitch,
        -MaxLookPitchDownDeg, +MaxLookPitchUpDeg
    );
}

void ABryceCharacter::ToggleInventory()
{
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
    if (!bIsPhoneOpen && bIsInventoryOpen)
    {
        return;
    }

    APlayerCharacter::TogglePhone();
    
    RefreshCrosshairVisibility();
}

void ABryceCharacter::DevMode()
{
    bDevModeEnabled = !bDevModeEnabled;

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
            bPrevCursorVisible  = PC->bShowMouseCursor;
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeGameOnly());
            PC->SetIgnoreLookInput(false);
            PC->SetIgnoreMoveInput(false);
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeGameOnly());
        }
        
        if (CrosshairInstance)
        {
            CrosshairInstance->SetCrosshairVisible(false);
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
            PC->bShowMouseCursor = bPrevCursorVisible;
            PC->SetInputMode(FInputModeGameOnly());
        }
        
        RefreshCrosshairVisibility();

        UE_LOG(LogTemp, Log, TEXT("[DevMode] DISABLED"));
    }
}

void ABryceCharacter::TestSanityDamage()
{
    if (SanityComponent)
    {
        SanityComponent->ApplySanityDelta(-10.f);
        UE_LOG(LogTemp, Log, TEXT("Sanity Damage: %.1f (New: %.1f/%.1f)"), 
               10.f, SanityComponent->CurrentSanity, SanityComponent->MaxSanity);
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
    if (SanityComponent)
    {
        SanityComponent->SetPersistentDrainActive(true, 5.0f);
        UE_LOG(LogTemp, Log, TEXT("Started sanity drain (5/sec)"));
    }
}

void ABryceCharacter::TestStopDrain()
{
    if (SanityComponent)
    {
        SanityComponent->SetPersistentDrainActive(false);
        UE_LOG(LogTemp, Log, TEXT("Stopped sanity drain"));
    }
}

void ABryceCharacter::OnPuzzleAnswerValidated(bool bCorrect)
{
    if (SanityComponent)
    {
        const float Delta = bCorrect ? 5.f : -10.f;
        SanityComponent->ApplySanityDelta(Delta);
    }

    if (SanityWidgetInstance && GetWorld())
    {
        const bool bWasHidden = (SanityWidgetInstance->GetVisibility() == ESlateVisibility::Hidden);
        SanityWidgetInstance->SetVisibility(ESlateVisibility::HitTestInvisible);
        if (bWasHidden)
        {
            SanityWidgetInstance->PlayRevealEffect();
        }
        GetWorld()->GetTimerManager().ClearTimer(SanityBarTemporaryShowTimerHandle);
        GetWorld()->GetTimerManager().SetTimer(
            SanityBarTemporaryShowTimerHandle,
            this,
            &ABryceCharacter::HideSanityBarAfterPuzzleFeedback,
            SanityBarDisplayDurationAfterPuzzle,
            false);
    }
}

void ABryceCharacter::HideSanityBarAfterPuzzleFeedback()
{
    if (ComputerUI.IsOpen() && SanityWidgetInstance)
    {
        SanityWidgetInstance->SetVisibility(ESlateVisibility::Hidden);
    }
}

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