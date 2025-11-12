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
    ATitleGameMode();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TSubclassOf<UUserWidget> TitleWidgetClass;
};
