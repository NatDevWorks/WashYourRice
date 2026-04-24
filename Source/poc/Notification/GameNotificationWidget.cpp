#include "GameNotificationWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Fonts/SlateFontInfo.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/FontFace.h"
#include "poc/UI/UIResponsiveUtils.h"

TSharedRef<SWidget> UGameNotificationWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox"));
	NotificationSlot = RootCanvas->AddChildToCanvas(HBox);
	NotificationSlot->SetZOrder(150);

	USizeBox* LeftSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LeftSpacer"));
	LeftSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* LeftSlot = HBox->AddChildToHorizontalBox(LeftSpacer);
	LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	// Default: no visible background; ApplyLayout sets brush when needed (e.g. black for LeftCenter)
	BackgroundBorder->SetBrush(FSlateColorBrush(FLinearColor(0.f, 0.f, 0.f, 0.f)));
	BackgroundBorder->SetPadding(FMargin(18.f, 12.f));
	UHorizontalBoxSlot* BorderSlot = HBox->AddChildToHorizontalBox(BackgroundBorder);
	BorderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	BorderSlot->SetHorizontalAlignment(HAlign_Center);
	BorderSlot->SetVerticalAlignment(VAlign_Center);

	MessageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	MessageText->SetJustification(ETextJustify::Center);
	MessageText->SetAutoWrapText(false);
	MessageText->SetMinDesiredWidth(0.f);

	ApplyNotificationFont(NormalFontSize, 1);

	BackgroundBorder->SetContent(MessageText);

	USizeBox* RightSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RightSpacer"));
	RightSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* RightSlot = HBox->AddChildToHorizontalBox(RightSpacer);
	RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	ApplyLayout(EGameNotificationLayout::BottomCenter);

	return Super::RebuildWidget();
}


void UGameNotificationWidget::ApplyNotificationFont(int32 InFontSize, int32 InOutlineSize)
{
	if (!MessageText) return;

	FSlateFontInfo Font = MessageText->GetFont();
	Font.Size = InFontSize;

	if (NotificationFontObject)
	{
		Font.FontObject = NotificationFontObject;

		// If this is a Font Face asset, do NOT force a Typeface name like "Bold".
		if (NotificationFontObject->IsA(UFontFace::StaticClass()))
		{
			Font.TypefaceFontName = NAME_None;
		}
		else
		{
			// Composite Font asset (UFont) can use a typeface name if you set one.
			if (NotificationTypeface != NAME_None)
			{
				Font.TypefaceFontName = NotificationTypeface;
			}
			// else: keep whatever the current default is (don’t force "Bold")
		}
	}
	else
	{
		// No custom font object; only override typeface if user explicitly set it.
		if (NotificationTypeface != NAME_None)
		{
			Font.TypefaceFontName = NotificationTypeface;
		}
	}

	Font.OutlineSettings.OutlineSize = InOutlineSize;
	Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.6f);
	MessageText->SetFont(Font);
}

void UGameNotificationWidget::SetLayout(EGameNotificationLayout Layout)
{
	ApplyLayout(Layout);
}

void UGameNotificationWidget::SetBottomCenterUsesBlackBackground(bool bUseBlackBackground)
{
	bBottomCenterUsesBlackBackground = bUseBlackBackground;
	if (ActiveLayout == EGameNotificationLayout::BottomCenter)
	{
		ApplyLayout(ActiveLayout);
	}
}

void UGameNotificationWidget::SetBottomCenterVerticalOffset(float InOffsetY)
{
	BottomCenterVerticalOffset = InOffsetY;
	if (ActiveLayout == EGameNotificationLayout::BottomCenter || ActiveLayout == EGameNotificationLayout::BottomCenterLarge)
	{
		ApplyLayout(ActiveLayout);
	}
}

