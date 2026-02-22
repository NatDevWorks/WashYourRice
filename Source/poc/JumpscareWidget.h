#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JumpscareWidget.generated.h"

class UTextBlock;
class UCanvasPanel;
UCLASS()
class POC_API UJumpscareWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJumpscareWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category="Jumpscare")
	void SetMessage(const FText& InText);

	UFUNCTION(BlueprintCallable, Category="Jumpscare")
	void SetFontSize(int32 InSize);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Jumpscare")
	FText DefaultMessage = FText::FromString(TEXT("JUMPSCARE!"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Jumpscare", meta=(ClampMin="1"))
	int32 FontSize = 72;

private:
	UPROPERTY()
	UCanvasPanel* RootCanvas = nullptr;

	UPROPERTY()
	UTextBlock* MessageTextBlock = nullptr;
	
	UPROPERTY()
	FText CurrentMessage;
};
