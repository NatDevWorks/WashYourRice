#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SplashWidget.generated.h"

UCLASS()
class POC_API USplashWidget : public UUserWidget
{
    GENERATED_BODY()

protected:

    // Called when the splash widget is constructed and added to the viewport.
    // Used to start the splash screen timer when the widget appears.
    virtual void NativeConstruct() override;

    // Called when the splash screen timer finishes.
    // Switches from the splash screen to the title screen.
    UFUNCTION()
    void GoToTitleScreen();

    // Handle used to manage the splash screen timer.
    FTimerHandle SplashTimerHandle;

    // Number of seconds the splash screen remains visible before transitioning.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Splash")
    float DisplayTime = 3.0f;  
};
