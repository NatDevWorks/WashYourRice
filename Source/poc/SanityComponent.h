// SanityComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SanityComponent.generated.h"

UENUM(BlueprintType)
enum class ESanityState : uint8
{
	Stable    UMETA(DisplayName="Stable"),
	Shaken    UMETA(DisplayName="Shaken"),
	Unstable  UMETA(DisplayName="Unstable"),
	Broken    UMETA(DisplayName="Broken")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSanityChanged, float, NewSanity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSanityStateChanged, ESanityState, NewState);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class POC_API USanityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USanityComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Current sanity value (0 .. MaxSanity) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float CurrentSanity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float MaxSanity;

	/** Drain per second when a persistent drain is active (extra multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float PassiveDrainPerSecond;

	/** Thresholds (fractions of MaxSanity) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float ShakenThreshold;   // e.g., 0.75 => below 75% enters Shaken

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float UnstableThreshold; // e.g., 0.45

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float BrokenThreshold;   // e.g., 0.15

	/** How frequently to consider spawning a hallucination (base), component multiplies this by state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Hallucinations")
	float BaseHallucinationInterval;

	/** Class references for widget-based hallucination (optional) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<class UUserWidget> SanityWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<class UUserWidget> HallucinationWidgetClass;

	/** Blueprint / UI delegates */
	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityChanged OnSanityChanged;

	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityStateChanged OnSanityStateChanged;

	/** Apply a direct delta (positive restores, negative drains) */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void ApplySanityDelta(float Delta);

	/** Start/Stop a persistent drain (e.g., enemy aura or puzzle flag) */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void SetPersistentDrainActive(bool bActive, float DrainPerSecond = 0.f);

	/** Utility */
	UFUNCTION(BlueprintCallable, Category="Sanity")
	ESanityState GetSanityState() const { return CurrentState; }

protected:
	/** Internal state */
	UPROPERTY()
	ESanityState CurrentState;

	/** If true, apply PassiveDrainPerSecond in Tick */
	bool bPersistentDrainActive;

	/** Current additional drain per second from external sources (summed) */
	float ActiveDrainPerSecond;

	/** Timer used to schedule hallucination attempts */
	FTimerHandle HallucinationTimerHandle;

	/** Compute state and broadcast events as needed */
	void UpdateState();

	/** Called by timer to maybe spawn a hallucination (owner or UI should implement visuals) */
	void MaybeTriggerHallucination();

	/** Helper: fraction of sanity (0..1) */
	FORCEINLINE float GetSanityFraction() const { return (MaxSanity > 0.f) ? (CurrentSanity / MaxSanity) : 0.f; }

	/** Schedule next hallucination attempt */
	void ScheduleNextHallucination();
};
