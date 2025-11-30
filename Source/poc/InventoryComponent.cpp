#include "InventoryComponent.h"

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildDefaultRecipes();
}

void UInventoryComponent::BuildDefaultRecipes()
{
	Recipes.Add(MakeKey("BATTERY", "BROKEN_RADIO"), "WORKING_RADIO");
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
	return true;
}
