#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "poc/InventoryComponent.h" // FItemStack
#include "PocSaveGame.generated.h"

USTRUCT(BlueprintType)
struct POC_API FNightComputerSaveData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Save")
	int32 PuzzleProgress = 1;

	UPROPERTY(BlueprintReadWrite, Category="Save")
	TArray<FString> PuzzleBinaryCodes;
};

UCLASS()
class POC_API UPocSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, Category="Save")
	int32 NextNightToPlay = 1;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bNight1Completed = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save", meta=(DeprecatedProperty, DeprecationMessage="Use NightComputerSaveDataByNight"))
	int32 PuzzleProgress = 1;

	UPROPERTY(BlueprintReadWrite, Category="Save", meta=(DeprecatedProperty, DeprecationMessage="Use NightComputerSaveDataByNight"))
	TArray<FString> Night1PuzzleBinaryCodes;

	UPROPERTY(BlueprintReadWrite, Category="Save")
	TMap<int32, FNightComputerSaveData> NightComputerSaveDataByNight;
	
	UPROPERTY(BlueprintReadWrite, Category="Save", meta=(DeprecatedProperty, DeprecationMessage="Use bSumBatteryRewardGranted"))
	bool bBatteryRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bSumBatteryRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bTutorialCircuitRewardGranted = false;

	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bNight2WoodenBoardsRewardGranted = false;

	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bNight3RiceBowlRewardGranted = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Save")
	TArray<FItemStack> InventoryItems;

	UPROPERTY(BlueprintReadWrite, Category="Save")
	bool bHasPersistentInventorySnapshot = false;
};
