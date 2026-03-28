#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StalkerSpawnPoint.generated.h"

class USceneComponent;
class UArrowComponent;
class AInteractableZone;

UCLASS()
class POC_API AStalkerSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AStalkerSpawnPoint();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UArrowComponent* Arrow = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Stalker")
	TObjectPtr<AInteractableZone> LinkedWindowZone = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stalker")
	bool bEnabled = true;

	UFUNCTION(BlueprintPure, Category="Stalker")
	AInteractableZone* GetLinkedWindowZone() const { return LinkedWindowZone.Get(); }

	UFUNCTION(BlueprintPure, Category="Stalker")
	bool IsEnabled() const { return bEnabled; }
};
