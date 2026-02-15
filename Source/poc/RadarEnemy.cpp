#include "RadarEnemy.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "BryceCharacter.h"

ARadarEnemy::ARadarEnemy()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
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
	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &ARadarEnemy::OnInteractBoxOverlapBegin);
	}
}

void ARadarEnemy::OnInteractBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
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
