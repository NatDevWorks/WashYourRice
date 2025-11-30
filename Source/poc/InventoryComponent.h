#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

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

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class POC_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	int32 MaxSlots = 12;

	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnInventoryChanged OnInventoryChanged;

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
	const TArray<FItemStack>& GetItems() const { return Items; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TArray<FItemStack> Items;
	
	TMap<FString, FName> Recipes;

	static FString MakeKey(FName A, FName B)
	{
		const FString SA = A.ToString();
		const FString SB = B.ToString();
		return (SA < SB) ? (SA + TEXT("|") + SB) : (SB + TEXT("|") + SA);
	}

	void BuildDefaultRecipes();
	int32 FindIndex(FName Id) const;
};
