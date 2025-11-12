// InteractableZone.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableZone.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UComputerWidget;

UCLASS()
class POC_API AInteractableZone : public AActor
{
    GENERATED_BODY()

public:
    AInteractableZone();

protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, Category = "Zone")
    UBoxComponent* TriggerBox;
    UPROPERTY(VisibleAnywhere, Category = "Zone")
    UTextRenderComponent* PromptText;
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<UComputerWidget> ComputerWidgetClass;
    bool bPlayerOverlapping = false;
    UPROPERTY()
    UComputerWidget* ActiveWidget = nullptr;
    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
    UFUNCTION()
    void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
    void OnInteract();
    void ShowPrompt(bool bShow);
    void OpenComputerUI();
    void CloseComputerUIIfOpen();
};
