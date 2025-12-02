//IC-SC.cpp
#include "SanityComponent.h"
#include "TimerManager.h"
#include "Engine/World.h" //Engine.h

USanityComponent::USanityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	MaxSanity = 100.f;
	CurrentSanity = MaxSanity;
	PassiveDrainPerSecond = 0.f;

	ShakenThreshold = 0.75f;
	UnstableThreshold = 0.45f;
	BrokenThreshold = 0.15f;

	BaseHallucinationInterval = 8.0f; //avg interval in stable state

	CurrentState = ESanityState::Stable;
	bPersistentDrainActive = false;
	ActiveDrainPerSecond = 0.f;
}

void USanityComponent::BeginPlay()
{
	Super::BeginPlay();

	//ensure sane bounds
	CurrentSanity = FMath::Clamp(CurrentSanity, 0.f, MaxSanity);
	UpdateState();

	//hallucination timer
	ScheduleNextHallucination();
}

void USanityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	//consitant drain if active
	if (bPersistentDrainActive)
	{
		const float TotalDrain = PassiveDrainPerSecond + ActiveDrainPerSecond;
		if (!FMath::IsNearlyZero(TotalDrain))
		{
			ApplySanityDelta(-TotalDrain * DeltaTime);
		}
	}
}

void USanityComponent::ApplySanityDelta(float Delta)
{
	const float Old = CurrentSanity;
	CurrentSanity = FMath::Clamp(CurrentSanity + Delta, 0.f, MaxSanity);

	if (!FMath::IsNearlyEqual(Old, CurrentSanity))
	{
		OnSanityChanged.Broadcast(CurrentSanity);
		UpdateState();
	}
}

void USanityComponent::SetPersistentDrainActive(bool bActive, float DrainPerSecond)
{
	bPersistentDrainActive = bActive;
	if (DrainPerSecond > 0.f)
	{
		ActiveDrainPerSecond = DrainPerSecond;
	}
}

void USanityComponent::UpdateState()
{
	const float frac = GetSanityFraction();
	ESanityState NewState = ESanityState::Stable;

	if (frac <= BrokenThreshold)
	{
		NewState = ESanityState::Broken;
	}
	else if (frac <= UnstableThreshold)
	{
		NewState = ESanityState::Unstable;
	}
	else if (frac <= ShakenThreshold)
	{
		NewState = ESanityState::Shaken;
	}
	else
	{
		NewState = ESanityState::Stable;
	}

	if (NewState != CurrentState)
	{
		CurrentState = NewState;
		OnSanityStateChanged.Broadcast(CurrentState);

		//broken/unstable-> more freq hallucinations
		ScheduleNextHallucination();
	}
}

void USanityComponent::ScheduleNextHallucination()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	//cancel timer
	World->GetTimerManager().ClearTimer(HallucinationTimerHandle);

	//multiplier deps on players state
	float Mult = 1.f;
	switch (CurrentState)
	{
	case ESanityState::Stable:   Mult = 1.0f; break;
	case ESanityState::Shaken:   Mult = 0.7f; break;
	case ESanityState::Unstable: Mult = 0.45f; break;
	case ESanityState::Broken:   Mult = 0.2f; break;
	}

	float NextInterval = FMath::Max(0.25f, BaseHallucinationInterval * Mult);
	World->GetTimerManager().SetTimer(HallucinationTimerHandle, this, &USanityComponent::MaybeTriggerHallucination, NextInterval, false);
}

void USanityComponent::MaybeTriggerHallucination()
{
	float Chance = 0.0f;
	switch (CurrentState)
	{
	case ESanityState::Stable:   Chance = 0.0f; break;
	case ESanityState::Shaken:   Chance = 0.3f; break;
	case ESanityState::Unstable: Chance = 0.6f; break;
	case ESanityState::Broken:   Chance = 0.95f; break;
	}

	//randomly apply a small bit of sanity loss
	if (FMath::FRand() <= Chance)
	{
		//small negatives to sanity
		float Jitter = FMath::FRandRange(-1.5f, -5.0f);
		ApplySanityDelta(Jitter);
		
		OnHallucinationTriggered.Broadcast();
		
	}

	//check
	ScheduleNextHallucination();
}
float USanityComponent::GetSanityFraction() const
{
	if (FMath::IsNearlyZero(MaxSanity))
	{
		return 0.f;
	}
	return CurrentSanity / MaxSanity;
}