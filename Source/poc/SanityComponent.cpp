// SanityComponent.cpp
#include "SanityComponent.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"

USanityComponent::USanityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	MaxSanity = 100.f;
	CurrentSanity = MaxSanity;
	PassiveDrainPerSecond = 0.f;

	ShakenThreshold = 0.75f;
	UnstableThreshold = 0.45f;
	BrokenThreshold = 0.15f;

	BaseHallucinationInterval = 8.0f; // seconds between checks at Stable

	CurrentState = ESanityState::Stable;
	bPersistentDrainActive = false;
	ActiveDrainPerSecond = 0.f;
}

void USanityComponent::BeginPlay()
{
	Super::BeginPlay();

	// Ensure sane bounds
	CurrentSanity = FMath::Clamp(CurrentSanity, 0.f, MaxSanity);
	UpdateState();

	// start hallucination timer loop
	ScheduleNextHallucination();
}

void USanityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// apply persistent drains if active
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
		ActiveDrainPerSecond = DrainPerSecond;
}

void USanityComponent::UpdateState()
{
	const float frac = GetSanityFraction();
	ESanityState NewState = ESanityState::Stable;

	if (frac <= BrokenThreshold)
		NewState = ESanityState::Broken;
	else if (frac <= UnstableThreshold)
		NewState = ESanityState::Unstable;
	else if (frac <= ShakenThreshold)
		NewState = ESanityState::Shaken;
	else
		NewState = ESanityState::Stable;

	if (NewState != CurrentState)
	{
		CurrentState = NewState;
		OnSanityStateChanged.Broadcast(CurrentState);

		// When entering broken/unstable states, consider scheduling hallucinations more frequently
		ScheduleNextHallucination();
	}
}

void USanityComponent::ScheduleNextHallucination()
{
	// Cancel existing timer
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(HallucinationTimerHandle);

		// Determine multiplier based on current state
		float Mult = 1.f;
		switch (CurrentState)
		{
		case ESanityState::Stable: Mult = 1.0f; break;
		case ESanityState::Shaken: Mult = 0.7f; break;
		case ESanityState::Unstable: Mult = 0.45f; break;
		case ESanityState::Broken: Mult = 0.2f; break;
		}

		float Next = FMath::Max(0.25f, BaseHallucinationInterval * Mult);
		if (GetWorld())
			GetWorld()->GetTimerManager().SetTimer(HallucinationTimerHandle, this, &USanityComponent::MaybeTriggerHallucination, Next, false);
	}
}

void USanityComponent::MaybeTriggerHallucination()
{
	// The component only decides *when* to try; spawning/visualization can be handled by the owner or by widget classes
	// We'll broadcast the event by reusing OnSanityStateChanged as a cue consumer, but a better approach is to have a dedicated delegate.
	// For now: schedule next attempt and leave visual logic to owner via binding to OnSanityStateChanged and OnSanityChanged.

	// (Optionally, small random sanity delta to jitter)
	float Chance = 0.0f;
	switch (CurrentState)
	{
	case ESanityState::Stable: Chance = 0.0f; break;
	case ESanityState::Shaken: Chance = 0.3f; break;
	case ESanityState::Unstable: Chance = 0.6f; break;
	case ESanityState::Broken: Chance = 0.95f; break;
	}

	// Randomly apply a small sanity perturbation (simulating events)
	if (FMath::FRand() <= Chance)
	{
		// small random visual trigger: negative or positive tiny jitter
		float Jitter = FMath::FRandRange(-1.5f, -5.0f);
		ApplySanityDelta(Jitter);
		// Note: visual hallucination should be shown by owner widget listening to state/changed delegates
	}

	// Schedule next
	ScheduleNextHallucination();
}
