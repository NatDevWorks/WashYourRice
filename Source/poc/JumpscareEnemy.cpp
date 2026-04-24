#include "poc/JumpscareEnemy.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"

#include "poc/BryceCharacter.h"

#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "poc/Audio/PocAudioUtils.h"
#include "TimerManager.h"

namespace
{
	constexpr float JumpscareGroundedZ = 0.0f;
}

AJumpscareEnemy::AJumpscareEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(120.f, 120.f, 120.f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AJumpscareEnemy::BeginPlay()
{
	Super::BeginPlay();

	FVector SpawnLocation = GetActorLocation();
	if (!FMath::IsNearlyEqual(SpawnLocation.Z, JumpscareGroundedZ))
	{
		SpawnLocation.Z = JumpscareGroundedZ;
		SetActorLocation(SpawnLocation, false);
	}

	PlaySpawnAudio();

	if (bFacePlayerOnSpawn)
	{
		FacePlayerNow();
	}

	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AJumpscareEnemy::OnInteractBoxOverlapBegin);
	}
}

void AJumpscareEnemy::PlaySpawnAudio()
{
	if (!SpawnSound || PocAudioUtils::IsMasterVolumeMuted())
	{
		return;
	}

	SpawnAudioComponent = UGameplayStatics::SpawnSoundAtLocation(
		this,
		SpawnSound,
		GetActorLocation(),
		GetActorRotation(),
		PocAudioUtils::ScaleByMasterVolume(SpawnSoundVolumeMultiplier),
		SpawnSoundPitchMultiplier,
		0.0f,
		SpawnSoundAttenuationSettings
	);

	if (SpawnAudioComponent && SpawnSoundStopAfterSeconds > 0.f)
	{
		SpawnAudioComponent->bAutoDestroy = false;
		GetWorldTimerManager().SetTimer(
			SpawnAudioStopTimerHandle,
			this,
			&AJumpscareEnemy::StopSpawnAudio,
			SpawnSoundStopAfterSeconds,
			false
		);
	}
}

void AJumpscareEnemy::StopSpawnAudio()
{
	if (SpawnAudioComponent)
	{
		SpawnAudioComponent->Stop();
		SpawnAudioComponent->DestroyComponent();
		SpawnAudioComponent = nullptr;
	}
}

void AJumpscareEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bApproaching || bTriggered)
	{
		return;
	}

	ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!PlayerChar)
	{
		return;
	}

	if (const ABryceCharacter* Bryce = Cast<ABryceCharacter>(PlayerChar))
	{
		if (Bryce->IsGodModeEnabled())
		{
			return;
		}
	}

	ApproachElapsedSeconds += DeltaSeconds;
	if (MaxApproachDurationSeconds > 0.f && ApproachElapsedSeconds >= MaxApproachDurationSeconds)
	{
		TriggerJumpscare();
		return;
	}

	const FVector PlayerLoc = PlayerChar->GetActorLocation();
	FVector ToPlayer = PlayerLoc - GetActorLocation();

	ToPlayer.Z = 0.0f;

	const float Dist = ToPlayer.Size();

	if (Dist <= FMath::Max(0.f, TriggerDistance))
	{
		TriggerJumpscare();
		return;
	}

	if (Dist > KINDA_SMALL_NUMBER)
	{
		ToPlayer /= Dist;
	}
	const float Step = FMath::Max(0.f, ApproachSpeed) * DeltaSeconds;
	FVector NewLoc = GetActorLocation() + ToPlayer * Step;
	NewLoc.Z = JumpscareGroundedZ;

	SetActorLocation(NewLoc, false);
	if (bKeepFacingPlayerWhileApproaching)
	{
		FacePlayerNow();
	}
}

void AJumpscareEnemy::BeginApproach()
{
	if (bTriggered)
	{
		return;
	}
	// reset approach state so repeated calls behave consistently
	bApproaching = true;
	ApproachElapsedSeconds = 0.0f;
	SetActorTickEnabled(true);
}

void AJumpscareEnemy::FacePlayerNow()
{
	ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!PlayerChar) return;

	FVector ToPlayer = PlayerChar->GetActorLocation() - GetActorLocation();

	if (bOnlyYaw)
	{
		ToPlayer.Z = 0.0f;
	}

	if (ToPlayer.IsNearlyZero())
	{
		return;
	}

	FRotator LookRot = ToPlayer.Rotation();
	LookRot.Yaw += FacingYawOffsetDegrees;
	SetActorRotation(LookRot);
}

void AJumpscareEnemy::OnInteractBoxOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(OtherActor))
	{
		Bryce->ShowDialogue(FText::FromString(TEXT("...")), 1.0f, FLinearColor::Red);
	}
}

void AJumpscareEnemy::TriggerJumpscare()
{
	if (bTriggered)
	{
		return;
	}
	bTriggered = true;
	SetActorTickEnabled(false);

	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (Bryce->IsGodModeEnabled())
		{
			bTriggered = false;
			return;
		}

		const float MaxSanity = FMath::Max(0.0f, Bryce->GetMaxSanity());
		const float SanityDrain = FMath::Max(0.0f, JumpscareSanityDrainFraction) * MaxSanity;
		Bryce->ApplySanityDelta(-SanityDrain);
		Bryce->ShowJumpscare(JumpscareText, JumpscareDisplaySeconds);
	}

	Destroy();
}

void AJumpscareEnemy::ClearByFlashlight()
{
	SetActorTickEnabled(false);
	Destroy();
}
