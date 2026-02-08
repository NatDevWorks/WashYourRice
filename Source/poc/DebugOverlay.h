#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DebugOverlay.generated.h"

UCLASS()
class POC_API UDebugOverlay : public UActorComponent
{
	GENERATED_BODY()

public:
	UDebugOverlay();

	void SetDevModeEnabled(bool bEnabled);
	void SetOverlayEnabled(bool bEnabled);
	bool IsOverlayEnabled() const { return bOverlayEnabled; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void DrawLine(int32 LineIndex, const FString& Text, const FColor& Color) const;
	void ClearOverlayLines() const;

	bool bOverlayEnabled = false;
	bool bDevModeEnabled = false;
	float SmoothedFPS = 60.0f;

	static constexpr int32 BaseMessageKey = 9200;
	static constexpr int32 MaxOverlayLines = 16;

};
