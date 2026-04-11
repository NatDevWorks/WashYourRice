
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableZone.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UUserWidget;
class APlayerController;
class UComputerWidget;
class UServerWidget;

UENUM(BlueprintType)
enum class EInteractableZoneType : uint8
{
	Computer UMETA(DisplayName="Computer"),
	BedRest  UMETA(DisplayName="Bed Rest"),
	Server   UMETA(DisplayName="Server"),
	WindowBarricade UMETA(DisplayName="Window Barricade"),
	Door UMETA(DisplayName="Door")
};

UCLASS()
class POC_API AInteractableZone : public AActor
{
	GENERATED_BODY()

public:
	AInteractableZone();

	/**
	 * highlight zone stuff
	 * @param bHighlighted show highlight? true or false
	 * @param OverrideColor if bUseOverrideColor=true, use this color; otherwise use DefaultHighlightColor
	 * @param bUseOverrideColor override
	 */
	UFUNCTION(BlueprintCallable, Category="Highlight")
	void SetHighlighted(bool bHighlighted, const FLinearColor& OverrideColor, bool bUseOverrideColor);
	
	UFUNCTION(BlueprintCallable, Category="Highlight")
	void SetHighlightedSimple(bool bHighlighted);

	UFUNCTION(BlueprintCallable, Category="Window")
	void SetWindowBarricadeActive(bool bActive);

	UFUNCTION(BlueprintPure, Category="Window")
	bool IsWindowBarricadeActive() const { return bWindowBarricadeActive; }

	UFUNCTION(BlueprintPure, Category="Zone")
	EInteractableZoneType GetZoneType() const { return ZoneType; }

	UFUNCTION(BlueprintCallable, Category="Tutorial")
	void RefreshTutorialPresentation();

protected:
	UPROPERTY(VisibleAnywhere) UBoxComponent*        TriggerBox;
	UPROPERTY(VisibleAnywhere, Category="Highlight")
	UBoxComponent* HighlightBox;

	UPROPERTY(VisibleAnywhere) UTextRenderComponent* PromptText;
	UPROPERTY(VisibleAnywhere) UTextRenderComponent* TutorialLabelText;
	// default
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Highlight")
	FLinearColor DefaultHighlightColor = FLinearColor(0.f, 1.f, 0.f, 1.f);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Highlight")
	bool bAllowHighlight = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UComputerWidget> ComputerWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UServerWidget> ServerWidgetClass;

	// zone
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zone")
	EInteractableZoneType ZoneType = EInteractableZoneType::Computer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText TutorialZoneLabel;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bed Rest", meta=(ClampMin="0.0"))
	float BedRecoverMinPerSecond = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bed Rest", meta=(ClampMin="0.0"))
	float BedRecoverMaxPerSecond = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bed Rest", meta=(ClampMin="0.05"))
	float BedRecoverTickIntervalSeconds = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FName DoorRequiredItemId = TEXT("bowl_of_rice");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FText DoorRequiredItemDisplayName = FText::FromString(TEXT("Bowl of Rice"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FName DoorDestinationMapName = TEXT("EndingScene");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin="1"))
	int32 DoorRequiredNightNumber = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	bool bConsumeDoorRequiredItemOnUse = false;

	UPROPERTY()
	TObjectPtr<UComputerWidget> ActiveWidget = nullptr;

	UPROPERTY()
	TObjectPtr<UServerWidget> ActiveServerWidget = nullptr;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
					  int32 OtherBodyIndex);

	UFUNCTION() void OnInteract();

	void OpenUI(APlayerController* PC);
	void CloseUI(APlayerController* PC);
	void OpenServerUI(APlayerController* PC);
	void CloseServerUI(APlayerController* PC);
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
private:
	void ApplyHighlightVisuals(bool bHighlighted, const FLinearColor& Color);

	void HandleComputerClosed();
	void HandleServerClosed();
	void HandleAnswerValidated(bool bCorrect);
	void HandleForceCloseComputer();
	void RefreshPromptText(const class ABryceCharacter* Bryce = nullptr);
	bool ShouldShowPromptForPlayer(const class ABryceCharacter* Bryce) const;
	FText GetTutorialZoneLabelText() const;

	bool bIsHighlighted = false;
	bool bWindowBarricadeActive = false;
	
#if WITH_DEV_AUTOMATION_TESTS
public:
	void Test_OpenUI(APlayerController* PC) { OpenUI(PC); }
	void Test_CloseUI(APlayerController* PC) { CloseUI(PC); }
	bool Test_IsUIOpen() const { return ActiveWidget != nullptr; }
#endif
};