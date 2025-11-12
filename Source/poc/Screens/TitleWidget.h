#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleWidget.generated.h"

UCLASS()
class POC_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

public:
    // These must match your Blueprint variable names exactly
    UPROPERTY(meta = (BindWidget))
    class UButton* NewGameButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* LoadGameButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* SettingGameButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* ExitGameButton;

private:
    UFUNCTION()
    void OnNewGameClicked();

    UFUNCTION()
    void OnLoadGameClicked();

    UFUNCTION()
    void OnSettingsClicked();

    UFUNCTION()
    void OnExitClicked();
};
