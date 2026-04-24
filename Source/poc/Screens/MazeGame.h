#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"


class FMazeGame
{
public:
	enum class EDirection : uint8
	{
		Up,
		Right,
		Down,
		Left
	};

	FMazeGame();

	void Reset(float InRemapIntervalSeconds = 5.f);
	void Tick(float DeltaSeconds);
	bool HandleKey(const FKey& Key);
	void ForceComplete();

	bool IsCompleted() const { return bCompleted; }
	float GetSecondsUntilRemap() const { return FMath::Max(0.f, RemapCountdown); }

	FString BuildControlsText() const;
	FString BuildGridText() const;
	FString BuildRenderText() const;

private:
	// Time till keys get remapped
	static constexpr float DefaultRemapIntervalSeconds = 5.f;
	float RemapIntervalSeconds = DefaultRemapIntervalSeconds;
	float RemapCountdown = DefaultRemapIntervalSeconds;

	bool bCompleted = false;
	TArray<FString> MazeRows;
	FIntPoint PlayerPos = FIntPoint::ZeroValue;
	FIntPoint ExitPos = FIntPoint::ZeroValue;
	
	TArray<EDirection> KeyGroupMap;

	void RandomizeControls();
	bool KeyToDirection(const FKey& Key, EDirection& OutDirection) const;
	void Move(EDirection Direction);
	FString DirectionToString(EDirection Direction) const;
};
