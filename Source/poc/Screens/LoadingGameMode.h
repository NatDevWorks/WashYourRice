#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LoadingGameMode.generated.h"

UCLASS()
class POC_API ALoadingGameMode : public AGameModeBase {
	GENERATED_BODY()

public:
	// Constructor: loads the loading widget class and sets defaults.
	ALoadingGameMode();

protected:
	// Called when the loading level starts. Creates the UI and
	// begins the timer that controls the loading duration.
	virtual void BeginPlay() override;

	// Holds the loading widget Blueprint class used on screen.
	// Set in editor or loaded in constructor.
	UPROPERTY(EditDefaultsOnly, Category="Loading")
	TSubclassOf<class UUserWidget> LoadingWidgetClass;

	// Number of seconds the loading screen stays visible before
	// switching to the target map.
	UPROPERTY(EditDefaultsOnly, Category="Loading")
	float LoadingDuration = 3.0f;

private:
	// Called when the loading delay ends. Opens the next level.
	void FinishLoading();
};
