#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RadarWidget.generated.h"

class UTextBlock;
class USlider;
class UEditableTextBox;
class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRadarClosed);

UCLASS()
class POC_API URadarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta=(BindWidget))
	UTextBlock* LeftText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* HighlightText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* RightText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* FreqText;

	UPROPERTY(meta=(BindWidget))
	USlider* TunerSlider;

	UPROPERTY(meta=(BindWidget))
	UEditableTextBox* AnswerBox;

	UPROPERTY(meta=(BindWidget))
	UButton* SubmitButton;

	UPROPERTY(BlueprintAssignable)
	FOnRadarClosed OnClosed;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	FTimerHandle GarbleTimer;
	bool bLocked = false;
	float TargetFreq = 0.f;
	float CurrentFreq = 0.5f;
	FString LockedCode;
	int32 TotalLen = 120;
	int32 CodeLen = 6;
	float MinInterval = 0.02f;
	float MaxInterval = 0.12f;
	float LockThresh = 0.02f;

	void StartGarbleTimer(float Interval);
	void StopGarbleTimer();
	void TickGarble();

	void SetFreqLabel();
	void BuildRandomRow();
	void BuildLockedRow();

	UFUNCTION()
	void OnSliderChanged(float Val);

	UFUNCTION()
	void OnSubmit();

	void ResetPuzzle();
	FString RandBits(int32 Count) const;
};
