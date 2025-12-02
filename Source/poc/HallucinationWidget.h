//IC-HW.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HallucinationWidget.generated.h"

UCLASS()
class POC_API UHallucinationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	//show the hallucination overlay for x time
	UFUNCTION(BlueprintCallable, Category="Hallucination")
	void ShowForDuration(float Duration = 1.5f);

protected:
	FTimerHandle HideTimerHandle;

	//hide the hallucination overlay
	UFUNCTION()
	void HideOverlay();
	
	virtual void NativeDestruct() override;
};