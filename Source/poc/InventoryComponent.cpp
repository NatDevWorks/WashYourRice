#include "InventoryComponent.h"

#include "Engine/Texture2D.h"

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildDefaultRecipes();
}

void UInventoryComponent::BuildDefaultRecipes()
{
	Recipes.Empty();

	for (const FItemRecipe& R : DefaultRecipes)
	{
		if (!R.ItemA.IsNone() && !R.ItemB.IsNone() && !R.Result.IsNone())
		{
			const FString Key = MakeKey(R.ItemA, R.ItemB);
			Recipes.Add(Key, R.Result);
		}
	}
}


int32 UInventoryComponent::FindIndex(FName Id) const
{
	for (int32 i=0; i<Items.Num(); ++i)
	{
		if (Items[i].Id == Id) return i;
	}
	return INDEX_NONE;
}

bool UInventoryComponent::Add(FName Id, int32 Count)
{
	if (Id.IsNone() || Count <= 0) return false;

	int32 Idx = FindIndex(Id);
	if (Idx == INDEX_NONE)
	{
		if (Items.Num() >= MaxSlots) return false;
		Items.Add(FItemStack(Id, Count));
	}
	else
	{
		Items[Idx].Count += Count;
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::Remove(FName Id, int32 Count)
{
	if (Id.IsNone() || Count <= 0) return false;

	int32 Idx = FindIndex(Id);
	if (Idx == INDEX_NONE) return false;

	if (Items[Idx].Count < Count) return false;

	Items[Idx].Count -= Count;
	if (Items[Idx].Count <= 0)
	{
		Items.RemoveAt(Idx);
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::Has(FName Id, int32 Count) const
{
	int32 Idx = FindIndex(Id);
	return (Idx != INDEX_NONE && Items[Idx].Count >= Count);
}

int32 UInventoryComponent::GetCount(FName Id) const
{
	int32 Idx = FindIndex(Id);
	return (Idx != INDEX_NONE) ? Items[Idx].Count : 0;
}

bool UInventoryComponent::TryCombineTwo(FName A, FName B, FName& OutResult)
{
	if (A.IsNone() || B.IsNone()) return false;
	const FString Key = MakeKey(A, B);
	if (const FName* Found = Recipes.Find(Key))
	{
		OutResult = *Found;
		return true;
	}
	return false;
}

bool UInventoryComponent::Combine(FName A, FName B)
{
	FName Result = NAME_None;
	if (!TryCombineTwo(A, B, Result)) return false;

	if (!Has(A, 1) || !Has(B, 1)) return false;

	Remove(A, 1);
	Remove(B, 1);
	Add(Result, 1);
	OnInventoryCombined.Broadcast(A, B, Result);
	return true;
}

void UInventoryComponent::RegisterRecipe(FName ItemA, FName ItemB, FName Result)
{
	if (ItemA.IsNone() || ItemB.IsNone() || Result.IsNone()) return;
	const FString Key = MakeKey(ItemA, ItemB);
	Recipes.Add(Key, Result);
}
void UInventoryComponent::RegisterDisplayName(FName Id, const FText& DisplayName)
{
	if (Id.IsNone())
		return;

	if (!DisplayName.IsEmpty())
	{
		DisplayNameMap.FindOrAdd(Id) = DisplayName;
	}
	else
	{
		if (!DisplayNameMap.Contains(Id))
		{
			FString Raw = Id.ToString();
			Raw.ReplaceInline(TEXT("_"), TEXT(" "));
			DisplayNameMap.Add(Id, FText::FromString(Raw));
		}
	}
}

FText UInventoryComponent::GetDisplayName(FName Id) const
{
	if (const FText* Found = DisplayNameMap.Find(Id))
	{
		return *Found;
	}
	
	FString Raw = Id.ToString();
	Raw.ReplaceInline(TEXT("_"), TEXT(" "));
	return FText::FromString(Raw);
}

void UInventoryComponent::RegisterIcon(FName Id, UTexture2D* IconTexture)
{
	if (Id.IsNone())
		return;

	if (IconTexture)
	{
		ItemIconMap.FindOrAdd(Id) = IconTexture;
	}
	else
	{
		ItemIconMap.Remove(Id);
	}
}

UTexture2D* UInventoryComponent::GetIcon(FName Id) const
{
	if (Id.IsNone())
		return nullptr;

	if (const TObjectPtr<UTexture2D>* Found = ItemIconMap.Find(Id))
	{
		return Found->Get();
	}
	return nullptr;
}


void UInventoryComponent::SetItems(const TArray<FItemStack>& NewItems)
{
	Items = NewItems;
	
	for (int32 i = Items.Num() - 1; i >= 0; --i)
	{
		if (Items[i].Id.IsNone() || Items[i].Count <= 0)
		{
			Items.RemoveAt(i);
		}
	}

	OnInventoryChanged.Broadcast();
}

void UInventoryComponent::ClearAll()
{
	Items.Reset();
	OnInventoryChanged.Broadcast();
}
