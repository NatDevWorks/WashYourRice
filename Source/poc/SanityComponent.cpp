
#include "SanityComponent.h"
#include "poc/UI/UIResponsiveUtils.h"
#include "poc/BryceCharacter.h"
#include "Blueprint/UserWidget.h"
#include "HallucinationWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "poc/Audio/PocAudioUtils.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USanityComponent::USanityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	MaxSanity = 100.f;
	CurrentSanity = MaxSanity;
	PassiveDrainPerSecond = 0.f;

	ShakenThreshold = 0.75f;
	UnstableThreshold = 0.45f;
	BrokenThreshold = 0.15f;

	BaseHallucinationInterval = 8.0f; // legacy

	CurrentState = ESanityState::Stable;
	bPersistentDrainActive = false;
	ActiveDrainPerSecond = 0.f;

	bHallucinationsEnabled = true;
	ActiveHallucinationTierIndex = INDEX_NONE;

	// Default tier at 50% sanity. Populate the lists in the editor/blueprint.
	if (HallucinationTiers.Num() == 0)
	{
		FHallucinationTier Tier;
		Tier.TriggerAtOrBelowSanityFraction = 0.5f;
		Tier.TriggerChancePerAttempt = 0.5f;
		Tier.MinSecondsBetweenAttempts = 8.0f;
		Tier.MaxSecondsBetweenAttempts = 16.0f;
		Tier.AuditoryRollProbability = 0.5f;
		HallucinationTiers.Add(Tier);
	}
}

void USanityComponent::BeginPlay()
{
	Super::BeginPlay();

	// ensure sane bounds
	CurrentSanity = FMath::Clamp(CurrentSanity, 0.f, MaxSanity);
	UpdateState();

	// schedule hallucinations if tier is active
	ActiveHallucinationTierIndex = FindBestHallucinationTierIndex(GetSanityFraction());
	ScheduleNextHallucination();
}

void USanityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// consistent drain if active
	if (bPersistentDrainActive)
	{
		const float TotalDrain = PassiveDrainPerSecond + ActiveDrainPerSecond;
		if (!FMath::IsNearlyZero(TotalDrain))
		{
			ApplySanityDelta(-TotalDrain * DeltaTime);
		}
	}

	// resting regen (bed)
	if (bRestingActive && RestRecoverTickIntervalSeconds > 0.f)
	{
		RestRecoverAccumSeconds += DeltaTime;
		const float Interval = FMath::Max(0.01f, RestRecoverTickIntervalSeconds);
		while (RestRecoverAccumSeconds >= Interval)
		{
			RestRecoverAccumSeconds -= Interval;
			const float MinRate = FMath::Max(0.f, RestRecoverMinPerSecond);
			const float MaxRate = FMath::Max(MinRate, RestRecoverMaxPerSecond);
			const float Rate = FMath::FRandRange(MinRate, MaxRate);
			ApplySanityDelta(Rate * Interval);
		}
	}
}

void USanityComponent::ApplySanityDelta(float Delta)
{
	if (Delta < 0.0f)
	{
		if (const ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwner()))
		{
			if (Bryce->IsGodModeEnabled() || Bryce->IsSanityDrainSuppressed())
			{
				return;
			}
		}
	}

	const float Old = CurrentSanity;
	CurrentSanity = FMath::Clamp(CurrentSanity + Delta, 0.f, MaxSanity);

	if (!FMath::IsNearlyEqual(Old, CurrentSanity))
	{
		OnSanityChanged.Broadcast(CurrentSanity);
		UpdateState();

		// sanity changes can cross hallucination tier boundaries without changing state
		const int32 NewTierIdx = FindBestHallucinationTierIndex(GetSanityFraction());
		if (NewTierIdx != ActiveHallucinationTierIndex)
		{
			ActiveHallucinationTierIndex = NewTierIdx;
			ScheduleNextHallucination();

			// if we climbed above all tiers, clear any active overlay
			if (ActiveHallucinationTierIndex == INDEX_NONE)
			{
				ClearActiveVisual();
			}
		}
	}
}

void USanityComponent::SetPersistentDrainActive(bool bActive, float DrainPerSecond)
{
	bPersistentDrainActive = bActive;

	if (!bActive)
	{
		ActiveDrainPerSecond = 0.f;
		return;
	}

	ActiveDrainPerSecond = FMath::Max(0.f, DrainPerSecond);
}

void USanityComponent::SetRestingActive(bool bActive, float MinRecoverPerSecond, float MaxRecoverPerSecond, float TickIntervalSeconds)
{
	bRestingActive = bActive;
	if (bRestingActive)
	{
		RestRecoverMinPerSecond = FMath::Max(0.f, MinRecoverPerSecond);
		RestRecoverMaxPerSecond = FMath::Max(RestRecoverMinPerSecond, MaxRecoverPerSecond);
		RestRecoverTickIntervalSeconds = FMath::Max(0.01f, TickIntervalSeconds);
		RestRecoverAccumSeconds = 0.f;
	}
	else
	{
		RestRecoverAccumSeconds = 0.f;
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
	}
}

