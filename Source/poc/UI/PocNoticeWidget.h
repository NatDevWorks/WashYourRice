#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PocNoticeWidget.generated.h"

class UTextBlock;
class UButton;

UCLASS()
class POC_API UPocNoticeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void SetMessage(const FText& InText, float InSeconds = 0.f);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void OnOkClicked();

	void StartAutoDismiss();
	void Dismiss();

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UButton> OkButton;

	FText MessageText;
	float AutoDismissSeconds = 0.f;
	FTimerHandle DismissTimer;
};
