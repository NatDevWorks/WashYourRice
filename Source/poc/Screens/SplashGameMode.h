#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SplashGameMode.generated.h"

UCLASS()
class POC_API ASplashGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category="UI")
    TSubclassOf<UUserWidget> SplashWidgetClass;

private:
    UUserWidget* SplashWidget;
};
