// ServerWidget.cpp
#include "ServerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Styling/SlateColor.h"
#include "Fonts/SlateFontInfo.h"
#include "../BryceCharacter.h"
#include "../InventoryComponent.h"

UServerWidget::UServerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Visible);
	ColorBg = Hex(TEXT("3D1717"));
	ColorPanel = Hex(TEXT("727272"));
	ColorAccent = Hex(TEXT("B19B37"));
	ColorButton = Hex(TEXT("6D0202"));
}

FLinearColor UServerWidget::Hex(const FString& HexStr)
{
	FColor SRGB = FColor::FromHex(HexStr);
	return FLinearColor(SRGB);
}

TSharedRef<SWidget> UServerWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	// Full-screen dark background
	UBorder* BgBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BgBorder"));
	BgBorder->SetBrushColor(ColorBg);
	UCanvasPanelSlot* BgSlot = RootCanvas->AddChildToCanvas(BgBorder);
	BgSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BgSlot->SetOffsets(FMargin(0.f));

	// Centered panel (gray)
	PanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PanelBorder"));
	PanelBorder->SetBrushColor(ColorPanel);
	PanelBorder->SetPadding(FMargin(24.f));
	UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(PanelBorder);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PanelSlot->SetPosition(FVector2D(-120.f, -60.f));
	PanelSlot->SetSize(FVector2D(240.f, 120.f));

	// Vertical box for Connect button
	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox"));
	PanelBorder->AddChild(VBox);

	ConnectButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ConnectButton"));
	ConnectButton->SetBackgroundColor(ColorButton);
	ConnectButtonLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ConnectLabel"));
	ConnectButtonLabel->SetText(FText::FromString(TEXT("Connect")));
	FSlateFontInfo Font = ConnectButtonLabel->GetFont();
	Font.Size = 28;
	ConnectButtonLabel->SetFont(Font);
	ConnectButtonLabel->SetColorAndOpacity(FSlateColor(ColorAccent));
	ConnectButtonLabel->SetJustification(ETextJustify::Center);
	ConnectButton->AddChild(ConnectButtonLabel);

	UVerticalBoxSlot* BtnSlot = VBox->AddChildToVerticalBox(ConnectButton);
	BtnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BtnSlot->SetPadding(FMargin(0.f, 8.f));

	return Super::RebuildWidget();
}

void UServerWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ConnectButton)
	{
		ConnectButton->OnClicked.AddDynamic(this, &UServerWidget::OnConnectClickedHandler);
	}
}

FReply UServerWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		CloseServer();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UServerWidget::OnConnectClickedHandler()
{
	if (ABryceCharacter* BC = Cast<ABryceCharacter>(GetOwningPlayerPawn()))
	{
		if (UInventoryComponent* Inv = BC->GetInventoryComponent())
		{
			Inv->Remove(TEXT("cabled_hard_drive"), 1);
		}
	}

	OnConnectClicked.Broadcast();
	CloseServer();
}

void UServerWidget::CloseServer()
{
	OnServerClosed.Broadcast();
	RemoveFromParent();

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
		if (APawn* P = PC->GetPawn())
		{
			if (ABryceCharacter* BC = Cast<ABryceCharacter>(P))
			{
				BC->SetComputerUIOpen(false);
			}
		}
	}
}
