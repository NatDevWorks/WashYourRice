#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "StorySceneGameMode.generated.h"

class UStorySceneWidget;

UCLASS()
class POC_API AStorySceneGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AStorySceneGameMode();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story")
	FText InitialStoryText;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStorySceneWidget> StoryWidgetInstance = nullptr;
};
