#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NightScenarioBase.generated.h"

class ABryceCharacter;
class UElapsedTimeCounter;

/**
 * Per-night logic container
 *
 * Each night should have a scenario class that:
 *  - subscribes to the night clock
 *  - schedules enemy spawns / scripted events
 *  - cleans up timers + delegates on shutdown
 */
UCLASS(Abstract, Blueprintable)
class POC_API UNightScenarioBase : public UObject
{
	GENERATED_BODY()

public:
	/** Called by the NightFlowSubsystem once the night world + player are ready. */
	virtual void InitializeScenario(UWorld* InWorld, ABryceCharacter* InPlayer, UElapsedTimeCounter* InTimeCounter);

	/** Begin the night (bind delegates, start timers, etc.). */
	virtual void StartScenario() PURE_VIRTUAL(UNightScenarioBase::StartScenario, );

	/** End the night (clear timers, unbind delegates, destroy spawned actors, etc.). */
	virtual void ShutdownScenario();

	ABryceCharacter* GetPlayer() const { return Player.Get(); }
	UWorld* GetWorldSafe() const { return World.Get(); }
	UElapsedTimeCounter* GetTimeCounter() const { return TimeCounter.Get(); }

protected:
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<ABryceCharacter> Player;
	TWeakObjectPtr<UElapsedTimeCounter> TimeCounter;
};
