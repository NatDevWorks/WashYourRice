#include "poc/GameFlow/NightScenarioBase.h"

#include "poc/ElapsedTimeCounter.h"
#include "poc/BryceCharacter.h"

void UNightScenarioBase::InitializeScenario(UWorld* InWorld, ABryceCharacter* InPlayer, UElapsedTimeCounter* InTimeCounter)
{
	World = InWorld;
	Player = InPlayer;
	TimeCounter = InTimeCounter;
}

void UNightScenarioBase::ShutdownScenario()
{

}
