#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "SplashGameMode.generated.h"

UCLASS()
class POC_API ASplashGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:

    // Constructor used to initialize variables and load the splash widget class.
    ASplashGameMode();

protected:

    // Called when the level begins play.
    // Creates and displays the splash screen widget on the viewport.
    virtual void BeginPlay() override;

private:

    // Holds a reference to the widget class used for the splash screen (WBP_SplashScreen).
    // This class is dynamically loaded in the constructor.
    UPROPERTY()
    TSubclassOf<UUserWidget> SplashWidgetClass;

    // Function used to transition from the splash screen level to the title screen level.
    // Called after a delay or when the splash display is finished.
    UFUNCTION()
    void GoToTitleScreen();
};
