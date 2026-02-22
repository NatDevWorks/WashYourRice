#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/WorldSubsystem.h"
#include "ElapsedTimeCounter.generated.h"

class UCanvasPanel;
class UTextBlock;

UCLASS()
class POC_API UNightClockOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	void SetClockText(const FString& InClockText);

private:
	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY()
	TObjectPtr<UTextBlock> ClockText = nullptr;
};

DECLARE_MULTICAST_DELEGATE_FourParams(FOnNightTimeUpdated, float, float , int32 , int32 );
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnNightHourChanged, int32 , int32 );
DECLARE_MULTICAST_DELEGATE(FOnNightCompleted);

UCLASS()
class POC_API UElapsedTimeCounter : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	
	// Functions to get hour or minute
	int32 GetCurrentMinute() const;
	int32 GetCurrentHour() const;

	// How many real seconds will it take to reach NightEndHour
	UPROPERTY(EditAnywhere, Category="Time Counter")
<<<<<<< HEAD
	float NightLengthSeconds = 60.f;
=======
	float NightLengthSeconds = 900.f;
>>>>>>> tutorial-safety

	// The hour for the round to end in 24 hour terms
	UPROPERTY(EditAnywhere, Category="Time Counter")
	int32 NightEndHour = 6;

	// The hour the round starts on in 24 hour terms
	UPROPERTY(EditAnywhere, Category="Time Counter")
	int32 StartHour24 = 0;

	// Should timer start the moment you load in
	UPROPERTY(EditAnywhere, Category="Time Counter")
	bool AutoStart = false;

	// Should the timer loop and start over the moment it hits the set time above
	UPROPERTY(EditAnywhere, Category="Time Counter")
	bool LoopNight = false;

	// Show or hide clock
	UPROPERTY(EditAnywhere, Category="Time Counter")
	bool ShowClockOverlay = true;

	// Straight forward
	void StartCounter();
	void PauseCounter();
	void ResumeCounter();
	void ResetCounter(bool StartAfterReset = false);
	
	// Manually add or remove time in seconds (real)
	void AddElapsedSeconds(float SecondsToAdd);
	
	// Manually add or remove time in minutes (game)
	void AddInGameMinutes(float InGameMinutes);
	float InGameMinutesToRealTime(float InGameMinutes) const;
	
	// Get progress from how much of the night has been used from 0 -> 1. 
	float GetProgress() const;
	
	// Get the remaining real world seconds
	float GetRemainingSeconds() const;
	
	// Return the clock as a string
	FString GetCurrentClockLabel() const;
	
	int32 GetCurrentHourIndex() const;
	bool IsRunning() const { return Running; }
	bool IsCompleted() const { return Completed; }

	// NightFlowSubsystem controls when the clock is active (e.g., only during night maps).
	void SetEnabledForNight(bool bEnable, bool bReset = false);
	bool IsEnabledForNight() const { return bEnabledForNight; }
	
	// Fully stop the counter (does not broadcast completion).
	void StopCounter();

	// Stuff for when a proper night tracking system is put in place
	void StartNextNight();
	FOnNightTimeUpdated OnNightTimeUpdated;
	FOnNightHourChanged OnNightHourChanged;
	FOnNightCompleted OnNightCompleted;

private:
	float ElapsedSeconds = 0.f;
	bool Running = false;
	bool Completed = false;
	bool bEnabledForNight = false;
	int32 LastHourIndex = INDEX_NONE;

	UPROPERTY()
	TObjectPtr<UNightClockOverlayWidget> ClockOverlayWidget = nullptr;

	void BroadcastUpdate();
	void HandleNightCompleted();

	int32 ResolveHourIndex(float InElapsedSeconds) const;
	int32 ResolveHour24(int32 HourIndex) const;
	void GetCurrentClockTime(int32& OutHour24, int32& OutMinute) const;

	void EnsureClockOverlayWidget();
	void RemoveClockOverlayWidget();
	void UpdateClockOverlayText();
};

// Example code, I also left in my testing code in BryceCharacter.cpp towards the bottom 
/*
 
UElapsedTimeCounter* <ClassName>::GetTimeCounter() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetSubsystem<UElapsedTimeCounter>();
	}
	return nullptr;
}

if (UElapsedTimeCounter* Time = GetTimeCounter())
{
	if (Time->GetCurrentHour() == 2 && Time->GetCurrentMinute() == 5)
	{
		// do a thing at 2:05 AM
	}
}

*/