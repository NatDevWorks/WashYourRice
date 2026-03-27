// FileButtonWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ComputerTypes.h"
#include "FileButtonWidget.generated.h"

class UButton;
class USizeBox;
class UTextBlock;
class UWidgetSwitcher;
class UHorizontalBox;
class UVerticalBox;
class UComputerWidget;

UCLASS()
class POC_API UFileButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFileButtonWidget(const FObjectInitializer& ObjectInitializer);

	void Setup(EComputerFile InFileType, UComputerWidget* InOwner, const FString& InBinaryCode);
	void SetResponsiveLayout(float InWidth, float InHeight, bool bStackBinary);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

	void RefreshText();
	void ApplyFontSizes(int32 NameFontSize, int32 BinaryFontSize);

	UPROPERTY()
	USizeBox* RootSizeBox = nullptr;

	UPROPERTY()
	UButton* OpenButton = nullptr;

	UPROPERTY()
	UWidgetSwitcher* LayoutSwitcher = nullptr;

	UPROPERTY()
	UHorizontalBox* WideHBox = nullptr;

	UPROPERTY()
	UVerticalBox* NarrowVBox = nullptr;

	UPROPERTY()
	UTextBlock* WideLabel = nullptr;

	UPROPERTY()
	UTextBlock* WideBinaryLabel = nullptr;

	UPROPERTY()
	UTextBlock* NarrowLabel = nullptr;

	UPROPERTY()
	UTextBlock* NarrowBinaryLabel = nullptr;

	FString BinaryCode;

	EComputerFile FileType = EComputerFile::None;
	UComputerWidget* Owner = nullptr;

	UFUNCTION()
	void HandleClick();
};
