
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableZone.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UUserWidget;
class APlayerController;
class UComputerWidget;

UCLASS()
class POC_API AInteractableZone : public AActor
{
	GENERATED_BODY()

public:
	AInteractableZone();

protected:
	UPROPERTY(VisibleAnywhere) UBoxComponent*        TriggerBox;
	UPROPERTY(VisibleAnywhere) UTextRenderComponent* PromptText;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UComputerWidget> ComputerWidgetClass;

	UPROPERTY()
	TObjectPtr<UComputerWidget> ActiveWidget = nullptr;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
					  int32 OtherBodyIndex);

	UFUNCTION() void OnInteract();

	void OpenUI(APlayerController* PC);
	void CloseUI(APlayerController* PC);
	virtual void BeginPlay() override;
private:
	void HandleComputerClosed();
	void HandleAnswerValidated(bool bCorrect);
	void HandleForceCloseComputer();
	
#if WITH_DEV_AUTOMATION_TESTS
public:
	void Test_OpenUI(APlayerController* PC) { OpenUI(PC); }
	void Test_CloseUI(APlayerController* PC) { CloseUI(PC); }
	bool Test_IsUIOpen() const { return ActiveWidget != nullptr; }
#endif
};