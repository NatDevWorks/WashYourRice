#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "TitleGameMode.generated.h"

UCLASS()
class POC_API ATitleGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:

    // Constructor for setting default values and loading assets required for the title screen.
    ATitleGameMode();

protected:

    // Called when the game starts.
    // Creates the title screen widget and adds it to the viewport.
    virtual void BeginPlay() override;

private:

    // Holds a reference to the Title Screen widget class.
    // Loaded dynamically so the game mode can create the widget at runtime.
    UPROPERTY()
    TSubclassOf<UUserWidget> TitleWidgetClass;
};
