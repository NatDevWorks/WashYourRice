#include "ItemPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "BryceCharacter.h"
#include "InventoryComponent.h"

#define SCREEN(MSG,COL) if(GEngine){ GEngine->AddOnScreenDebugMessage(-1,1.25f,COL,TEXT(MSG)); }

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	SetRootComponent(InteractBox);
	InteractBox->SetBoxExtent(FVector(50.f));

	InteractBox->SetGenerateOverlapEvents(true);
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); // so click traces can hit

	InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AItemPickup::OnOverlapBegin);
	InteractBox->OnComponentEndOverlap  .AddDynamic(this, &AItemPickup::OnOverlapEnd);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(InteractBox);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // visuals only
}


void AItemPickup::BeginPlay()
{
	Super::BeginPlay();
	if (DisplayName.IsEmpty())
	{
		DisplayName = FText::FromString(ItemId.ToString());
	}
}

bool AItemPickup::TryPickup(ABryceCharacter* Collector)
{
	if (!Collector)
	{
		return false;
	}

	if (bGrantInventoryItemOnPickup)
	{
		if (UInventoryComponent* Inv = Collector->GetInventoryComponent())
		{
			Inv->RegisterDisplayName(ItemId, DisplayName);
			if (!Inv->Add(ItemId, 1))
			{
				SCREEN("Inventory full", FColor::Red);
				return false;
			}
		}
		else
		{
			return false;
		}
	}

	SCREEN("Picked up item", FColor::Cyan);
	OnCollected.Broadcast(this);
	Destroy();
	return true;
}

void AItemPickup::OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
								 int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	if (ABryceCharacter* BC = Cast<ABryceCharacter>(Other))
	{
		OverlappingBryce = BC;
		SCREEN("Pickup overlap begin", FColor::Green);
	}
}

void AItemPickup::OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
							   int32 OtherBodyIndex)
{
	if (ABryceCharacter* BC = Cast<ABryceCharacter>(Other))
	{
		if (OverlappingBryce == BC)
		{
			OverlappingBryce = nullptr;
			SCREEN("Pickup overlap end", FColor::Silver);
		}
	}
}

// temp disabled for testing, may remove
/*
void AItemPickup::BindInput(APlayerController* PC)
{
	EnableInput(PC);
	if (InputComponent)
	{
		InputComponent->BindAction("Interact", IE_Pressed, this, &AItemPickup::OnInteract);
	}
}

void AItemPickup::UnbindInput(APlayerController* PC)
{
	DisableInput(PC);
}

void AItemPickup::OnInteract()
{
	if (!OverlappingBryce) return;
	if (UInventoryComponent* Inv = OverlappingBryce->FindComponentByClass<UInventoryComponent>())
	{
		if (Inv->Add(ItemId, 1))
		{
			SCREEN("Picked up item", FColor::Cyan);
			Destroy();
		}
		else
		{
			SCREEN("Inventory full", FColor::Red);
		}
	}
}
*/