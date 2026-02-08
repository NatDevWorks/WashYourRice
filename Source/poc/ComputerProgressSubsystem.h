#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ComputerProgressSubsystem.generated.h"

UCLASS()
class POC_API UComputerProgressSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
	// 1 = SumCpp, 2 = FibCpp, etc
	UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
	int32 PuzzleProgress = 1;
	
    UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
    bool bSumBatteryRewardGranted = false;
	
	UFUNCTION(BlueprintCallable, Category="Computer|Progress")
	void ResetPuzzleProgressOnly()
	{
		PuzzleProgress = 1;
	}
	
	UFUNCTION(BlueprintCallable, Category="Computer|Progress")
	void ResetAllRuntimeState()
	{
		PuzzleProgress = 1;
		bSumBatteryRewardGranted = false;
	}
};
