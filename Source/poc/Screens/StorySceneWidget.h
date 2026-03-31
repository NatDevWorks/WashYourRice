#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StorySceneWidget.generated.h"

class UButton;
class UCanvasPanel;
class UTextBlock;

UCLASS()
class POC_API UStorySceneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<class SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

	void SetInitialStoryText(const FText& InText);
	void SetContinueReturnsToTitle(bool bInReturnToTitle);

private:
	void BuildWidgetTreeIfNeeded();

	UFUNCTION()
	void OnContinueClicked();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StoryTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ContinueButton = nullptr;

	UPROPERTY(EditAnywhere, Category="Story")
	FText InitialStoryText;

	UPROPERTY(EditAnywhere, Category="Story")
	bool bContinueReturnsToTitle = false;
};