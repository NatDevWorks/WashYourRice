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

	UFUNCTION(BlueprintCallable, Category="Highlight")
	void SetHighlighted(bool bHighlighted, const FLinearColor& OverrideColor, bool bUseOverrideColor);

	UFUNCTION(BlueprintCallable, Category="Highlight")
	void SetHighlightedSimple(bool bHighlighted);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FName ItemId = "BATTERY";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	bool bGrantInventoryItemOnPickup = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
	UBoxComponent* InteractBox = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Highlight")
	UBoxComponent* HighlightBox = nullptr;

	UPROPERTY(BlueprintAssignable, Category="Item")
	FOnItemPickupCollected OnCollected;

protected:
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Mesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Highlight")
	FLinearColor DefaultHighlightColor = FLinearColor(0.f, 1.f, 0.f, 1.f);

	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
					  int32 OtherBodyIndex);

private:
	void ApplyHighlightVisuals(bool bHighlighted, const FLinearColor& Color);

	UPROPERTY()
	class ABryceCharacter* OverlappingBryce = nullptr;

	bool bIsHighlighted = false;
};
