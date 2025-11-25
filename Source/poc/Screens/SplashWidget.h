#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SplashWidget.generated.h"

UCLASS()
class POC_API USplashWidget : public UUserWidget {
    GENERATED_BODY()

protected:
    // Called when the widget is created. Starts the timer that
    // controls how long the splash screen is visible.
    virtual void NativeConstruct() override;

    // Called when the splash timer ends. Opens the title screen.
    UFUNCTION()
    void GoToTitleScreen();

    // Timer used to delay the switch from splash to title.
    FTimerHandle SplashTimerHandle;

    // Number of seconds the splash screen stays on screen.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Splash")
    float DisplayTime = 3.0f;
};
