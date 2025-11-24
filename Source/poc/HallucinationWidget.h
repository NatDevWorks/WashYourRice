// HallucinationWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HallucinationWidget.generated.h"

UCLASS()
class POC_API UHallucinationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Show the hallucination overlay for Duration seconds (non-blocking). */
	UFUNCTION(BlueprintCallable, Category="Hallucination")
	void ShowForDuration(float Duration = 1.5f);

protected:
	FTimerHandle HideTimerHandle;

	/** Hide immediately */
	UFUNCTION()
	void HideOverlay();
};
