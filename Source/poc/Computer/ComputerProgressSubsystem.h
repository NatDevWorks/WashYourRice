#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ComputerTypes.h"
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
	TArray<FString> PuzzleBinaryCodes;
	
	// reward gating for sum.cpp in Night 1 (battery)
    UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
    bool bSumBatteryRewardGranted = false;

	// reward gating for sum.cpp during tutorial (cable)
	UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
	bool bTutorialCircuitRewardGranted = false;

	// save pc progress
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	bool bWasInEditorLastTime = false;
	// which file was last open
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	EComputerFile LastOpenFile = EComputerFile::None;
	
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	FString NightObjectiveInputText;
	
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	TMap<EComputerFile, FComputerFileRuntimeState> FileRuntimeStates;

	UPROPERTY()
	bool bNight2WoodenBoardsRewardGranted = false;

	UPROPERTY(BlueprintReadWrite, Category="Computer|Progress")
	bool bNight3RiceBowlRewardGranted = false;
	// sliding puzzle stats
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	bool bHasSlidingPuzzleState = false;
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	TArray<int32> SlidingTileOrder;
	UPROPERTY(BlueprintReadWrite, Category="Computer|Runtime")
	int32 SlidingEmptyIndex = 7;
	
	UFUNCTION(BlueprintCallable, Category="Computer|Progress")
	void ResetPuzzleProgressOnly()
	{
		PuzzleProgress = 1;
		PuzzleBinaryCodes.Empty();
		// also clear transient UI state so it doesn't look "half-done" after reset
		bWasInEditorLastTime = false;
		LastOpenFile = EComputerFile::None;
		FileRuntimeStates.Empty();
		NightObjectiveInputText.Empty();
		bHasSlidingPuzzleState = false;
		SlidingTileOrder.Empty();
		SlidingEmptyIndex = 7;
	}
	
	UFUNCTION(BlueprintCallable, Category="Computer|Progress")
	void ResetAllRuntimeState()
	{
		PuzzleProgress = 1;
		PuzzleBinaryCodes.Empty();
		bSumBatteryRewardGranted = false;
		bTutorialCircuitRewardGranted = false;
		bNight2WoodenBoardsRewardGranted = false;
		bNight3RiceBowlRewardGranted = false;
		bWasInEditorLastTime = false;
		LastOpenFile = EComputerFile::None;
		FileRuntimeStates.Empty();
		NightObjectiveInputText.Empty();
		bHasSlidingPuzzleState = false;
		SlidingTileOrder.Empty();
		SlidingEmptyIndex = 7;
	}
};
