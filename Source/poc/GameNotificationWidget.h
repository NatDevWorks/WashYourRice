#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameNotificationWidget.generated.h"

class UBorder;
class UTextBlock;
class UCanvasPanel;
class UCanvasPanelSlot;

/** Game Notifications Widget */
UCLASS()
class POC_API UGameNotificationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Show(const FText& InText, float DisplayDuration = 5.f);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Hide();

	void TextBuffer();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

	UFUNCTION() void OnDisplayTimerElapsed();

	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
	UPROPERTY() UBorder* BackgroundBorder = nullptr;
	UPROPERTY() UTextBlock* MessageText = nullptr;
	FTimerHandle DisplayTimerHandle;
};
