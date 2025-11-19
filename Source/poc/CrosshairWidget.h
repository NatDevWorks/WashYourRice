#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrosshairWidget.generated.h"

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

protected:
	UPROPERTY(meta=(BindWidget))
	UImage* CrosshairImage = nullptr;

	virtual void NativeConstruct() override;
	void ApplyBrush();
public:
	UFUNCTION(BlueprintCallable) void SetCrosshairVisible(bool bVisible);
};
