#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "poc/InventoryComponent.h" // FItemStack
#include "PocSaveGame.generated.h"

UCLASS()
class POC_API UPocSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, Category="Save")
	int32 NextNightToPlay = 1;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bNight1Completed = false;
	UPROPERTY(BlueprintReadWrite, Category="Save")
	int32 PuzzleProgress = 1;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	TArray<FString> Night1PuzzleBinaryCodes;
	
	UPROPERTY(BlueprintReadWrite, Category="Save", meta=(DeprecatedProperty, DeprecationMessage="Use bSumBatteryRewardGranted"))
	bool bBatteryRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bSumBatteryRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bTutorialCircuitRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	TArray<FItemStack> InventoryItems;
};
