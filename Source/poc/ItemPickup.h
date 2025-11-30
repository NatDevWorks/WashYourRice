#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemPickup.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

UCLASS()
class POC_API AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FName ItemId = "BATTERY";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	FText DisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
	UBoxComponent* InteractBox = nullptr;

protected:
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Mesh = nullptr;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
					  int32 OtherBodyIndex);

	void BindInput(class APlayerController* PC);
	void UnbindInput(class APlayerController* PC);

	UFUNCTION()
	void OnInteract(); // E pressed

private:
	UPROPERTY()
	class ABryceCharacter* OverlappingBryce = nullptr;
};
