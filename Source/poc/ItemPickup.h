#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemPickup.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class ABryceCharacter;
class AItemPickup;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemPickupCollected, AItemPickup*, Pickup);

UCLASS()
class POC_API AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup();

	UFUNCTION(BlueprintCallable, Category="Item")
	bool TryPickup(ABryceCharacter* Collector);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FName ItemId = "BATTERY";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	bool bGrantInventoryItemOnPickup = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
	UBoxComponent* InteractBox = nullptr;

	UPROPERTY(BlueprintAssignable, Category="Item")
	FOnItemPickupCollected OnCollected;

protected:
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Mesh = nullptr;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
					  int32 OtherBodyIndex);

private:
	UPROPERTY()
	class ABryceCharacter* OverlappingBryce = nullptr;
};
