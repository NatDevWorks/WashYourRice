#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "TitleGameMode.generated.h"

UCLASS()
class POC_API ATitleGameMode : public AGameModeBase {
    GENERATED_BODY()

public:
    // Constructor: loads the title widget class and sets defaults.
    ATitleGameMode();

protected:
    // Called when the title level starts. Creates the widget,
    // displays it, and enables UI-only interaction.
    virtual void BeginPlay() override;

private:
    // Pointer to the created title widget instance so its
    // elements (like buttons) can be accessed later.
    UPROPERTY()
    UUserWidget* CreatedTitleWidget;

    // Blueprint widget class for the title screen UI. Loaded
    // in the constructor and used to build the widget.
    UPROPERTY()
    TSubclassOf<UUserWidget> TitleWidgetClass;

    // Called when the exit button is pressed. Used to hide the
    // settings window or handle other exit logic.
    UFUNCTION()
    void OnExitButtonClicked();
};
