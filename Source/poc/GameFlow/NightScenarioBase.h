#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NightScenarioBase.generated.h"

class ABryceCharacter;
class UElapsedTimeCounter;
class AInteractableZone;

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
	virtual void InitializeScenario(UWorld* InWorld, ABryceCharacter* InPlayer, UElapsedTimeCounter* InTimeCounter, int32 InNightNumber);
	
	virtual void StartScenario() PURE_VIRTUAL(UNightScenarioBase::StartScenario, );

	virtual void ShutdownScenario();

	ABryceCharacter* GetPlayer() const { return Player.Get(); }
	UWorld* GetWorldSafe() const { return World.Get(); }
	UElapsedTimeCounter* GetTimeCounter() const { return TimeCounter.Get(); }
	int32 GetScenarioNightNumber() const { return ScenarioNightNumber; }

	virtual bool HasBlockingThreat() const { return false; }
	virtual bool IsStalkerThreatActiveAtZone(const AInteractableZone* Zone) const { return false; }
	virtual bool IsStalkerWarningAtZone(const AInteractableZone* Zone) const { return false; }
	virtual bool TryBarricadeStalkerAtZone(AInteractableZone* Zone, ABryceCharacter* PlayerCharacter) { return false; }
	virtual bool DebugTriggerRiceSpillEvent() { return false; }

protected:
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<ABryceCharacter> Player;
	TWeakObjectPtr<UElapsedTimeCounter> TimeCounter;
	int32 ScenarioNightNumber = 1;
};