int32 USanityComponent::FindBestHallucinationTierIndex(float SanityFrac) const
{
	if (!bHallucinationsEnabled)
	{
		return INDEX_NONE;
	}

	int32 BestIdx = INDEX_NONE;
	float BestThreshold = 0.f;

	for (int32 i = 0; i < HallucinationTiers.Num(); ++i)
	{
		const float Threshold = FMath::Clamp(HallucinationTiers[i].TriggerAtOrBelowSanityFraction, 0.f, 1.f);
		if (SanityFrac <= Threshold)
		{
			if (BestIdx == INDEX_NONE || Threshold < BestThreshold)
			{
				BestIdx = i;
				BestThreshold = Threshold;
			}
		}
	}

	return BestIdx;
}

void USanityComponent::ScheduleNextHallucination()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(HallucinationTimerHandle);

	if (!bHallucinationsEnabled || ActiveHallucinationTierIndex == INDEX_NONE)
	{
		return;
	}

	if (!HallucinationTiers.IsValidIndex(ActiveHallucinationTierIndex))
	{
		ActiveHallucinationTierIndex = INDEX_NONE;
		return;
	}

	const FHallucinationTier& Tier = HallucinationTiers[ActiveHallucinationTierIndex];

	const float MinDelay = FMath::Max(0.1f, Tier.MinSecondsBetweenAttempts);
	const float MaxDelay = FMath::Max(MinDelay, Tier.MaxSecondsBetweenAttempts);
	const float NextDelay = FMath::FRandRange(MinDelay, MaxDelay);

	World->GetTimerManager().SetTimer(HallucinationTimerHandle, this, &USanityComponent::MaybeTriggerHallucination, NextDelay, false);
}

void USanityComponent::MaybeTriggerHallucination()
{
	// tier eval
	ActiveHallucinationTierIndex = FindBestHallucinationTierIndex(GetSanityFraction());

	if (!bHallucinationsEnabled || ActiveHallucinationTierIndex == INDEX_NONE)
	{
		ScheduleNextHallucination();
		return;
	}

	if (!HallucinationTiers.IsValidIndex(ActiveHallucinationTierIndex))
	{
		ActiveHallucinationTierIndex = INDEX_NONE;
		ScheduleNextHallucination();
		return;
	}

	const FHallucinationTier& Tier = HallucinationTiers[ActiveHallucinationTierIndex];

	// hallucination type roll
	if (FMath::FRand() <= FMath::Clamp(Tier.TriggerChancePerAttempt, 0.f, 1.f))
	{
		TriggerRandomHallucinationFromTier(Tier);
		OnHallucinationTriggered.Broadcast();
	}

	ScheduleNextHallucination();
}

void USanityComponent::ClearActiveVisual()
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(ActiveVisualRemoveTimerHandle);
	}

	if (ActiveVisualWidget.IsValid())
	{
		ActiveVisualWidget->RemoveFromParent();
	}

	ActiveVisualWidget = nullptr;
}

void USanityComponent::TriggerRandomHallucinationFromTier(const FHallucinationTier& Tier)
{
	// determine availability
	const bool bHasAudio = Tier.Auditory.Num() > 0;
	const bool bHasVisual = (Tier.Visual.Num() > 0) || (HallucinationWidgetClass != nullptr);

	if (!bHasAudio && !bHasVisual)
	{
		return;
	}

	bool bChooseAudio = false;
	if (bHasAudio && !bHasVisual)
	{
		bChooseAudio = true;
	}
	else if (!bHasAudio && bHasVisual)
	{
		bChooseAudio = false;
	}
	else
	{
		bChooseAudio = (FMath::FRand() < FMath::Clamp(Tier.AuditoryRollProbability, 0.f, 1.f));
	}

	if (bChooseAudio)
	{
		PlayRandomAuditoryHallucination(Tier);
	}
	else
	{
		PlayRandomVisualHallucination(Tier);
	}
}

