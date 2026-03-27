#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DialogueWidget.generated.h"

class UTextBlock;
class UCanvasPanel;

/** Dialogue Widget */
UCLASS()
class POC_API UDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void Show(const FText& InText, float DisplayDuration = 6.f, FLinearColor TextColor = FLinearColor::White);

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void Hide();

	void TextBuffer();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION() void OnDisplayTimerElapsed();

	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
	UPROPERTY() UTextBlock* MessageText = nullptr;
	void UpdateResponsiveLayout();
	FTimerHandle DisplayTimerHandle;
};
