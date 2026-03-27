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

	/** Effect when revealing sanity. */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void PlayRevealEffect();

	/** Temporarily flash the bar red to indicate damage, then revert. */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void FlashDamageColor();

	/** Temporarily flash the bar green to indicate healing, then revert. */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void FlashHealColor();

protected:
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
	void EndDamageFlash();
	void EndHealFlash();
	void SetBrokenBlinkActive(bool bActive);
	void ToggleBrokenBlink();
	FLinearColor GetIdleBarColor() const;
	void RefreshBrokenBlinkFromContext();

	FTimerHandle RevealEffectTimerHandle;
	FTimerHandle DamageFlashTimerHandle;
	FTimerHandle HealFlashTimerHandle;
	FTimerHandle BrokenBlinkTimerHandle;

	FLinearColor DefaultBarColor = FLinearColor(0.f, 0.8f, 0.2f, 1.f);
	float PreviousSanity = -1.f;
	bool bBrokenBlinkActive = false;
	bool bBrokenBlinkVisiblePhase = true;
	bool bLastSanityChangeWasDrain = false;

	UPROPERTY(EditAnywhere, Category="Sanity|DamageFlash")
	FLinearColor DamageFlashColor = FLinearColor(1.f, 0.f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, Category="Sanity|DamageFlash", meta=(ClampMin="0.05"))
	float DamageFlashDurationSeconds = 0.5f;

	UPROPERTY(EditAnywhere, Category="Sanity|HealFlash")
	FLinearColor HealFlashColor = FLinearColor(0.f, 1.f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, Category="Sanity|HealFlash", meta=(ClampMin="0.05"))
	float HealFlashDurationSeconds = 0.5f;

	UPROPERTY(EditAnywhere, Category="Sanity|BrokenBlink")
	float BrokenBlinkIntervalSeconds = 0.25f;

	UPROPERTY(EditAnywhere, Category="Sanity|BrokenBlink", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BrokenBlinkOffOpacity = 0.0f;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
};