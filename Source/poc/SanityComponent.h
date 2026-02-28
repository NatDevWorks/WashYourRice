//IC-SC.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SanityComponent.generated.h"

class USoundBase;
class UUserWidget;
class UHallucinationWidget;

UENUM(BlueprintType)
enum class ESanityState : uint8
{
	Stable    UMETA(DisplayName="Stable"),
	Shaken    UMETA(DisplayName="Shaken"),
	Unstable  UMETA(DisplayName="Unstable"),
	Broken    UMETA(DisplayName="Broken")
};

// ------------------------------
// Hallucination Data (Scalable)
// ------------------------------

USTRUCT(BlueprintType)
struct FHallucinationAudioEntry
{
	GENERATED_BODY()

	// Sound to play for this hallucination
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.0"))
	float VolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.25", ClampMax="4.0"))
	float PitchMultiplier = 1.0f;

	// If true, plays as 2D (non-positional). If false, plays near the player.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	bool bPlay2D = true;

	// Only used if bPlay2D is false.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(EditCondition="!bPlay2D", ClampMin="0.0"))
	float SpatialRadius = 300.0f;
};

USTRUCT(BlueprintType)
struct FHallucinationVisualEntry
{
	GENERATED_BODY()

	// Widget to display (overlay, vignette, image, etc.)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	TSubclassOf<UUserWidget> WidgetClass;

	// How long the visual stays on screen
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.0"))
	float DurationSeconds = 1.5f;

	// Widget ZOrder when added to viewport (ignored if the widget handles its own viewport)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	int32 ZOrder = 200;
};

USTRUCT(BlueprintType)
struct FHallucinationTier
{
	GENERATED_BODY()

	// Tier becomes active when sanity fraction is <= this value. (0.5 = 50%)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TriggerAtOrBelowSanityFraction = 0.5f;

	// On each attempt, chance to actually play a hallucination.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TriggerChancePerAttempt = 0.5f;

	// Random delay range between attempts while this tier is active.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.1"))
	float MinSecondsBetweenAttempts = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.1"))
	float MaxSecondsBetweenAttempts = 16.0f;

	// First roll: probability of choosing Auditory vs Visual (0.5 = 50/50)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AuditoryRollProbability = 0.5f;

	// Second roll: pick a random entry from these lists
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	TArray<FHallucinationAudioEntry> Auditory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hallucination")
	TArray<FHallucinationVisualEntry> Visual;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSanityChanged, float, NewSanity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSanityStateChanged, ESanityState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHallucinationTriggered);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class POC_API USanityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USanityComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// current sanity val
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float CurrentSanity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float MaxSanity;

	// drain per sec when drain is active
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float PassiveDrainPerSecond;

	// thresholds for states
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float ShakenThreshold;   // ~0.75

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float UnstableThreshold; // ~0.45

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float BrokenThreshold;   // ~0.15

	// (Legacy) kept for compatibility; tier settings now control attempt intervals.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Hallucinations")
	float BaseHallucinationInterval;

	// enable/disable hallucination system
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Hallucinations")
	bool bHallucinationsEnabled = true;

	// scalable hallucination configuration, can add more tiers for diff sanity percentage
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Hallucinations")
	TArray<FHallucinationTier> HallucinationTiers;

	// UI widget classes 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<UUserWidget> SanityWidgetClass;
	// visual wbp fallback
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<UUserWidget> HallucinationWidgetClass;

	// events
	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityChanged OnSanityChanged;

	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityStateChanged OnSanityStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnHallucinationTriggered OnHallucinationTriggered;

	// modify sanity by delta
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void ApplySanityDelta(float Delta);

	// enable/disable persistent drain
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void SetPersistentDrainActive(bool bActive, float DrainPerSecond = 0.f);

	UFUNCTION(BlueprintCallable, Category="Sanity")
	void SetRestingActive(bool bActive, float MinRecoverPerSecond = 0.f, float MaxRecoverPerSecond = 0.f, float TickIntervalSeconds = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Sanity")	bool IsRestingActive() const { return bRestingActive; }

	// get current state
	UFUNCTION(BlueprintCallable, Category="Sanity")
	ESanityState GetSanityState() const { return CurrentState; }

	UFUNCTION(BlueprintCallable, Category="Sanity")
	float GetSanityFraction() const { return MaxSanity > 0.f ? (CurrentSanity / MaxSanity) : 0.f; }

	UFUNCTION(BlueprintCallable, Category="Sanity|Hallucinations")
	void ForceVisualHallucination(float DurationSeconds = 1.5f);

protected:
	// current state
	UPROPERTY(BlueprintReadOnly, Category="Sanity")
	ESanityState CurrentState;

	// is persistent drain active
	UPROPERTY()
	bool bPersistentDrainActive;

	// bed resting regen
	UPROPERTY()
	bool bRestingActive = false;

	UPROPERTY()
	float RestRecoverMinPerSecond = 0.f;

	UPROPERTY()
	float RestRecoverMaxPerSecond = 0.f;

	UPROPERTY()
	float RestRecoverTickIntervalSeconds = 1.0f;

	UPROPERTY()
	float RestRecoverAccumSeconds = 0.f;

	// additional drain per sec persistent drain is up
	UPROPERTY()
	float ActiveDrainPerSecond;

	// timer handle for hallucination attempts
	FTimerHandle HallucinationTimerHandle;

	// track the currently active tier (INDEX_NONE if none)
	UPROPERTY(Transient)
	int32 ActiveHallucinationTierIndex = INDEX_NONE;

	// visual hallucination tracking so we don't stack overlays
	UPROPERTY(Transient)
	TWeakObjectPtr<UUserWidget> ActiveVisualWidget;

	FTimerHandle ActiveVisualRemoveTimerHandle;

	// update current state based on sanity val
	void UpdateState();

	// attempt to trigger a hallucination based on active tier
	UFUNCTION()
	void MaybeTriggerHallucination();

	// schedule next hallucination attempt
	void ScheduleNextHallucination();
	
	int32 FindBestHallucinationTierIndex(float SanityFrac) const;
	void ClearActiveVisual();
	void TriggerRandomHallucinationFromTier(const FHallucinationTier& Tier);
	void PlayRandomAuditoryHallucination(const FHallucinationTier& Tier);
	void PlayRandomVisualHallucination(const FHallucinationTier& Tier);
	APlayerController* GetOwningPlayerController() const;
};
