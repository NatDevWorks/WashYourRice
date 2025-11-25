#pragma once
#include "CoreMinimal.h"                 // Core UE types and macros.
#include "GameFramework/GameModeBase.h"  // Base class for game modes.
#include "TitleGameMode.generated.h"     // Auto-generated header.

/* Game mode used for the title screen. Handles setup and creation of
   the title widget. */
UCLASS()
class POC_API ATitleGameMode : public AGameModeBase {
    GENERATED_BODY()

public:
    /* Loads the title widget class and configures default values
       for the game mode. */
    ATitleGameMode();

protected:
    /* Creates and displays the title screen widget when the level
       begins play. */
    virtual void BeginPlay() override;

private:
    /* Pointer to the widget instance created at runtime. Stored so
       it remains valid and accessible while the title screen is
       active. */
    UPROPERTY()
    class UUserWidget* CreatedTitleWidget;

    /* Blueprint widget class used to instantiate the title UI. This
       is loaded in the constructor so it can be created in BeginPlay. */
    UPROPERTY()
    TSubclassOf<class UUserWidget> TitleWidgetClass;
};
