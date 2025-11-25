#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "SplashGameMode.generated.h"

UCLASS()
class POC_API ASplashGameMode : public AGameModeBase {
    GENERATED_BODY()

public:
    // Constructor: loads the splash widget class and sets defaults.
    ASplashGameMode();

protected:
    // Called when the splash level starts. Creates the UI and
    // begins the short timer before switching to the title screen.
    virtual void BeginPlay() override;

private:
    // Blueprint widget class for the splash screen. Loaded in
    // the constructor and used to create the on-screen widget.
    UPROPERTY()
    TSubclassOf<UUserWidget> SplashWidgetClass;

    // Called when the splash timer ends. Opens the title screen
    // level and continues the game's startup flow.
    UFUNCTION()
    void GoToTitleScreen();
};
