#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "TitleWidget.generated.h"

UCLASS()
class POC_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void OnStartGameClicked();

    UFUNCTION()
    void OnQuitClicked();

    UPROPERTY(meta=(BindWidget))
    UButton* StartButton;

    UPROPERTY(meta=(BindWidget))
    UButton* QuitButton;
};
