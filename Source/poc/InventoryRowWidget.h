// InventoryRowWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryRowWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRowClicked, FName, ItemId);

UCLASS()
class POC_API UInventoryRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnRowClicked OnRowClicked;

	// Data for this row
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Row")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Row")
	int32 Count = 1;

	// If you make a BP for this row, name the widgets "RowButton" and "Label"
	UPROPERTY(meta=(BindWidgetOptional)) UButton*    RowButton = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* Label    = nullptr;

	virtual void NativeConstruct() override;

	// Initialize row contents
	void Init(FName InItemId, int32 InCount);

private:
	UFUNCTION() void HandleClick();
	void RefreshLabel();
};
