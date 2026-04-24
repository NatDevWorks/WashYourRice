#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameNotificationWidget.generated.h"

class UBorder;
class UTextBlock;
class UCanvasPanel;
class UCanvasPanelSlot;

/** How the notification is positioned and styled. */
UENUM(BlueprintType)
enum class EGameNotificationLayout : uint8
{
	/** Bottom center of screen, no background. Default for most notifications. */
	BottomCenter,
	/** Bottom center of screen with slightly larger text, used for tutorial prompts. */
	BottomCenterLarge,
	/** Left aligned, vertically centered, black background. Only for "Tutorial" and "Night 1" titles. */
	LeftCenter
};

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
	void ShowCenteredNormal(const FText& InText, float DisplayDuration = 5.f);

	/** Left-aligned, vertically centered, black background. Use only for "Tutorial" and "Night 1" titles. */
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ShowTutorialTitle(const FText& InText, float DisplayDuration = 5.f);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ShowTutorialPrompt(const FText& InText, float DisplayDuration = 5.f);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Hide();

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ClearQueueAndHide();
	
	UPROPERTY(EditDefaultsOnly, Category="Fonts", meta=(AllowedClasses="Font,FontFace"))
	TObjectPtr<UObject> NotificationFontObject = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Fonts")
	FName NotificationTypeface = NAME_None;

	/** Set layout/position style. Default is BottomCenter (no background); center layouts use black background. */
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void SetLayout(EGameNotificationLayout Layout);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void SetBottomCenterUsesBlackBackground(bool bUseBlackBackground);

	UFUNCTION(BlueprintCallable, Category = "Notification")
	void SetBottomCenterVerticalOffset(float InOffsetY);

	void TextBuffer();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION() void OnDisplayTimerElapsed();

	void ApplyLayout(EGameNotificationLayout Layout);
	void ApplyNotificationFont(int32 InFontSize, int32 InOutlineSize);
	
	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
	UPROPERTY() UBorder* BackgroundBorder = nullptr;
	UPROPERTY() UTextBlock* MessageText = nullptr;
	UCanvasPanelSlot* NotificationSlot = nullptr;
	FTimerHandle DisplayTimerHandle;

	int32 NormalFontSize = 24;
	int32 TutorialPromptFontSize = 30;
	int32 CenteredFontSize = 48;

private:
	struct FPendingNotification
	{
		FText Text;
		float Duration;
		EGameNotificationLayout Layout;
	};

	TArray<FPendingNotification> NotificationQueue;
	bool bIsCurrentlyShowing = false;
	bool bBottomCenterUsesBlackBackground = false;
	float BottomCenterVerticalOffset = -150.0f;
	EGameNotificationLayout ActiveLayout = EGameNotificationLayout::BottomCenter;

	void ShowImmediate(const FText& InText, float DisplayDuration, EGameNotificationLayout Layout);
	void AdvanceQueue();
};
