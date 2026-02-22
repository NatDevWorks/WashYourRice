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
	
	// reward gating for sum.cpp in Night 1 (battery)
    UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
    bool bSumBatteryRewardGranted = false;

	// reward gating for sum.cpp during tutorial (cable)
	UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
	bool bTutorialCircuitRewardGranted = false;
	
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
		bTutorialCircuitRewardGranted = false;
	}
};
