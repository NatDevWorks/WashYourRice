#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryRowWidget.generated.h"

class UTexture2D;
class UButton;
class UTextBlock;
class UImage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRowClicked, FName, ItemId);

UCLASS()
class POC_API UInventoryRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnRowClicked OnRowClicked;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Row")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Row")
	int32 Count = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Row")
	TObjectPtr<UTexture2D> IconTexture = nullptr;
	
	UPROPERTY(meta=(BindWidgetOptional)) UButton*    RowButton = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* Label    = nullptr;
	UPROPERTY(meta=(BindWidgetOptional)) UImage*    ItemIcon = nullptr;

	virtual void NativeConstruct() override;
	void Init(FName InItemId, int32 InCount, UTexture2D* InIconTexture=nullptr);

private:
	UFUNCTION() void HandleClick();
	void RefreshLabel();
	void RefreshIcon();
	
	FText MakePrettyItemName(FName InId) const;
};
