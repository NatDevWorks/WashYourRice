//IC-SC.h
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
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHallucinationTriggered);  

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class POC_API USanityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USanityComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	//current sanity val
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float CurrentSanity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float MaxSanity;

	//drain per sec when drain is active
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity")
	float PassiveDrainPerSecond;

	//thresholds for states
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float ShakenThreshold;   // ~0.75

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float UnstableThreshold; // ~0.45

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Thresholds")
	float BrokenThreshold;   // ~0.15

	//base interval for hallucination attempts
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|Hallucinations")
	float BaseHallucinationInterval;

	//UI widget classes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<class UUserWidget> SanityWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sanity|UI")
	TSubclassOf<class UUserWidget> HallucinationWidgetClass;

	//events
	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityChanged OnSanityChanged;

	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnSanityStateChanged OnSanityStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Sanity|Events")
	FOnHallucinationTriggered OnHallucinationTriggered;

	//modify sanity by delta
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void ApplySanityDelta(float Delta);

	//enable/disable persistent drain
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void SetPersistentDrainActive(bool bActive, float DrainPerSecond = 0.f);
	
	UFUNCTION(BlueprintCallable, Category="Sanity")
	void SetRestingActive(bool bActive, float MinRecoverPerSecond = 0.f, float MaxRecoverPerSecond = 0.f, float TickIntervalSeconds = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Sanity")	bool IsRestingActive() const { return bRestingActive; }


	//get current state
	UFUNCTION(BlueprintCallable, Category="Sanity")
	ESanityState GetSanityState() const { return CurrentState; }

	UFUNCTION(BlueprintCallable, Category="Sanity")
	float GetSanityFraction() const { return MaxSanity > 0.f ? (CurrentSanity / MaxSanity) : 0.f; }

protected:
	//current state
	UPROPERTY(BlueprintReadOnly, Category="Sanity")
	ESanityState CurrentState;

	//is persistent drain is active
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


	//additional drain per sec persistent drain is up
	UPROPERTY()
	float ActiveDrainPerSecond;

	//timer handle for hallucinations
	//UPROPERTY()
	FTimerHandle HallucinationTimerHandle;

	//update current state based on sanity val
	//UFUNCTION()
	void UpdateState();

	//attempt to trigger a hallucination based on state
	UFUNCTION()
	void MaybeTriggerHallucination();

	//schedule next hallucination attempt
	//UFUNCTION()
	void ScheduleNextHallucination();
};