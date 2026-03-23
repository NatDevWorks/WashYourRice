#pragma once

#include "CoreMinimal.h"
#include "ComputerTypes.generated.h"

UENUM(BlueprintType)
enum class EComputerFile : uint8
{
    None UMETA(DisplayName="None"),
    SumCpp UMETA(DisplayName="sum.cpp"),
    FibCpp UMETA(DisplayName="fib.cpp"),
    SeventeenC UMETA(DisplayName="Seventeen.c"),
    PrimeCpp UMETA(DisplayName="prime.cpp"),
    SlideCpp UMETA(DisplayName="slide.cpp")
};

// save progress at pc
USTRUCT(BlueprintType)
struct FComputerFileRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category="Computer|State")
    TArray<FString> AnswerTexts;
};
