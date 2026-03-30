#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Sound/SoundBase.h"
#include "GameOverWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class POC_API  UGameOverWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	class UButton* Btn_RestartButton;

	UPROPERTY(meta = (BindWidget))
	class UButton* Btn_MainMenuButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_GameOverTitle = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_GameOverMessage = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_GameOverCombined = nullptr;

	void ResolveTextWidgets();
	void RefreshGameOverText();

	UFUNCTION()
	void OnRestartClicked();

	UFUNCTION()
	void OnMainMenuClicked();

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GameOver")
	FName MainMenuLevelName = "TitleLevel";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GameOver")
	FText GameOverTitleText = FText::FromString(TEXT("Game Over"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GameOver")
	FText GameOverMessageText;

	void PlayBtnClick();
	void SetGameOverText(const FText& InTitle, const FText& InMessage);
};