void USanityComponent::PlayRandomAuditoryHallucination(const FHallucinationTier& Tier)
{
	if (Tier.Auditory.Num() <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const int32 Idx = FMath::RandRange(0, Tier.Auditory.Num() - 1);
	const FHallucinationAudioEntry& Entry = Tier.Auditory[Idx];
	if (!Entry.Sound)
	{
		return;
	}

	if (PocAudioUtils::IsMasterVolumeMuted())
	{
		return;
	}

	const float Vol = PocAudioUtils::ScaleByMasterVolume(Entry.VolumeMultiplier);
	const float Pitch = FMath::Clamp(Entry.PitchMultiplier, 0.25f, 4.0f);

	if (Entry.bPlay2D)
	{
		UGameplayStatics::PlaySound2D(World, Entry.Sound, Vol, Pitch);
	}
	else
	{
		const AActor* OwnerActor = GetOwner();
		const FVector BaseLoc = OwnerActor ? OwnerActor->GetActorLocation() : FVector::ZeroVector;
		const float Radius = FMath::Max(0.f, Entry.SpatialRadius);
		const FVector Offset = FMath::VRand() * FMath::FRandRange(0.f, Radius);
		UGameplayStatics::PlaySoundAtLocation(World, Entry.Sound, BaseLoc + Offset, Vol, Pitch);
	}
}

void USanityComponent::PlayRandomVisualHallucination(const FHallucinationTier& Tier)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// pick entry
	FHallucinationVisualEntry Entry;
	bool bHasEntry = false;

	if (Tier.Visual.Num() > 0)
	{
		const int32 Idx = FMath::RandRange(0, Tier.Visual.Num() - 1);
		Entry = Tier.Visual[Idx];
		bHasEntry = (Entry.WidgetClass != nullptr);
	}

	if (!bHasEntry)
	{
		Entry.WidgetClass = HallucinationWidgetClass;
		Entry.DurationSeconds = 1.5f;
		Entry.ZOrder = 200;
		bHasEntry = (Entry.WidgetClass != nullptr);
	}

	if (!bHasEntry)
	{
		return;
	}

	ClearActiveVisual();

	UUserWidget* Widget = CreateWidget<UUserWidget>(PC, Entry.WidgetClass);
	if (!Widget)
	{
		return;
	}

	ActiveVisualWidget = Widget;
	PocUIResponsive::ApplyUniformRootScale(Widget, FVector2D(1920.f, 1080.f), 0.72f, 1.0f);
	
	if (UHallucinationWidget* HW = Cast<UHallucinationWidget>(Widget))
	{
		HW->ShowForDuration(Entry.DurationSeconds);

		// weak ptr management
		UWorld* World = GetWorld();
		if (World && Entry.DurationSeconds > 0.f)
		{
			World->GetTimerManager().SetTimer(ActiveVisualRemoveTimerHandle, this, &USanityComponent::ClearActiveVisual, Entry.DurationSeconds + 0.05f, false);
		}
		return;
	}

	// widget behavior
	Widget->AddToViewport(Entry.ZOrder);
	Widget->SetVisibility(ESlateVisibility::Visible);

	UWorld* World = GetWorld();
	if (World && Entry.DurationSeconds > 0.f)
	{
		World->GetTimerManager().SetTimer(ActiveVisualRemoveTimerHandle, this, &USanityComponent::ClearActiveVisual, Entry.DurationSeconds, false);
	}
}

APlayerController* USanityComponent::GetOwningPlayerController() const
{
	if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
	{
		return Cast<APlayerController>(PawnOwner->GetController());
	}

	// fallback to player 0
	if (UWorld* World = GetWorld())
	{
		return UGameplayStatics::GetPlayerController(World, 0);
	}

	return nullptr;
}

void USanityComponent::ForceVisualHallucination(float DurationSeconds)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	UClass* WidgetClass = HallucinationWidgetClass;
	if (!WidgetClass && HallucinationTiers.Num() > 0)
	{
		for (const FHallucinationTier& Tier : HallucinationTiers)
		{
			for (const FHallucinationVisualEntry& V : Tier.Visual)
			{
				if (V.WidgetClass) { WidgetClass = V.WidgetClass; break; }
			}
			if (WidgetClass) break;
		}
	}
	if (!WidgetClass) return;

	ClearActiveVisual();

	UUserWidget* Widget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (!Widget) return;

	ActiveVisualWidget = Widget;
	PocUIResponsive::ApplyUniformRootScale(Widget, FVector2D(1920.f, 1080.f), 0.72f, 1.0f);

	if (UHallucinationWidget* HW = Cast<UHallucinationWidget>(Widget))
	{
		HW->ShowForDuration(DurationSeconds);
		UWorld* World = GetWorld();
		if (World && DurationSeconds > 0.f)
		{
			World->GetTimerManager().SetTimer(
				ActiveVisualRemoveTimerHandle, this,
				&USanityComponent::ClearActiveVisual,
				DurationSeconds + 0.05f, false);
		}
		return;
	}

	Widget->AddToViewport(200);
	UWorld* World = GetWorld();
	if (World && DurationSeconds > 0.f)
	{
		World->GetTimerManager().SetTimer(
			ActiveVisualRemoveTimerHandle, this,
			&USanityComponent::ClearActiveVisual,
			DurationSeconds, false);
	}
}
