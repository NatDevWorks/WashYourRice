#include "poc/JumpscareEnemy.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"

#include "poc/BryceCharacter.h"

#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

AJumpscareEnemy::AJumpscareEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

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

	if (bFacePlayerOnSpawn)
	{
		FacePlayerNow();
	}

	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AJumpscareEnemy::OnInteractBoxOverlapBegin);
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

	ApproachElapsedSeconds += DeltaSeconds;
	if (MaxApproachDurationSeconds > 0.f && ApproachElapsedSeconds >= MaxApproachDurationSeconds)
	{
		TriggerJumpscare();
		return;
	}

	const FVector PlayerLoc = PlayerChar->GetActorLocation();
	FVector ToPlayer = PlayerLoc - GetActorLocation();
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
	const FVector NewLoc = GetActorLocation() + ToPlayer * Step;
	SetActorLocation(NewLoc, true);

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

	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		// drop sanity straight to 0
		Bryce->ApplySanityDelta(-999999.f);
		Bryce->ShowJumpscare(JumpscareText, JumpscareDisplaySeconds);
	}

	Destroy();
}

void AJumpscareEnemy::ClearByFlashlight()
{
	Destroy();
}
