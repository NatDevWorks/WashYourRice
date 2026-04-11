#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrosshairWidget.generated.h"

class AActor;
class UImage;
class UTexture2D;

UCLASS()
class POC_API UCrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crosshair")
	UTexture2D* CrosshairTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crosshair")
	FVector2D   CrosshairSize = FVector2D(32.f, 32.f);

	// directional indicator that points toward the nearest active enemy
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy Indicator")
	UTexture2D* EnemyIndicatorTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy Indicator")
	FVector2D EnemyIndicatorSize = FVector2D(28.f, 28.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy Indicator", meta=(ClampMin="0.0"))
	float EnemyIndicatorDistance = 80.0f;

	// add an offset if the source image "forward" is not up
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy Indicator")
	float EnemyIndicatorAngleOffsetDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Performance", meta=(ClampMin="0.01"))
	float EnemyIndicatorUpdateIntervalSeconds = 0.05f;

	float EnemyIndicatorAccumSeconds = 0.f;

protected:
	UPROPERTY(meta=(BindWidget))
	UImage* CrosshairImage = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UImage* EnemyIndicatorImage = nullptr;

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	void ApplyBrush();
	void UpdateDirectionalEnemyIndicator();
	AActor* FindNearestEnemy() const;
public:
	UFUNCTION(BlueprintCallable) void SetCrosshairVisible(bool bVisible);
};
