#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SplashWidget.generated.h"

UCLASS()
class POC_API USplashWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void GoToTitleScreen();

    FTimerHandle SplashTimerHandle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Splash")
    float DisplayTime = 3.0f;  // How long splash stays on screen
};
