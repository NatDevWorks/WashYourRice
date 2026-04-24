#include "RadarEnemy.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "BryceCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "poc/Audio/PocAudioUtils.h"
#include "TimerManager.h"

namespace
{
	constexpr float RadarGroundedZ = 0.0f;
}

ARadarEnemy::ARadarEnemy()
{
	PrimaryActorTick.bCanEverTick = false;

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

void ARadarEnemy::BeginPlay()
{
	Super::BeginPlay();

	FVector SpawnLocation = GetActorLocation();
	if (!FMath::IsNearlyEqual(SpawnLocation.Z, RadarGroundedZ))
	{
		SpawnLocation.Z = RadarGroundedZ;
		SetActorLocation(SpawnLocation, false);
	}

	PlaySpawnAudio();

	if (bFacePlayerOnSpawn)
	{
		FacePlayerNow();
	}

	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &ARadarEnemy::OnInteractBoxOverlapBegin);
	}
}

void ARadarEnemy::PlaySpawnAudio()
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
			&ARadarEnemy::StopSpawnAudio,
			SpawnSoundStopAfterSeconds,
			false
		);
	}
}

void ARadarEnemy::StopSpawnAudio()
{
	if (SpawnAudioComponent)
	{
		SpawnAudioComponent->Stop();
		SpawnAudioComponent->DestroyComponent();
		SpawnAudioComponent = nullptr;
	}
}

void ARadarEnemy::FacePlayerNow()
{
	ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!PlayerChar) return;

	FVector ToPlayer = PlayerChar->GetActorLocation() - GetActorLocation();

	if (bOnlyYaw)
	{
		ToPlayer.Z = 0.0f; // stay upright
	}

	if (ToPlayer.IsNearlyZero())
	{
		return;
	}

	FRotator LookRot = ToPlayer.Rotation();
	LookRot.Yaw += FacingYawOffsetDegrees;

	SetActorRotation(LookRot);
}

void ARadarEnemy::OnInteractBoxOverlapBegin(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor) return;

	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(OtherActor))
	{
		Bryce->ShowDialogue(FText::FromString(TEXT("GO AWAY!")), 3.f, FLinearColor::Red);
	}
}

void ARadarEnemy::ClearByFlashlight()
{
	Destroy();
}
