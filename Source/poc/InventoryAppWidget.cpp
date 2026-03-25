#include "InventoryAppWidget.h"
#include "InventoryRowWidget.h"
#include "Components/ScrollBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "BryceCharacter.h"
#include "InventoryComponent.h"
#include "Engine/Texture2D.h"
#include "poc/UI/UIResponsiveUtils.h"

void UInventoryAppWidget::NativeConstruct()
{
	Super::NativeConstruct();

	PlayerRef = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
	if (PlayerRef)
	{
		Inv = PlayerRef->FindComponentByClass<UInventoryComponent>();
		if (Inv)
		{
			Inv->OnInventoryChanged.AddDynamic(this, &UInventoryAppWidget::RebuildList);
		}
	}

	if (CombineButton) CombineButton->OnClicked.AddDynamic(this, &UInventoryAppWidget::OnCombineClicked);
	if (BackButton)    BackButton->OnClicked.AddDynamic(this, &UInventoryAppWidget::OnBackClicked);

	RebuildList();
	RefreshSlots();
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1600.f, 900.f), 0.40f, 1.0f, 0.28f, 180.f, 420.f, 18, true);
}

void UInventoryAppWidget::NativeDestruct()
{
	if (Inv && Inv->OnInventoryChanged.IsBound())
	{
		Inv->OnInventoryChanged.RemoveDynamic(this, &UInventoryAppWidget::RebuildList);
	}
	Super::NativeDestruct();
}

void UInventoryAppWidget::RebuildList()
{
	if (!ItemsBox) return;
	ItemsBox->ClearChildren();

	if (!Inv) return;
	for (const FItemStack& S : Inv->GetItems())
	{
		AddRow(S.Id, S.Count);
	}
}

void UInventoryAppWidget::AddRow(FName ItemId, int32 Count)
{
	if (!ItemsBox) return;
	
	UClass* RowClass = RowWidgetClass ? RowWidgetClass.Get() : UInventoryRowWidget::StaticClass();

	UInventoryRowWidget* Row = WidgetTree->ConstructWidget<UInventoryRowWidget>(RowClass);
	if (!Row) return;

	UTexture2D* IconTex = Inv ? Inv->GetIcon(ItemId) : nullptr;
	Row->Init(ItemId, Count, IconTex);
	Row->OnRowClicked.AddDynamic(this, &UInventoryAppWidget::HandleRowClicked);

	ItemsBox->AddChild(Row);
}

void UInventoryAppWidget::HandleRowClicked(FName ItemId)
{
	SelectSlot(ItemId);
}

void UInventoryAppWidget::SelectSlot(FName ItemId)
{
	if (SlotA.IsNone())
		SlotA = ItemId;
	else if (SlotB.IsNone())
		SlotB = ItemId;
	else
	{
		// overwrite A then shift B
		SlotA = ItemId;
		SlotB = NAME_None;
	}
	RefreshSlots();
}

void UInventoryAppWidget::RefreshSlots()
{
	if (SlotAText)
	{
		if (SlotA.IsNone())
		{
			SlotAText->SetText(FText::FromString(TEXT("Slot A: [none]")));
		}
		else if (Inv)
		{
			const FText Pretty = Inv->GetDisplayName(SlotA);
			SlotAText->SetText(FText::Format(
				FText::FromString(TEXT("Slot A: {0}")),
				Pretty
			));
		}
	}

	if (SlotBText)
	{
		if (SlotB.IsNone())
		{
			SlotBText->SetText(FText::FromString(TEXT("Slot B: [none]")));
		}
		else if (Inv)
		{
			const FText Pretty = Inv->GetDisplayName(SlotB);
			SlotBText->SetText(FText::Format(
				FText::FromString(TEXT("Slot B: {0}")),
				Pretty
			));
		}
	}
}


void UInventoryAppWidget::OnCombineClicked()
{
	if (!Inv || SlotA.IsNone() || SlotB.IsNone()) return;

	if (Inv->Combine(SlotA, SlotB))
	{
		SlotA = NAME_None;
		SlotB = NAME_None;
		RefreshSlots();
		RebuildList();
	}
	else
	{
		// optionally: flash a warning text
	}
}

void UInventoryAppWidget::OnBackClicked()
{
	if (PlayerRef)
	{
		PlayerRef->CloseInventoryApp(Cast<APlayerController>(PlayerRef->GetController()));
	}
}


void UInventoryAppWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1600.f, 900.f), 0.40f, 1.0f, 0.28f, 180.f, 420.f, 18);
}
