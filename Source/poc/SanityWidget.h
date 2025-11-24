// SanityWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SanityWidget.generated.h"

class UProgressBar;
class UTextBlock;
class USanityComponent;

UCLASS()
class POC_API USanityWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Bind this to the player's sanity component to receive updates. */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void BindToSanityComponent(USanityComponent* InComponent);

protected:
	/** Progress bar showing sanity fraction */
	UPROPERTY(meta=(BindWidgetOptional))
	UProgressBar* SanityProgressBar = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UTextBlock* SanityStateText = nullptr;

	UPROPERTY()
	USanityComponent* SanityComp = nullptr;

	UFUNCTION()
	void HandleSanityChanged(float NewSanity);

	UFUNCTION()
	void HandleSanityStateChanged(ESanityState NewState);

	virtual void NativeConstruct() override;
};
