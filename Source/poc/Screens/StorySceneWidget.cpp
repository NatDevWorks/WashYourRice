#include "poc/Screens/StorySceneWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "poc/UI/UIResponsiveUtils.h"

TSharedRef<SWidget> UStorySceneWidget::RebuildWidget()
{
	BuildWidgetTreeIfNeeded();
	return Super::RebuildWidget();
}

void UStorySceneWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (StoryTextBlock)
	{
		StoryTextBlock->SetText(InitialStoryText);
	}

	if (ContinueButton && !ContinueButton->OnClicked.IsAlreadyBound(this, &UStorySceneWidget::OnContinueClicked))
	{
		ContinueButton->OnClicked.AddDynamic(this, &UStorySceneWidget::OnContinueClicked);
	}

	PocUIResponsive::ApplyUniformRootScale(this, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
	PocUIResponsive::ApplyTextWrappingToTree(this, 0.50f, 320.f, 1100.f, 18);
}

void UStorySceneWidget::SetInitialStoryText(const FText& InText)
{
	InitialStoryText = InText;

	if (StoryTextBlock)
	{
		StoryTextBlock->SetText(InitialStoryText);
	}
}

void UStorySceneWidget::SetContinueReturnsToTitle(bool bInReturnToTitle)
{
	bContinueReturnsToTitle = bInReturnToTitle;
}

void UStorySceneWidget::BuildWidgetTreeIfNeeded()
{
	if (!WidgetTree)
	{
		return;
	}

	if (WidgetTree->RootWidget && RootCanvas && StoryTextBlock && ContinueButton)
	{
		return;
	}

	WidgetTree->RootWidget = nullptr;
	RootCanvas = nullptr;
	StoryTextBlock = nullptr;
	ContinueButton = nullptr;

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	USizeBox* CenterSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CenterSizeBox"));
	CenterSizeBox->SetWidthOverride(1400.f);

	UCanvasPanelSlot* CenterSlot = RootCanvas->AddChildToCanvas(CenterSizeBox);
	CenterSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	CenterSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CenterSlot->SetAutoSize(true);
	CenterSlot->SetPosition(FVector2D(0.f, 0.f));

	UVerticalBox* ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ContentBox"));
	CenterSizeBox->AddChild(ContentBox);

	StoryTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StoryText"));
	StoryTextBlock->SetText(InitialStoryText);
	StoryTextBlock->SetAutoWrapText(true);
	StoryTextBlock->SetJustification(ETextJustify::Center);
	StoryTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	StoryTextBlock->SetShadowOffset(FVector2D(2.f, 2.f));
	StoryTextBlock->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));

	FSlateFontInfo StoryFont = StoryTextBlock->GetFont();
	if (StoryFont.Size <= 0)
	{
		StoryFont.Size = 24;
	}
	StoryFont.Size = FMath::RoundToInt(StoryFont.Size * 1.1f);
	StoryTextBlock->SetFont(StoryFont);

	UVerticalBoxSlot* StorySlot = ContentBox->AddChildToVerticalBox(StoryTextBlock);
	StorySlot->SetHorizontalAlignment(HAlign_Fill);
	StorySlot->SetVerticalAlignment(VAlign_Center);
	StorySlot->SetPadding(FMargin(24.f, 24.f, 24.f, 20.f));

	ContinueButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ContinueButton"));
	UVerticalBoxSlot* ButtonSlot = ContentBox->AddChildToVerticalBox(ContinueButton);
	ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonSlot->SetVerticalAlignment(VAlign_Center);
	ButtonSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));

	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ContinueButtonText"));
	ButtonText->SetText(FText::FromString(TEXT("Continue")));
	ButtonText->SetJustification(ETextJustify::Center);
	ButtonText->SetColorAndOpacity(FSlateColor(FLinearColor::White));

	FSlateFontInfo ButtonFont = ButtonText->GetFont();
	if (ButtonFont.Size <= 0)
	{
		ButtonFont.Size = 20;
	}
	ButtonFont.Size = 24;
	ButtonText->SetFont(ButtonFont);

	ContinueButton->AddChild(ButtonText);

	if (UButtonSlot* ActualButtonSlot = Cast<UButtonSlot>(ButtonText->Slot))
	{
		ActualButtonSlot->SetHorizontalAlignment(HAlign_Center);
		ActualButtonSlot->SetVerticalAlignment(VAlign_Center);
		ActualButtonSlot->SetPadding(FMargin(24.f, 12.f));
	}
}

void UStorySceneWidget::OnContinueClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* NightFlow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			if (bContinueReturnsToTitle)
			{
				NightFlow->AbortToTitle(GetWorld());
			}
			else
			{
				NightFlow->ContinueFromStoryScene();
			}
		}
	}
}
