// FileButtonWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ComputerTypes.h"
#include "FileButtonWidget.generated.h"

class UButton;
class UTextBlock;
class UComputerWidget;

UCLASS()
class POC_API UFileButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFileButtonWidget(const FObjectInitializer& ObjectInitializer);

	void Setup(EComputerFile InFileType, UComputerWidget* InOwner, const FString& InBinaryCode);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

	UPROPERTY()
	UButton* OpenButton = nullptr;

	UPROPERTY()
	UTextBlock* Label = nullptr;

	UPROPERTY()
	UTextBlock* BinaryLabel = nullptr;

	FString BinaryCode;

	EComputerFile FileType = EComputerFile::None;
	UComputerWidget* Owner = nullptr;

	UFUNCTION()
	void HandleClick();
};