void UGameNotificationWidget::ApplyLayout(EGameNotificationLayout Layout)
{
	if (!NotificationSlot || !BackgroundBorder) return;
	ActiveLayout = Layout;

	switch (Layout)
	{
	case EGameNotificationLayout::BottomCenter:
	case EGameNotificationLayout::BottomCenterLarge:
		{
			NotificationSlot->SetAnchors(FAnchors(0.f, 1.f, 1.f, 1.f));
			NotificationSlot->SetAlignment(FVector2D(0.5f, 1.f));
			const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
			const float WrapWidth = FMath::Clamp(ViewportSize.X * 0.72f, 420.f, 960.f);
			const float PanelHeight = (ViewportSize.X < 1400.f || ViewportSize.Y < 900.f) ? 260.f : 220.f;
			NotificationSlot->SetPosition(FVector2D(0.f, BottomCenterVerticalOffset));
			NotificationSlot->SetSize(FVector2D(0.f, PanelHeight));
			BackgroundBorder->SetPadding(FMargin(18.f, 12.f));
			BackgroundBorder->SetBrush(FSlateColorBrush(
				bBottomCenterUsesBlackBackground
					? FLinearColor(0.f, 0.f, 0.f, 0.85f)
					: FLinearColor(0.f, 0.f, 0.f, 0.f)));
			if (MessageText)
			{
				MessageText->SetJustification(ETextJustify::Center);
				MessageText->SetAutoWrapText(true);
				MessageText->SetWrapTextAt(WrapWidth);
				MessageText->SetMinDesiredWidth(WrapWidth);
			}
			const bool bUseLargeTutorialFont = (Layout == EGameNotificationLayout::BottomCenterLarge);
			const int32 BaseFontSize = bUseLargeTutorialFont ? TutorialPromptFontSize : NormalFontSize;
			ApplyNotificationFont((ViewportSize.X < 1400.f || ViewportSize.Y < 900.f)
				? (bUseLargeTutorialFont ? 24 : 20)
				: BaseFontSize, 1);
			break;
		}
	case EGameNotificationLayout::LeftCenter:
		{
			NotificationSlot->SetAnchors(FAnchors(0.f, 0.5f, 0.f, 0.5f));
			NotificationSlot->SetAlignment(FVector2D(0.f, 0.5f));
			const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
			const float PanelWidth = FMath::Clamp(ViewportSize.X * 0.34f, 340.f, 520.f);
			const float WrapWidth = FMath::Max(240.f, PanelWidth - 60.f);
			NotificationSlot->SetPosition(FVector2D(24.f, 0.f));
			NotificationSlot->SetSize(FVector2D(PanelWidth, 160.f));
			BackgroundBorder->SetPadding(FMargin(24.f, 16.f));
			BackgroundBorder->SetBrush(FSlateColorBrush(FLinearColor(0.f, 0.f, 0.f, 1.f)));
			if (MessageText)
			{
				MessageText->SetJustification(ETextJustify::Left);
				MessageText->SetAutoWrapText(true);
				MessageText->SetWrapTextAt(WrapWidth);
				MessageText->SetMinDesiredWidth(WrapWidth);
			}
			ApplyNotificationFont(CenteredFontSize, 2);
			break;
		}
	}
}

void UGameNotificationWidget::Show(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, EGameNotificationLayout::BottomCenter});
		return;
	}
	ShowImmediate(InText, DisplayDuration, EGameNotificationLayout::BottomCenter);
}

void UGameNotificationWidget::ShowCentered(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, EGameNotificationLayout::BottomCenter});
		return;
	}
	ShowImmediate(InText, DisplayDuration, EGameNotificationLayout::BottomCenter);
}

void UGameNotificationWidget::ShowCenteredNormal(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, EGameNotificationLayout::BottomCenter});
		return;
	}
	ShowImmediate(InText, DisplayDuration, EGameNotificationLayout::BottomCenter);
}

void UGameNotificationWidget::ShowTutorialTitle(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, EGameNotificationLayout::LeftCenter});
		return;
	}
	ShowImmediate(InText, DisplayDuration, EGameNotificationLayout::LeftCenter);
}

void UGameNotificationWidget::ShowTutorialPrompt(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, EGameNotificationLayout::BottomCenterLarge});
		return;
	}
	ShowImmediate(InText, DisplayDuration, EGameNotificationLayout::BottomCenterLarge);
}

void UGameNotificationWidget::ShowImmediate(const FText& InText, float DisplayDuration, EGameNotificationLayout Layout)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}

	ApplyLayout(Layout);

	if (!IsInViewport())
	{
		AddToViewport(150);
		TakeWidget();
	}
	if (MessageText)
	{
		MessageText->SetText(InText);
	}
	PocUIResponsive::ApplyUniformRootScale(this, FVector2D(1920.f, 1080.f), 0.82f, 1.0f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	bIsCurrentlyShowing = true;

	if (World && DisplayDuration > 0.f)
	{
		World->GetTimerManager().SetTimer(
			DisplayTimerHandle, this,
			&UGameNotificationWidget::OnDisplayTimerElapsed,
			DisplayDuration, false
		);
	}
}

void UGameNotificationWidget::AdvanceQueue()
{
	if (NotificationQueue.Num() > 0)
	{
		FPendingNotification Next = NotificationQueue[0];
		NotificationQueue.RemoveAt(0);
		ShowImmediate(Next.Text, Next.Duration, Next.Layout);
	}
}

void UGameNotificationWidget::TextBuffer()
{
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(TEXT(" ")));
	}
}

void UGameNotificationWidget::OnDisplayTimerElapsed()
{
	SetVisibility(ESlateVisibility::Hidden);
	bIsCurrentlyShowing = false;
	AdvanceQueue();
}

void UGameNotificationWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.40f, 1.0f, 0.58f, 220.f, 700.f, 18))
	{
		ApplyLayout(ActiveLayout);
	}
}

void UGameNotificationWidget::Hide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	SetVisibility(ESlateVisibility::Hidden);
	bIsCurrentlyShowing = false;
	AdvanceQueue();
}

void UGameNotificationWidget::ClearQueueAndHide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	NotificationQueue.Empty();
	SetVisibility(ESlateVisibility::Hidden);
	bIsCurrentlyShowing = false;
}

void UGameNotificationWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	NotificationQueue.Empty();
	Super::NativeDestruct();
}
