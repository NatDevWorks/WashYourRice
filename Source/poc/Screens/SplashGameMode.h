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
    ASplashGameMode();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TSubclassOf<UUserWidget> SplashWidgetClass;

    UFUNCTION()
    void GoToTitleScreen();
};
