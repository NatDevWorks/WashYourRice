#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryAppWidget.generated.h"

class UTextBlock;
class UScrollBox;
class UButton;
class UInventoryComponent;
class ABryceCharacter;
class UInventoryRowWidget;

UCLASS()
class POC_API UInventoryAppWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta=(BindWidget))
	UScrollBox* ItemsBox = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* SlotAText = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* SlotBText = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* CombineButton = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* BackButton = nullptr;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Inventory")
	TSubclassOf<UInventoryRowWidget> RowWidgetClass;
	
	UFUNCTION()
	void RebuildList();

	UFUNCTION()
	void OnCombineClicked();

	UFUNCTION()
	void OnBackClicked();
	
	UFUNCTION()
	void HandleRowClicked(FName ItemId);

	

private:
	UPROPERTY()
	UInventoryComponent* Inv = nullptr;

	UPROPERTY()
	ABryceCharacter* PlayerRef = nullptr;

	FName SlotA = NAME_None;
	FName SlotB = NAME_None;

	void SelectSlot(FName ItemId);
	void RefreshSlots();
	void AddRow(FName ItemId, int32 Count);
};
