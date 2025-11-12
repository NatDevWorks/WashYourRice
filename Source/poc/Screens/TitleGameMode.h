#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TitleGameMode.generated.h"

UCLASS()
class POC_API ATitleGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category="UI")
    TSubclassOf<UUserWidget> TitleWidgetClass;

private:
    UUserWidget* TitleWidget;
};
