#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct FItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Id = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Count = 0;

	FItemStack() {}
	FItemStack(FName InId, int32 InCount) : Id(InId), Count(InCount) {}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnInventoryCombined, FName /*ItemA*/, FName /*ItemB*/, FName /*Result*/);
USTRUCT(BlueprintType)
struct FItemRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ItemA = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ItemB = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Result = NAME_None;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class POC_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	int32 MaxSlots = 12;

	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnInventoryChanged OnInventoryChanged;

	FOnInventoryCombined OnInventoryCombined;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool Add(FName Id, int32 Count=1);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool Remove(FName Id, int32 Count=1);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool Has(FName Id, int32 Count=1) const;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	int32 GetCount(FName Id) const;
	
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool TryCombineTwo(FName A, FName B, FName& OutResult);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool Combine(FName A, FName B); 
	
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void RegisterRecipe(FName ItemA, FName ItemB, FName Result);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	const TArray<FItemStack>& GetItems() const { return Items; }
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void SetItems(const TArray<FItemStack>& NewItems);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void ClearAll();


	UFUNCTION(BlueprintCallable, Category="Inventory")
	void RegisterDisplayName(FName Id, const FText& DisplayName);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	FText GetDisplayName(FName Id) const;

	// ui icons
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Inventory|UI")
	TMap<FName, TObjectPtr<UTexture2D>> ItemIconMap;

	UFUNCTION(BlueprintCallable, Category="Inventory|UI")
	void RegisterIcon(FName Id, UTexture2D* IconTexture);

	UFUNCTION(BlueprintCallable, Category="Inventory|UI")
	UTexture2D* GetIcon(FName Id) const;


protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TArray<FItemStack> Items;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TArray<FItemRecipe> DefaultRecipes;
	TMap<FString, FName> Recipes;
	UPROPERTY()
	TMap<FName, FText> DisplayNameMap;


	static FString MakeKey(FName A, FName B)
	{
		const FString SA = A.ToString();
		const FString SB = B.ToString();
		return (SA < SB) ? (SA + TEXT("|") + SB) : (SB + TEXT("|") + SA);
	}

	void BuildDefaultRecipes();
	int32 FindIndex(FName Id) const;
};
