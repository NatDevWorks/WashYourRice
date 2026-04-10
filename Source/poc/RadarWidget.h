#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RadarWidget.generated.h"

class UTextBlock;
class USlider;
class UEditableTextBox;
class UButton;
class USoundBase;
class UAudioComponent;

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

	UPROPERTY(meta=(BindWidgetOptional))
	UButton* BypassButton;
	
	UPROPERTY(BlueprintAssignable)
	FOnRadarClosed OnClosed;
	
	UPROPERTY(EditAnywhere, Category="Sounds")
	USoundBase* RadarBeepSound;
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
private:
	bool bLocked = false;
	float TargetFreq = 0.f;
	float CurrentFreq = 0.5f;
	FString LockedCode;
	int32 TotalLen = 120;
	int32 CodeLen = 6;
	float MinInterval = 0.01f;
	float MaxInterval = 0.35f;
	float LockThresh = 0.0001f;      // exact match after 2-dec rounding
	float SlowRadius = 0.18f;
	float GarbleAccum = 0.f;
	
	UAudioComponent* AudioComp = nullptr;
	void SetFreqLabel();
	void BuildRandomRow();
	void BuildLockedRow();
	FString RandBits(int32 Count) const;
	
	UFUNCTION()
	void OnSliderChanged(float Val);
	
	UFUNCTION()
	void OnSubmit();

	UFUNCTION()
	void OnBypassClicked();
	
	void ResetPuzzle();
	
	static FORCEINLINE float Round2(float X)
	{
		return static_cast<float>(FMath::RoundToInt(X * 100.f)) / 100.f;
	}
};