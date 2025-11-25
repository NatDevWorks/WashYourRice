#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HealthAppWidget.generated.h"

class UProgressBar;
class UButton;
class UTextBlock;
class ABryceCharacter;

UCLASS()
class POC_API UHealthAppWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	UPROPERTY(meta=(BindWidgetOptional)) UProgressBar* HealthBar = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UTextBlock*   HealthText = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UButton*      AddHealthButton = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UButton*      RemoveHealthButton = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UButton*      BackButton = nullptr;

	UPROPERTY() ABryceCharacter* PlayerCharacterRef = nullptr;

	UFUNCTION() void UpdateHealthUI(float NewHealth);
	UFUNCTION() void OnAddHealthClicked();
	UFUNCTION() void OnRemoveHealthClicked();
	UFUNCTION() void OnBackClicked();
};
