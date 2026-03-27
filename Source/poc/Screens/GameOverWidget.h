#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Sound/SoundBase.h"
#include "GameOverWidget.generated.h"

class UButton;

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

	UFUNCTION()
	void OnRestartClicked();

	UFUNCTION()
	void OnMainMenuClicked();

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GameOver")
	FName MainMenuLevelName = "TitleLevel";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* BtnClickSound = nullptr;

	void PlayBtnClick();
};
