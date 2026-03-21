#include "poc/GameFlow/NightScenarioBase.h"

#include "poc/ElapsedTimeCounter.h"
#include "poc/BryceCharacter.h"

void UNightScenarioBase::InitializeScenario(UWorld* InWorld, ABryceCharacter* InPlayer, UElapsedTimeCounter* InTimeCounter, int32 InNightNumber)
{
	World = InWorld;
	Player = InPlayer;
	TimeCounter = InTimeCounter;
	ScenarioNightNumber = FMath::Max(1, InNightNumber);
}

void UNightScenarioBase::ShutdownScenario()
{

}
