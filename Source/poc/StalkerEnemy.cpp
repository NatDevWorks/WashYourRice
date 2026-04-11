#include "poc/StalkerEnemy.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "poc/BryceCharacter.h"

namespace
{
	constexpr float StalkerGroundedZ = 57.0f;
}

AStalkerEnemy::AStalkerEnemy()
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

void AStalkerEnemy::BeginPlay()
{
	Super::BeginPlay();

	FVector SpawnLocation = GetActorLocation();
	if (!FMath::IsNearlyEqual(SpawnLocation.Z, StalkerGroundedZ))
	{
		SpawnLocation.Z = StalkerGroundedZ;
		SetActorLocation(SpawnLocation, false);
	}

	if (bFacePlayerOnSpawn)
	{
		FacePlayerNow();
	}

	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AStalkerEnemy::OnInteractBoxOverlapBegin);
	}
}

void AStalkerEnemy::Tick(float DeltaSeconds)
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
		TriggerGameOver();
		return;
	}

	const FVector PlayerLoc = PlayerChar->GetActorLocation();
	FVector ToPlayer = PlayerLoc - GetActorLocation();
	ToPlayer.Z = 0.0f;

	const float Dist = ToPlayer.Size();
	if (Dist <= FMath::Max(0.f, TriggerDistance))
	{
		TriggerGameOver();
		return;
	}

	if (Dist > KINDA_SMALL_NUMBER)
	{
		ToPlayer /= Dist;
	}

	const float Step = FMath::Max(0.f, ApproachSpeed) * DeltaSeconds;
	FVector NewLoc = GetActorLocation() + ToPlayer * Step;
	NewLoc.Z = StalkerGroundedZ;
	SetActorLocation(NewLoc, false);

	if (bKeepFacingPlayerWhileApproaching)
	{
		FacePlayerNow();
	}
}

void AStalkerEnemy::BeginApproach()
{
	if (bTriggered)
	{
		return;
	}

	bApproaching = true;
	ApproachElapsedSeconds = 0.0f;
	SetActorTickEnabled(true);
}

void AStalkerEnemy::FacePlayerNow()
{
	ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!PlayerChar)
	{
		return;
	}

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

void AStalkerEnemy::OnInteractBoxOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (Cast<ABryceCharacter>(OtherActor))
	{
		TriggerGameOver();
	}
}

void AStalkerEnemy::TriggerGameOver()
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

		Bryce->TriggerGameOverForReason(EGameOverReason::StalkerCaught);
	}

	Destroy();
}
