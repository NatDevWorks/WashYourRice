//IC-SW.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SanityComponent.h"
#include "SanityWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS()
class POC_API USanityWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	//bind this widget to a sanity component
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void BindToSanityComponent(USanityComponent* InComponent);

	/** Play a quick scale-up then back to draw attention (e.g. when shown after puzzle submit). */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void PlayRevealEffect();

protected:
	//UI elements
	UPROPERTY(meta=(BindWidget))
	UProgressBar* SanityProgressBar;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* SanityStateText;

	UPROPERTY()
	USanityComponent* SanityComp;

	UFUNCTION()
	void HandleSanityChanged(float NewSanity);

	UFUNCTION()
	void HandleSanityStateChanged(ESanityState NewState);

	void EndRevealEffect();

	FTimerHandle RevealEffectTimerHandle;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
};