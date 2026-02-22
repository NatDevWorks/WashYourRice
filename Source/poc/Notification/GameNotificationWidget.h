#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameNotificationWidget.generated.h"

class UBorder;
class UTextBlock;
class UCanvasPanel;
class UCanvasPanelSlot;
class USlateBrushAsset;

/** Game Notifications Widget */
UCLASS()
class POC_API UGameNotificationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Show(const FText& InText, float DisplayDuration = 5.f);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ShowCentered(const FText& InText, float DisplayDuration = 5.f);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Hide();
	
	UPROPERTY(EditDefaultsOnly, Category="Fonts")
	TObjectPtr<UObject> NotificationFontObject = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Fonts")
	FName NotificationTypeface = NAME_None;

	/** Optional brush asset for the notification background (e.g. DHF_Story_Brush). If set, used instead of the default rounded box. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<USlateBrushAsset> NotificationBackgroundBrush = nullptr;
	
	void TextBuffer();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

	UFUNCTION() void OnDisplayTimerElapsed();

	void ApplyBottomLayout();
	void ApplyCenteredLayout();

	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
	UPROPERTY() UBorder* BackgroundBorder = nullptr;
	UPROPERTY() UTextBlock* MessageText = nullptr;
	UCanvasPanelSlot* NotificationSlot = nullptr;
	FTimerHandle DisplayTimerHandle;

	int32 NormalFontSize = 20;
	int32 CenteredFontSize = 38;

private:
	struct FPendingNotification
	{
		FText Text;
		float Duration;
		bool bCentered;
	};

	TArray<FPendingNotification> NotificationQueue;
	bool bIsCurrentlyShowing = false;

	void ShowImmediate(const FText& InText, float DisplayDuration, bool bCentered);
	void AdvanceQueue();
};
