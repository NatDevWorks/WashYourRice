#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LoadingGameMode.generated.h"

class UGameNotificationWidget;


UCLASS()
class POC_API ALoadingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALoadingGameMode();

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, Category="Loading")
	TSubclassOf<class UUserWidget> LoadingWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<class UUserWidget> LoadingWidgetInstance;

	UPROPERTY()
	TObjectPtr<UGameNotificationWidget> LoadingAudioNoteInstance;
};
