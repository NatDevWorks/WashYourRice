// ComputerWidget.cpp
#include "ComputerWidget.h"

#include "AudioMixerBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "InputCoreTypes.h"
#include "Styling/SlateColor.h"
#include "Fonts/SlateFontInfo.h"
#include "FileButtonWidget.h"
#include "GameFramework/SaveGame.h"
#include "poc/BryceCharacter.h"
#include "ComputerProgressSubsystem.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/SlateBrush.h"
#include "InputCoreTypes.h"

static const int32 Z_OVERLAY = 100;

UComputerWidget::UComputerWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
    SetVisibility(ESlateVisibility::Visible);
    ColorBg = Hex(TEXT("045c8f"));
    ColorPanel = Hex(TEXT("698aaf"));
    ColorLight = Hex(TEXT("f1f1f1"));
    ColorAccent = Hex(TEXT("f0b8b8"));
	ColorAnswerBoxText = Hex(TEXT("000000")); // The color for the answer input box text
	
    if (!BackgroundTexture)
    {
        static ConstructorHelpers::FObjectFinder<UTexture2D> DesktopTex(TEXT("/Game/Images/desktop3.desktop3"));
        if (DesktopTex.Succeeded())
        {
            BackgroundTexture = DesktopTex.Object;
        }
        else
        {
            static ConstructorHelpers::FObjectFinder<UTexture2D> DesktopTexAlt(TEXT("/Game/Images/desktop3"));
            if (DesktopTexAlt.Succeeded())
            {
                BackgroundTexture = DesktopTexAlt.Object;
            }
        }
    }
}

FLinearColor UComputerWidget::Hex(const FString& HexStr)
{
    FColor SRGB = FColor::FromHex(HexStr);
    return FLinearColor(SRGB);
}

TSharedRef<SWidget> UComputerWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
    }

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
    WidgetTree->RootWidget = RootCanvas;
    BackgroundImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
    {
        UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(BackgroundImage);
        CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        CanvasSlot->SetOffsets(FMargin(0.f));
        UTexture2D* ResolvedBg = BackgroundTexture;
        // If a BP didn't set the background texture, use the default one.
        // BackgroundTexture is a UPROPERTY, so it stays GC-safe while the widget exists.
        if (!IsValid(ResolvedBg))
        {
            ResolvedBg = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Images/desktop3.desktop3"));
            if (!ResolvedBg)
            {
                ResolvedBg = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Images/desktop3"));
            }
            if (ResolvedBg && !BackgroundTexture)
            {
                BackgroundTexture = ResolvedBg; // keep a strong reference for this instance
            }
        }
        if (ResolvedBg)
        {
            BackgroundImage->SetBrushFromTexture(ResolvedBg, true);
            // Force no tint so the image shows as-is (avoids green/color shift from style or brush default).
            FSlateBrush Brush = BackgroundImage->GetBrush();
            Brush.TintColor = FSlateColor(FLinearColor::White);
            BackgroundImage->SetBrush(Brush);
            BackgroundImage->SetColorAndOpacity(FLinearColor::White);
        }
        else
        {
            BackgroundImage->SetColorAndOpacity(FLinearColor(ColorBg.R, ColorBg.G, ColorBg.B, 1.0f));
        }
    }

    ScreenSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("ScreenSwitcher"));
    {
        UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(ScreenSwitcher);
        CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        CanvasSlot->SetOffsets(FMargin(0.f));
        CanvasSlot->SetZOrder(1);
    }

    BuildHomeScreen();
    BuildEditorScreen();
	BuildNotepadPanel();

    TutorialOverlayBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TutorialOverlayBorder"));
    TutorialOverlayBorder->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.85f));
    TutorialOverlayBorder->SetPadding(FMargin(30.f, 15.f));
    TutorialOverlayText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TutorialOverlayText"));
    {
        FSlateFontInfo Font = TutorialOverlayText->GetFont();
        Font.Size = 32;
        TutorialOverlayText->SetFont(Font);
        TutorialOverlayText->SetColorAndOpacity(FLinearColor::White);
        TutorialOverlayText->SetJustification(ETextJustify::Center);
    }
    TutorialOverlayBorder->SetContent(TutorialOverlayText);
    {
        UCanvasPanelSlot* OverlaySlot = RootCanvas->AddChildToCanvas(TutorialOverlayBorder);
        OverlaySlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
        OverlaySlot->SetAlignment(FVector2D(0.5f, 1.f));
        OverlaySlot->SetPosition(FVector2D(0.f, -5.f));
        OverlaySlot->SetAutoSize(true);
        OverlaySlot->SetZOrder(Z_OVERLAY + 1);
    }
    TutorialOverlayBorder->SetVisibility(ESlateVisibility::Collapsed);

    return Super::RebuildWidget();
}

void UComputerWidget::BuildNotepadPanel()
{

	NotepadSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("NotepadSizeBox"));
	NotepadSizeBox->SetWidthOverride(430.f);
	NotepadSizeBox->SetHeightOverride(420.f);

	NotepadBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("NotepadBorder"));
	NotepadBorder->SetBrushColor(FLinearColor(0.65f, 0.65f, 0.65f, 0.88f));
	NotepadBorder->SetPadding(FMargin(16.f));
	NotepadBorder->SetVisibility(ESlateVisibility::Visible);
	NotepadSizeBox->AddChild(NotepadBorder);

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("NotepadVBox"));
	NotepadBorder->SetContent(VBox);

	NotepadTitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NotepadTitle"));
	NotepadTitleText->SetText(FText::FromString(TEXT("Notepad")));
	{
		FSlateFontInfo Font = NotepadTitleText->GetFont();
		Font.Size = 28;
		NotepadTitleText->SetFont(Font);
	}
	NotepadTitleText->SetColorAndOpacity(FLinearColor(0.1f, 0.1f, 0.1f, 1.f));
	NotepadTitleText->SetJustification(ETextJustify::Left);
	{
		UVerticalBoxSlot* TitleSlot = VBox->AddChildToVerticalBox(NotepadTitleText);
		TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	}

	UScrollBox* NotepadScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("NotepadScroll"));
	NotepadScroll->SetAlwaysShowScrollbar(false);
	NotepadScroll->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);

	NotepadBodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NotepadBody"));
	NotepadBodyText->SetText(FText::FromString(
		TEXT("If you're seeing this, that means you were caught up in these stupid tests too... "
			"You have to be careful if you want to get through the night. "
			"Enemies will start to come after you eventually. "
			"I heard they're scared of having lights held at them... "
			"Maybe one of these puzzles will give you something for a flashlight? "
			"If you get a working one, try pressing F to toggle it.")));
	NotepadBodyText->SetAutoWrapText(true);
	NotepadBodyText->SetWrapTextAt(380.f);
	{
		FSlateFontInfo Font = NotepadBodyText->GetFont();
		Font.Size = 18;
		NotepadBodyText->SetFont(Font);
	}
	NotepadBodyText->SetColorAndOpacity(FLinearColor(0.1f, 0.1f, 0.1f, 1.f));
	NotepadBodyText->SetJustification(ETextJustify::Left);
	NotepadScroll->AddChild(NotepadBodyText);
	{
		UVerticalBoxSlot* BodySlot  = VBox->AddChildToVerticalBox(NotepadScroll);
		BodySlot->SetPadding(FMargin(0.f));
		BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// Add to root canvas, anchored to the right side.
	if (RootCanvas)
	{
		NotepadCanvasSlot = RootCanvas->AddChildToCanvas(NotepadSizeBox);
		NotepadCanvasSlot->SetAnchors(FAnchors(1.f, 0.f, 1.f, 0.f));
		NotepadCanvasSlot->SetAlignment(FVector2D(1.f, 0.f));
		NotepadCanvasSlot->SetPosition(FVector2D(-20.f, 80.f));
		NotepadCanvasSlot->SetSize(FVector2D(430.f, 420.f));
		NotepadCanvasSlot->SetZOrder(5);
	}
}

void UComputerWidget::UpdateResponsiveLayout(bool bForce)
{
	if (!EditorSizeBox || !EditorCanvasSlot || !NotepadSizeBox || !NotepadCanvasSlot)
	{
		return;
	}

	const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);

	if (!bForce
		&& ViewportSize.Equals(LastViewportSize, 1.0f)
		&& FMath::IsNearlyEqual(ViewportScale, LastViewportScale, 0.01f))
	{
		return;
	}

	LastViewportSize = ViewportSize;
	LastViewportScale = ViewportScale;

	const float ViewW = FMath::Max(1.0f, ViewportSize.X);
	const float ViewH = FMath::Max(1.0f, ViewportSize.Y);
	const bool bHomeActive = ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == HomeScreen;
	const bool bEditorActive = ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen;
	const float Gap = FMath::Clamp(ViewW * 0.018f, 12.0f, 28.0f);
	const float Pad = FMath::Clamp(ViewW * 0.015f, 10.0f, 24.0f);

	float EditorWidth = 1000.0f;
	float EditorHeight = 700.0f;
	float NotepadWidth = 430.0f;
	float NotepadHeight = 420.0f;

	if (bHomeActive)
	{
		const float TopBandY = FMath::Clamp(ViewH * 0.025f, 16.0f, 26.0f);
		const float ProgressHeight = FMath::Clamp(ViewH * 0.06f, 36.0f, 52.0f);
		const float ButtonBarHeight = 70.0f;
		const float Aspect = ViewW / FMath::Max(1.0f, ViewH);
		const bool bShowObjective = !bIsTutorialMode;
		const bool bWideHome = !bIsTutorialMode && ViewW >= 1280.0f && Aspect >= 1.45f;

		if (ProgressTextCanvasSlot)
		{
			ProgressTextCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			ProgressTextCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
			ProgressTextCanvasSlot->SetPosition(FVector2D(0.f, TopBandY));
			ProgressTextCanvasSlot->SetSize(FVector2D(FMath::Max(220.f, ViewW - (Pad * 2.0f)), ProgressHeight));
		}
		if (ProgressText)
		{
			FSlateFontInfo Font = ProgressText->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ViewW / 48.0f), 18, 30);
			ProgressText->SetFont(Font);
		}

		if (BottomBarCanvasSlot)
		{
			BottomBarCanvasSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
			BottomBarCanvasSlot->SetAlignment(FVector2D(0.f, 1.f));
			BottomBarCanvasSlot->SetPosition(FVector2D(Pad, -Pad));
			BottomBarCanvasSlot->SetSize(FVector2D(150.f, ButtonBarHeight));
		}

		if (ObjectiveBox)
		{
			ObjectiveBox->SetVisibility(bShowObjective ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}

		float ObjectiveWidth = FMath::Min(FMath::Clamp(ViewW * (bWideHome ? 0.34f : 0.66f), 320.f, 620.f), ViewW - (Pad * 2.0f));
		const float ObjectiveHeight = FMath::Clamp(ViewH * 0.16f, 110.f, 150.f);
		const float ContentTop = TopBandY + ProgressHeight + Gap;
		const float ContentBottom = ViewH - Pad - (bShowObjective ? (ObjectiveHeight + Gap) : 0.0f);
		const float AvailableHeight = FMath::Max(140.0f, ContentBottom - ContentTop);

		float HomeListX = 0.0f;
		float HomeListY = ContentTop;
		float HomeListWidth = 420.0f;
		float HomeListHeight = 260.0f;

		if (bIsTutorialMode)
		{
			NotepadSizeBox->SetVisibility(ESlateVisibility::Collapsed);
			HomeListWidth = FMath::Min(FMath::Clamp(ViewW - (Pad * 2.0f), 320.f, 760.f), 640.f);
			HomeListHeight = FMath::Clamp(AvailableHeight, 220.f, 460.f);

			if (HomeFileListCanvasSlot)
			{
				HomeFileListCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
				HomeFileListCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
				HomeFileListCanvasSlot->SetPosition(FVector2D(0.f, HomeListY));
				HomeFileListCanvasSlot->SetSize(FVector2D(HomeListWidth, HomeListHeight));
			}
		}
		else if (bWideHome)
		{
			NotepadSizeBox->SetVisibility(ESlateVisibility::Visible);

			float InterGap = FMath::Clamp(ViewW * 0.02f, 16.0f, 32.0f);
			float TargetListWidth = FMath::Clamp(ViewW * 0.34f, 360.f, 620.f);
			float TargetNotepadWidth = FMath::Clamp(ViewW * 0.28f, 360.f, 520.f);
			const float MaxGroupWidth = ViewW - (Pad * 2.0f);
			float GroupWidth = TargetListWidth + InterGap + TargetNotepadWidth;
			if (GroupWidth > MaxGroupWidth)
			{
				float Excess = GroupWidth - MaxGroupWidth;
				const float ListReduce = FMath::Min(Excess * 0.6f, TargetListWidth - 320.f);
				TargetListWidth -= ListReduce;
				Excess -= ListReduce;
				const float NoteReduce = FMath::Min(Excess, TargetNotepadWidth - 300.f);
				TargetNotepadWidth -= NoteReduce;
				Excess -= NoteReduce;
				if (Excess > 0.f)
				{
					TargetListWidth = FMath::Max(280.f, TargetListWidth - Excess);
				}
				GroupWidth = TargetListWidth + InterGap + TargetNotepadWidth;
			}

			HomeListWidth = TargetListWidth;
			NotepadWidth = TargetNotepadWidth;
			HomeListHeight = FMath::Clamp(AvailableHeight, 220.f, 430.f);
			NotepadHeight = FMath::Clamp(FMath::Min(AvailableHeight, 380.f), 220.f, 380.f);

			const float GroupLeft = (ViewW - GroupWidth) * 0.5f;
			HomeListX = GroupLeft;
			HomeListY = ContentTop;

			if (HomeFileListCanvasSlot)
			{
				HomeFileListCanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
				HomeFileListCanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
				HomeFileListCanvasSlot->SetPosition(FVector2D(HomeListX, HomeListY));
				HomeFileListCanvasSlot->SetSize(FVector2D(HomeListWidth, HomeListHeight));
			}

			NotepadCanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			NotepadCanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
			NotepadCanvasSlot->SetPosition(FVector2D(GroupLeft + HomeListWidth + InterGap, ContentTop));
			NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
		}
		else
		{
			NotepadSizeBox->SetVisibility(ESlateVisibility::Visible);

			const float CommonWidth = FMath::Clamp(ViewW - (Pad * 2.0f), 320.f, 760.f);
			const float InterGap = FMath::Clamp(ViewH * 0.018f, 12.0f, 20.0f);
			HomeListWidth = FMath::Min(CommonWidth, 640.f);
			NotepadWidth = CommonWidth;

			float TargetListHeight = FMath::Clamp(AvailableHeight * 0.44f, 150.f, 320.f);
			float RemainingForNotepad = AvailableHeight - TargetListHeight - InterGap;
			if (RemainingForNotepad < 150.f)
			{
				TargetListHeight = FMath::Max(120.f, AvailableHeight - InterGap - 150.f);
				RemainingForNotepad = AvailableHeight - TargetListHeight - InterGap;
			}
			HomeListHeight = TargetListHeight;
			NotepadHeight = FMath::Clamp(RemainingForNotepad, 150.f, 280.f);

			if (HomeFileListCanvasSlot)
			{
				HomeFileListCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
				HomeFileListCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
				HomeFileListCanvasSlot->SetPosition(FVector2D(0.f, HomeListY));
				HomeFileListCanvasSlot->SetSize(FVector2D(HomeListWidth, HomeListHeight));
			}

			NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			NotepadCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
			NotepadCanvasSlot->SetPosition(FVector2D(0.f, HomeListY + HomeListHeight + InterGap));
			NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
		}

		if (HomeFileListSizeBox)
		{
			HomeFileListSizeBox->SetWidthOverride(HomeListWidth);
			HomeFileListSizeBox->SetHeightOverride(HomeListHeight);
		}

		if (!bIsTutorialMode)
		{
			NotepadSizeBox->SetWidthOverride(NotepadWidth);
			NotepadSizeBox->SetHeightOverride(NotepadHeight);
		}

		if (ObjectiveBoxCanvasSlot)
		{
			ObjectiveBoxCanvasSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
			ObjectiveBoxCanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
			ObjectiveBoxCanvasSlot->SetPosition(FVector2D(0.f, -Pad));
			ObjectiveBoxCanvasSlot->SetSize(FVector2D(ObjectiveWidth, ObjectiveHeight));
		}

		if (CompletionBannerCanvasSlot)
		{
			CompletionBannerCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			CompletionBannerCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
			CompletionBannerCanvasSlot->SetPosition(FVector2D(0.f, TopBandY + ProgressHeight + 4.f));
			CompletionBannerCanvasSlot->SetSize(FVector2D(FMath::Min(900.f, ViewW - (Pad * 2.0f)), 90.f));
		}

		if (NightObjectivePrompt)
		{
			NightObjectivePrompt->SetWrapTextAt(FMath::Max(220.f, ObjectiveWidth - 24.f));
			FSlateFontInfo Font = NightObjectivePrompt->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 26.f), 14, 18);
			NightObjectivePrompt->SetFont(Font);
		}
		if (NightObjectiveFeedback)
		{
			NightObjectiveFeedback->SetWrapTextAt(FMath::Max(220.f, ObjectiveWidth - 24.f));
			FSlateFontInfo Font = NightObjectiveFeedback->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 28.f), 13, 17);
			NightObjectiveFeedback->SetFont(Font);
		}
		if (NightObjectiveInput)
		{
			FEditableTextBoxStyle Style = NightObjectiveInput->WidgetStyle;
			FSlateFontInfo FontInfo = Style.TextStyle.Font;
			FontInfo.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 22.f), 16, 21);
			Style.TextStyle.SetFont(FontInfo);
			NightObjectiveInput->WidgetStyle = Style;
		}
		if (NightObjectiveCompletionText)
		{
			FSlateFontInfo Font = NightObjectiveCompletionText->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ViewW / 30.f), 20, 40);
			NightObjectiveCompletionText->SetFont(Font);
		}

		if (NotepadTitleText && NotepadSizeBox->GetVisibility() != ESlateVisibility::Collapsed)
		{
			FSlateFontInfo TitleFont = NotepadTitleText->GetFont();
			TitleFont.Size = FMath::Clamp(FMath::RoundToInt(NotepadWidth / 18.0f), 18, 28);
			NotepadTitleText->SetFont(TitleFont);
		}
		if (NotepadBodyText && NotepadSizeBox->GetVisibility() != ESlateVisibility::Collapsed)
		{
			NotepadBodyText->SetWrapTextAt(FMath::Max(180.0f, NotepadWidth - 48.0f));
			FSlateFontInfo BodyFont = NotepadBodyText->GetFont();
			BodyFont.Size = FMath::Clamp(FMath::RoundToInt(FMath::Min((NotepadWidth - 48.0f) / 28.0f, (NotepadHeight - 70.0f) / 11.0f)), 11, 16);
			NotepadBodyText->SetFont(BodyFont);
		}

		const float RowGap = bWideHome ? 10.0f : 8.0f;
		const float ButtonWidth = FMath::Clamp(HomeListWidth - 12.0f, 260.0f, bWideHome ? 560.0f : 620.0f);
		const bool bStackBinary = ButtonWidth < 460.0f;
		const float ButtonHeight = bStackBinary ? 84.0f : 70.0f;

		for (int32 i = 0; i < HomeFileButtons.Num(); ++i)
		{
			if (HomeFileButtons[i])
			{
				HomeFileButtons[i]->SetResponsiveLayout(ButtonWidth, ButtonHeight, bStackBinary);
				HomeFileButtons[i]->InvalidateLayoutAndVolatility();
				HomeFileButtons[i]->ForceLayoutPrepass();
			}

			if (UVerticalBoxSlot* ButtonVBoxSlot = Cast<UVerticalBoxSlot>(HomeFileButtons[i] ? HomeFileButtons[i]->Slot : nullptr))
			{
				ButtonVBoxSlot->SetHorizontalAlignment(HAlign_Center);
				ButtonVBoxSlot->SetVerticalAlignment(VAlign_Top);
				ButtonVBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, (i + 1 == HomeFileButtons.Num()) ? 0.f : RowGap));
			}
		}

		if (HomeFileListBox)
		{
			HomeFileListBox->InvalidateLayoutAndVolatility();
			HomeFileListBox->ForceLayoutPrepass();
		}
		if (HomeFileScrollBox)
		{
			HomeFileScrollBox->InvalidateLayoutAndVolatility();
			HomeFileScrollBox->ForceLayoutPrepass();
		}
		if (HomeFileListSizeBox)
		{
			HomeFileListSizeBox->InvalidateLayoutAndVolatility();
			HomeFileListSizeBox->ForceLayoutPrepass();
		}
		if (NotepadSizeBox)
		{
			NotepadSizeBox->InvalidateLayoutAndVolatility();
			NotepadSizeBox->ForceLayoutPrepass();
		}
		InvalidateLayoutAndVolatility();
		ForceLayoutPrepass();
		return;
	}

	const bool bUseWideLayout = ViewW >= 1500.0f;

	if (bIsTutorialMode)
	{
		EditorWidth = FMath::Max(500.0f, FMath::Min(1000.0f, ViewW - (Pad * 2.0f)));
		EditorHeight = FMath::Max(420.0f, FMath::Min(700.0f, ViewH - (Pad * 2.0f)));

		EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		EditorCanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		NotepadCanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		NotepadCanvasSlot->SetPosition(FVector2D(-Pad, Pad + 40.0f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}
	else if (!bEditorActive)
	{
		EditorWidth = FMath::Clamp(ViewW * 0.60f, 700.0f, 1000.0f);
		EditorHeight = FMath::Clamp(ViewH * 0.72f, 500.0f, 720.0f);
		NotepadWidth = FMath::Clamp(ViewW * 0.25f, 260.0f, 430.0f);
		NotepadHeight = FMath::Clamp(ViewH * 0.42f, 200.0f, 420.0f);

		EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		EditorCanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		NotepadCanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		NotepadCanvasSlot->SetPosition(FVector2D(-Pad, Pad + 40.0f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}
	else if (bUseWideLayout)
	{
		EditorWidth = FMath::Clamp(ViewW * 0.58f, 760.0f, 1000.0f);
		EditorHeight = FMath::Clamp(ViewH * 0.72f, 500.0f, 720.0f);
		NotepadWidth = FMath::Clamp(ViewW * 0.24f, 300.0f, 430.0f);
		NotepadHeight = FMath::Clamp(ViewH * 0.52f, 260.0f, 420.0f);

		EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		EditorCanvasSlot->SetPosition(FVector2D(-(NotepadWidth + Gap) * 0.5f, 0.0f));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		NotepadCanvasSlot->SetAlignment(FVector2D(0.0f, 0.5f));
		NotepadCanvasSlot->SetPosition(FVector2D((EditorWidth * 0.5f) + (Gap * 0.5f), 0.0f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}
	else
	{
		EditorWidth = FMath::Min(FMath::Clamp(ViewW - (Pad * 2.0f), 520.0f, 980.0f), ViewW - (Pad * 2.0f));
		NotepadWidth = FMath::Min(FMath::Clamp(ViewW - (Pad * 2.0f), 320.0f, 620.0f), ViewW - (Pad * 2.0f));
		NotepadHeight = FMath::Clamp(ViewH * 0.20f, 150.0f, 220.0f);
		const float MaxEditorHeightFromViewport = ViewH - NotepadHeight - Gap - (Pad * 2.0f);
		EditorHeight = FMath::Clamp(MaxEditorHeightFromViewport, 320.0f, 620.0f);

		EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		EditorCanvasSlot->SetPosition(FVector2D(0.0f, -((NotepadHeight + Gap) * 0.5f)));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		NotepadCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NotepadCanvasSlot->SetPosition(FVector2D(0.0f, (EditorHeight + Gap) * 0.5f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}

	EditorSizeBox->SetWidthOverride(EditorWidth);
	EditorSizeBox->SetHeightOverride(EditorHeight);
	NotepadSizeBox->SetWidthOverride(NotepadWidth);
	NotepadSizeBox->SetHeightOverride(NotepadHeight);

	if (NotepadTitleText)
	{
		FSlateFontInfo TitleFont = NotepadTitleText->GetFont();
		TitleFont.Size = FMath::Clamp(FMath::RoundToInt(NotepadWidth / 16.0f), 20, 28);
		NotepadTitleText->SetFont(TitleFont);
	}

	if (NotepadBodyText)
	{
		NotepadBodyText->SetWrapTextAt(FMath::Max(180.0f, NotepadWidth - 48.0f));
		FSlateFontInfo BodyFont = NotepadBodyText->GetFont();
		BodyFont.Size = FMath::Clamp(FMath::RoundToInt(FMath::Min(NotepadWidth / 23.0f, NotepadHeight / 18.0f)), 13, 18);
		NotepadBodyText->SetFont(BodyFont);
	}
}

void UComputerWidget::NativeConstruct()
{
    Super::NativeConstruct();

	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn()))
	{
		bIsTutorialMode = Bryce->IsTutorialActive();
	}

	// Runtime-only progress
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			CurrentProgress = Sub->PuzzleProgress;
			bSumBatteryRewardGranted = Sub->bSumBatteryRewardGranted;
			bTutorialCircuitRewardGranted = Sub->bTutorialCircuitRewardGranted;
		}
	}
	EnsureBinaryCodeArrayInitialized();
	CurrentProgress = FMath::Clamp<int32>(CurrentProgress, 1, AllPuzzlesCompleteProgressValue);	// Defaults to SumCpp

	if (NotepadSizeBox)
	{
		NotepadSizeBox->SetVisibility(bIsTutorialMode ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	
	// On Editor
	if (ExitButton) { ExitButton->OnClicked.AddDynamic(this, &UComputerWidget::OnExitClicked); }
    if (CheckAnswerButton) { CheckAnswerButton->OnClicked.AddDynamic(this, &UComputerWidget::OnCheckAnswerClicked); }
	
	// On Home Screen
	PopulateHomeButtons();

	// restore last open screen (home vs editor) so closing the PC doesn't lose progress
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (Sub->bWasInEditorLastTime && Sub->LastOpenFile != EComputerFile::None)
			{
				ShowEditor(Sub->LastOpenFile);
			}
			else
			{
				ShowHome();
			}
		}
		else
		{
			ShowHome();
		}
	}
	else
	{
		ShowHome();
	}

	if (bIsTutorialMode)
	{
		ShowTutorialOverlay(TEXT("Complete the puzzle"));

		if (NightObjectivePrompt)
			NightObjectivePrompt->SetVisibility(ESlateVisibility::Collapsed);
		if (NightObjectiveInput)
			NightObjectiveInput->SetVisibility(ESlateVisibility::Collapsed);
		if (NightObjectiveFeedback)
			NightObjectiveFeedback->SetVisibility(ESlateVisibility::Collapsed);
		if (NightObjectiveCompletionText)
			NightObjectiveCompletionText->SetVisibility(ESlateVisibility::Collapsed);
	}

    if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Purple, TEXT("ComputerWidget: constructed"));
	UpdateResponsiveLayout(true);
}

void UComputerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateResponsiveLayout();

	if (!bMazeModeActive || !MazeRenderText)
	{
		return;
	}

	MazeGame.Tick(InDeltaTime);
	UpdateMazeRender();
}

void UComputerWidget::EnsureBinaryCodeArrayInitialized()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (Sub->PuzzleBinaryCodes.Num() < MaxPuzzleCount)
			{
				Sub->PuzzleBinaryCodes.SetNum(MaxPuzzleCount);
			}
			for (int32 i = 1; i < CurrentProgress && i <= MaxPuzzleCount; ++i)
			{
				EComputerFile File = static_cast<EComputerFile>(static_cast<uint8>(i));
				EnsureBinaryCodeForFile(File);
			}
		}
	}
}

// Exit computer interface with Esc key
FReply UComputerWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        CloseComputer();
        return FReply::Handled();
    }
	if (bMazeModeActive && InKeyEvent.GetKey() == EKeys::C)
	{
		MazeGame.ForceComplete();
		UpdateMazeRender();
		return FReply::Handled();
	}
	
	if (bMazeModeActive && MazeGame.HandleKey(InKeyEvent.GetKey()))
	{
		UpdateMazeRender();
		return FReply::Handled();
	}
	
    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

// Closes Computer Interface
void UComputerWidget::CloseComputer()
{
	PersistRuntimeState();
	OnComputerClosed.Broadcast();

	RemoveFromParent();

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		FInputModeGameOnly GameOnly;
		PC->SetInputMode(GameOnly);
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

void UComputerWidget::PersistRuntimeState()
{
	// save progress
	CacheCurrentEditorInputsToSubsystem();
	// save night objective input
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			Sub->NightObjectiveInputText = NightObjectiveInput ? NightObjectiveInput->GetText().ToString() : FString();
		}
	}

	if (ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen)
	{
		SetLastScreenEditorInSubsystem(CurrentFile);
	}
	else
	{
		SetLastScreenHomeInSubsystem();
	}
}

// Builds Home Screen
void UComputerWidget::BuildHomeScreen()
{
	HomeScreen = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HomeScreen"));
	ScreenSwitcher->AddChild(HomeScreen);

	HomeFileListSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("HomeFileListSizeBox"));
	HomeFileScrollBox = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("HomeFileScrollBox"));
	HomeFileScrollBox->SetAlwaysShowScrollbar(false);
	HomeFileScrollBox->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);
	HomeFileListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HomeFileListBox"));
	HomeFileScrollBox->AddChild(HomeFileListBox);
	HomeFileListSizeBox->AddChild(HomeFileScrollBox);
	HomeFileListCanvasSlot = HomeScreen->AddChildToCanvas(HomeFileListSizeBox);
	HomeFileListCanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
	HomeFileListCanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
	HomeFileListCanvasSlot->SetPosition(FVector2D(20.f, 90.f));
	HomeFileListCanvasSlot->SetSize(FVector2D(420.f, 320.f));

	UHorizontalBox* BottomBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HomeBottomBar"));
	BottomBarCanvasSlot = HomeScreen->AddChildToCanvas(BottomBar);
	BottomBarCanvasSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
	BottomBarCanvasSlot->SetAlignment(FVector2D(0.f, 1.f));
	BottomBarCanvasSlot->SetPosition(FVector2D(150.f, -5.f));
	BottomBarCanvasSlot->SetSize(FVector2D(150.f, 70.f));

	// ShutDownButton
	ShutDownButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ShutDownButton"));
	UHorizontalBoxSlot* ShutSlot = BottomBar->AddChildToHorizontalBox(ShutDownButton);
	ShutSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ShutDownButton->SetBackgroundColor(FLinearColor(0xb1 / 255.f, 0x9b / 255.f, 0x37 / 255.f, 0.0f));
	UTextBlock* ShutLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ShutLabel"));
	ShutLabel->SetText(FText::FromString(TEXT(" ")));
	FSlateFontInfo ShutFont = ShutLabel->GetFont(); ShutFont.Size = 32; ShutLabel->SetFont(ShutFont);
	ShutLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0x25 / 255.f, 0x25 / 255.f, 0x25 / 255.f, 1.f)));
	ShutLabel->SetJustification(ETextJustify::Center);
	ShutDownButton->AddChild(ShutLabel);
	ShutDownButton->OnClicked.AddDynamic(this, &UComputerWidget::OnShutDownClicked);

	// Progress Text
	ProgressText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ProgressText"));
	ProgressTextCanvasSlot = HomeScreen->AddChildToCanvas(ProgressText);
	ProgressTextCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
	ProgressTextCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
	ProgressTextCanvasSlot->SetPosition(FVector2D(0.f, 20.f));
	ProgressTextCanvasSlot->SetSize(FVector2D(300.f, 50.f));
	FSlateFontInfo ProgFont = ProgressText->GetFont(); ProgFont.Size = 30; ProgressText->SetFont(ProgFont);
	ProgressText->SetColorAndOpacity(ColorLight);
	ProgressText->SetJustification(ETextJustify::Center);

	// Bottom-right / bottom-center prompt box.
	ObjectiveBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("NightObjectiveBox"));
	ObjectiveBoxCanvasSlot = HomeScreen->AddChildToCanvas(ObjectiveBox);
	ObjectiveBoxCanvasSlot->SetAnchors(FAnchors(1.f, 1.f, 1.f, 1.f));
	ObjectiveBoxCanvasSlot->SetAlignment(FVector2D(1.f, 1.f));
	ObjectiveBoxCanvasSlot->SetPosition(FVector2D(-20.f, -20.f));
	ObjectiveBoxCanvasSlot->SetSize(FVector2D(520.f, 150.f));

	NightObjectivePrompt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NightObjectivePrompt"));
	NightObjectivePrompt->SetText(FText::FromString(TEXT("Enter the binary string from the puzzles to complete the night.")));
	NightObjectivePrompt->SetAutoWrapText(true);
	{
		FSlateFontInfo Font = NightObjectivePrompt->GetFont();
		Font.Size = 18;
		NightObjectivePrompt->SetFont(Font);
	}
	NightObjectivePrompt->SetColorAndOpacity(ColorLight);
	ObjectiveBox->AddChildToVerticalBox(NightObjectivePrompt);

	NightObjectiveInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("NightObjectiveInput"));
	NightObjectiveInput->SetHintText(FText::FromString(TEXT("e.g. 10011010101001101100")));
	NightObjectiveInput->SetIsPassword(false);
	NightObjectiveInput->SetJustification(ETextJustify::Left);
	{
		FEditableTextBoxStyle Style = NightObjectiveInput->WidgetStyle;
		FSlateFontInfo FontInfo = Style.TextStyle.Font;
		FontInfo.Size = 22;
		Style.TextStyle.SetFont(FontInfo);
		Style.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		NightObjectiveInput->WidgetStyle = Style;
	}
	ObjectiveBox->AddChildToVerticalBox(NightObjectiveInput);
	NightObjectiveInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNightObjectiveCommitted);
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (!Sub->NightObjectiveInputText.IsEmpty())
			{
				NightObjectiveInput->SetText(FText::FromString(Sub->NightObjectiveInputText));
			}
		}
	}

	NightObjectiveFeedback = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NightObjectiveFeedback"));
	NightObjectiveFeedback->SetText(FText::GetEmpty());
	{
		FSlateFontInfo Font = NightObjectiveFeedback->GetFont();
		Font.Size = 18;
		NightObjectiveFeedback->SetFont(Font);
	}
	NightObjectiveFeedback->SetColorAndOpacity(ColorLight);
	ObjectiveBox->AddChildToVerticalBox(NightObjectiveFeedback);

	NightObjectiveCompletionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NightObjectiveCompletionText"));
	NightObjectiveCompletionText->SetText(FText::GetEmpty());
	{
		FSlateFontInfo Font = NightObjectiveCompletionText->GetFont();
		Font.Size = 40;
		NightObjectiveCompletionText->SetFont(Font);
	}
	NightObjectiveCompletionText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
	NightObjectiveCompletionText->SetJustification(ETextJustify::Center);
	NightObjectiveCompletionText->SetVisibility(ESlateVisibility::Collapsed);

	CompletionBannerCanvasSlot = HomeScreen->AddChildToCanvas(NightObjectiveCompletionText);
	CompletionBannerCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
	CompletionBannerCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
	CompletionBannerCanvasSlot->SetPosition(FVector2D(0.f, 45.f));
	CompletionBannerCanvasSlot->SetSize(FVector2D(900.f, 90.f));
	CompletionBannerCanvasSlot->SetZOrder(9999);
}

void UComputerWidget::OnNightObjectiveCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}

	int32 ActiveNightNumber = 1;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			ActiveNightNumber = FMath::Max(1, Flow->GetActiveNightNumber());
		}
	}

	FString Input = Text.ToString();
	Input = Input.TrimStartAndEnd();
	Input.ReplaceInline(TEXT(" "), TEXT(""));
	Input.ReplaceInline(TEXT("\t"), TEXT(""));
	Input.ReplaceInline(TEXT("\n"), TEXT(""));
	Input.ReplaceInline(TEXT("\r"), TEXT(""));

	if (Input.IsEmpty())
	{
		UpdateNightObjectiveFeedback(TEXT(""), ColorLight);
		HideNightObjectiveCompletionBanner();
		return;
	}

	if (Input.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		UpdateNightObjectiveFeedback(FString::Printf(TEXT("BYPASS accepted. Night %d completed!"), ActiveNightNumber), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
		ShowNightObjectiveCompletionBanner(FString::Printf(TEXT("NIGHT %d COMPLETE"), ActiveNightNumber));
		CompleteNightFromComputerObjective();
		return;
	}

	// allow only 0/1
	for (TCHAR C : Input)
	{
		if (C != '0' && C != '1')
		{
			UpdateNightObjectiveFeedback(TEXT("Input must be binary (0/1) or BYPASS."), FLinearColor(1.f, 0.3f, 0.3f, 1.f));
		HideNightObjectiveCompletionBanner();
			return;
		}
	}

	const FString Expected = BuildExpectedBinaryString();
	if (Expected.Len() != 20)
	{
		UpdateNightObjectiveFeedback(TEXT("Not all puzzle codes have been revealed yet."), FLinearColor(1.f, 0.75f, 0.2f, 1.f));
		HideNightObjectiveCompletionBanner();
		return;
	}

	if (Input.Equals(Expected, ESearchCase::CaseSensitive))
	{
		UpdateNightObjectiveFeedback(FString::Printf(TEXT("Correct. Night %d completed!"), ActiveNightNumber), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
		ShowNightObjectiveCompletionBanner(FString::Printf(TEXT("NIGHT %d COMPLETE"), ActiveNightNumber));
		CompleteNightFromComputerObjective();
	}
	else
	{
		UpdateNightObjectiveFeedback(TEXT("Incorrect binary string."), FLinearColor(1.f, 0.3f, 0.3f, 1.f));
		HideNightObjectiveCompletionBanner();
	}
}

// Builds Editor Screen
void UComputerWidget::BuildEditorScreen()
{
    EditorScreen = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("EditorScreen"));
    ScreenSwitcher->AddChild(EditorScreen);
    EditorSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("EditorSizeBox"));
    {
        EditorCanvasSlot = EditorScreen->AddChildToCanvas(EditorSizeBox);
        EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
        EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        EditorCanvasSlot->SetPosition(FVector2D(0.f, 0.f));
        EditorCanvasSlot->SetSize(FVector2D(1000.f, 700.f));

        EditorSizeBox->SetWidthOverride(1000.f);
        EditorSizeBox->SetHeightOverride(700.f);
    }

    EditorPanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EditorPanelBorder"));
    EditorPanelBorder->SetBrushColor(ColorPanel);
    EditorPanelBorder->SetPadding(FMargin(16.f));
    EditorSizeBox->AddChild(EditorPanelBorder);

    UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("EditorVBox"));
    EditorPanelBorder->SetContent(VBox);

    TitleBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TitleBar"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(TitleBar);
        VSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
    }

    FileTitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FileTitleText"));
    {
        UHorizontalBoxSlot* HSlot = TitleBar->AddChildToHorizontalBox(FileTitleText);
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        FileTitleText->SetText(FText::FromString(TEXT("")));
        FSlateFontInfo Font = FileTitleText->GetFont(); Font.Size = 30; FileTitleText->SetFont(Font);
        FileTitleText->SetColorAndOpacity(ColorLight);
        FileTitleText->SetJustification(ETextJustify::Left);
    }

    ExitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ExitButton"));
    {
        UHorizontalBoxSlot* HSlot = TitleBar->AddChildToHorizontalBox(ExitButton);
        HSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));

        ExitButton->SetBackgroundColor(ColorAccent);

        UTextBlock* ExitLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ExitLabel"));
        ExitLabel->SetText(FText::FromString(TEXT("Exit")));
        FSlateFontInfo Font = ExitLabel->GetFont(); Font.Size = 24; ExitLabel->SetFont(Font);
        ExitLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        ExitLabel->SetJustification(ETextJustify::Center);
        ExitButton->AddChild(ExitLabel);
    }

    CodeBgBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CodeBgBorder"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(CodeBgBorder);
        VSlot->SetPadding(FMargin(0.f));
        VSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        CodeBgBorder->SetBrushColor(ColorLight);
        CodeBgBorder->SetPadding(FMargin(16.f));
    }

    CodeScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("CodeScroll"));
    CodeBgBorder->SetContent(CodeScroll);

    FileBodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FileBodyText"));
    {
        FileBodyText->SetAutoWrapText(false);
        FSlateFontInfo CodeFont = FileBodyText->GetFont();
        CodeFont.Size = 24;
        FileBodyText->SetFont(CodeFont);
        FileBodyText->SetJustification(ETextJustify::Left);
        FileBodyText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    }
    CodeScroll->AddChild(FileBodyText);

    // Add the check answer button
    UHorizontalBox* BottomBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("BottomBar"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(BottomBar);
        VSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
    }

    CheckAnswerButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CheckAnswerButton"));
    {
        UHorizontalBoxSlot* HSlot = BottomBar->AddChildToHorizontalBox(CheckAnswerButton);
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        CheckAnswerButton->SetBackgroundColor(FLinearColor(0.2f, 0.8f, 0.3f, 1.f));

        UTextBlock* CheckLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CheckLabel"));
        CheckLabel->SetText(FText::FromString(TEXT("Check Answer")));
        FSlateFontInfo Font = CheckLabel->GetFont(); Font.Size = 24; CheckLabel->SetFont(Font);
        CheckLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        CheckLabel->SetJustification(ETextJustify::Center);
        CheckAnswerButton->AddChild(CheckLabel);
    }

    FeedbackText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FeedbackText"));
    {
        UHorizontalBoxSlot* HSlot = BottomBar->AddChildToHorizontalBox(FeedbackText);
        HSlot->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        FeedbackText->SetText(FText::FromString(TEXT("")));
        FSlateFontInfo Font = FeedbackText->GetFont(); Font.Size = 28; FeedbackText->SetFont(Font);
        FeedbackText->SetColorAndOpacity(ColorLight);
        FeedbackText->SetJustification(ETextJustify::Left);
    }
}

// Builds Home screen file buttons based on progress
void UComputerWidget::PopulateHomeButtons()
{
	if (!HomeFileListBox) return;

	HomeFileListBox->ClearChildren();
	HomeFileButtons.Empty();

	int32 NumPuzzles = FMath::Clamp<int32>(FMath::Min(CurrentProgress, MaxPuzzleCount), 1, MaxPuzzleCount);
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn()))
	{
		if (Bryce->IsTutorialActive())
		{
			NumPuzzles = 1;
		}
	}

	for (int32 i = 1; i <= NumPuzzles; ++i)
	{
		EComputerFile File = static_cast<EComputerFile>(static_cast<uint8>(i));
		const FString Name = GetFileName(File);
		if (Name.IsEmpty()) continue;

		const bool bCompleted = (i < CurrentProgress);
		const FString Bin = (bCompleted && !bIsTutorialMode) ? EnsureBinaryCodeForFile(File) : FString();

		UFileButtonWidget* FileButton = CreateWidget<UFileButtonWidget>(this, UFileButtonWidget::StaticClass());
		if (!FileButton) continue;
		FileButton->Setup(File, this, Bin);
		UVerticalBoxSlot* ButtonSlot = HomeFileListBox->AddChildToVerticalBox(FileButton);
		ButtonSlot->SetHorizontalAlignment(HAlign_Center);
		ButtonSlot->SetVerticalAlignment(VAlign_Top);
		ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		HomeFileButtons.Add(FileButton);
	}

	if (ProgressText)
	{
		ProgressText->SetText(FText::FromString(FString::Printf(TEXT("Progress: %d/%d"), NumPuzzles, MaxPuzzleCount)));
	}

	if (ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == HomeScreen)
	{
		UpdateResponsiveLayout(true);
	}
}

FString UComputerWidget::GetFileName(EComputerFile File)
{
	switch (File)
	{
	case EComputerFile::SumCpp: return bIsTutorialMode ? TEXT("helloworld.py") : TEXT("sum.cpp");
	case EComputerFile::FibCpp: return TEXT("maze.exe");
	case EComputerFile::SeventeenC: return TEXT("Seventeen.c");
	// case EComputerFile::FactCpp: return TEXT("fact.cpp");
	case EComputerFile::PrimeCpp: return TEXT("prime.cpp");
	case EComputerFile::SlideCpp: return TEXT("slide.cpp");
	default: return TEXT("");
	}
}

// Displays Home Screen
void UComputerWidget::ShowHome()
{
	SetLastScreenHomeInSubsystem();
	ScreenSwitcher->SetActiveWidget(HomeScreen);
	PopulateHomeButtons();
	ExitMazeMode();
	UpdateResponsiveLayout(true);
}

// Displays file editor
void UComputerWidget::ShowEditor(EComputerFile FileToShow)
{
	CacheCurrentEditorInputsToSubsystem();
	SetLastScreenEditorInSubsystem(FileToShow);
	if (FileToShow == EComputerFile::FibCpp)
	{
		EnterMazeMode();
		return;
	}
	ExitMazeMode();
	CurrentFile = FileToShow;
	ScreenSwitcher->SetActiveWidget(EditorScreen);
	LoadFile(FileToShow);
	if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("")));
	UpdateSubmitButtonVisibility();
	UpdateResponsiveLayout(true);
}


#if WITH_DEV_AUTOMATION_TESTS
void UComputerWidget::InitTest()
{
	if (!WidgetTree || !ScreenSwitcher || !HomeScreen || !EditorScreen)
	{
		RebuildWidget();
	}
}

void UComputerWidget::ShowHomeTest()
{
	ShowHome();
}

bool UComputerWidget::IsEditorVisibleTest() const
{
	return ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen;
}

bool UComputerWidget::IsHomeVisibleTest() const
{
	return ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == HomeScreen;
}

FString UComputerWidget::GetDisplayedFileNameTest() const
{
	return FileTitleText ? FileTitleText->GetText().ToString() : FString();
}

int32 UComputerWidget::GetAnswerBoxCountTest() const
{
	return AnswerBoxes.Num();
}

void UComputerWidget::SetAnswerTextTest(int32 Index, const FString& Text)
{
	if (AnswerBoxes.IsValidIndex(Index) && AnswerBoxes[Index])
	{
		AnswerBoxes[Index]->SetText(FText::FromString(Text));
	}
}

bool UComputerWidget::ValidateAnswersTest()
{
	return ValidateAnswers();
}

bool UComputerWidget::CheckBypassTest() const
{
	return CheckBypass();
}

bool UComputerWidget::IsSubmitButtonVisibleTest() const
{
	return CheckAnswerButton && CheckAnswerButton->GetVisibility() == ESlateVisibility::Visible;
}
#endif

// Opens File
void UComputerWidget::LoadFile(EComputerFile FileToShow)
{
	FeedbackIcons.Empty();
    if (!FileBodyText) return;
    
    // Clear previous answer boxes and feedback
    AnswerBoxes.Empty();
    if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("")));
	if (CodeScroll)
	{
		CodeScroll->ClearChildren();
		const bool bSinglePaneTutorialFile = bIsTutorialMode && FileToShow == EComputerFile::SumCpp;
		CodeScroll->SetScrollBarVisibility(bSinglePaneTutorialFile ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
    
	// Create vertical box for code lines
	UVerticalBox* CodeVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CodeVBox"));
	CodeScroll->AddChild(CodeVBox);

	const bool bFileCompleted = (static_cast<int32>(FileToShow) < CurrentProgress);

	switch (FileToShow)
	{
		case EComputerFile::SumCpp:
			if (bIsTutorialMode)
				BuildHelloWorldPy(CodeVBox, bFileCompleted);
			else
				BuildSumCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::FibCpp:
			BuildFibCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::SeventeenC:
			BuildSeventeenC(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::PrimeCpp:
			BuildPrimeCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::SlideCpp:
			BuildSlideCpp(CodeVBox, bFileCompleted);
			break;
		default:
			break;
	}

	RestoreCachedInputsForFile(FileToShow);
}


// Changed TEXT -> AddCodeLine for function calling and more control over text
void UComputerWidget::AddCodeLine(UVerticalBox* Parent, const FString& Code)
{
    AddCodeLineWithFontSize(Parent, Code, 24);
}

void UComputerWidget::AddCodeLineWithFontSize(UVerticalBox* Parent, const FString& Code, int32 FontSize)
{
    UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Line->SetText(FText::FromString(Code));
    Line->SetAutoWrapText(false);
    FSlateFontInfo Font = Line->GetFont();
    Font.Size = FontSize;
    Line->SetFont(Font);
    Line->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    Parent->AddChildToVerticalBox(Line);
}

// Similar to above but allows the text box to be inserted withen same line
void UComputerWidget::AddCodeSegment(UHorizontalBox* Parent, const FString& Code)
{
    UTextBlock* Segment = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Segment->SetText(FText::FromString(Code));
    Segment->SetAutoWrapText(false);
    FSlateFontInfo Font = Segment->GetFont();
    Font.Size = 24;
    Segment->SetFont(Font);
    Segment->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    
    UHorizontalBoxSlot* HSlot = Parent->AddChildToHorizontalBox(Segment);
    HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
}

void UComputerWidget::AddCorrectAnswerSegment(UHorizontalBox* Parent, const FString& AnswerText)
{
    UTextBlock* Segment = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Segment->SetText(FText::FromString(AnswerText));
    Segment->SetAutoWrapText(false);
    FSlateFontInfo Font = Segment->GetFont();
    Font.Size = 24;
    Segment->SetFont(Font);
    Segment->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f)); // green for completed answer
    USizeBox* SizeWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
    SizeWrapper->SetMinDesiredWidth(150.f);
    SizeWrapper->AddChild(Segment);
    UHorizontalBoxSlot* HSlot = Parent->AddChildToHorizontalBox(SizeWrapper);
    HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
    HSlot->SetPadding(FMargin(0.f));
}

// Sets up the blank fillable box - added more functionality in terms of text customizations
UEditableTextBox* UComputerWidget::AddAnswerBox(UHorizontalBox* Parent)
{
    UEditableTextBox* AnswerBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());

    AnswerBox->SetHintText(FText::FromString(TEXT("???")));
    AnswerBox->SetJustification(ETextJustify::Center);

    FEditableTextBoxStyle Style = AnswerBox->WidgetStyle;
    FSlateFontInfo FontInfo = Style.TextStyle.Font;
    FontInfo.Size = 24;
    Style.TextStyle.SetFont(FontInfo);
    Style.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
    AnswerBox->WidgetStyle = Style;

    USizeBox* SizeWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
    SizeWrapper->SetMinDesiredWidth(150.f);
    SizeWrapper->AddChild(AnswerBox);

    UHorizontalBoxSlot* HSlot = Parent->AddChildToHorizontalBox(SizeWrapper);
    HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
    HSlot->SetPadding(FMargin(0.f));

    // Add feedback icon next to the box
    UTextBlock* FeedbackIcon = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    FeedbackIcon->SetText(FText::FromString(TEXT("")));
    FSlateFontInfo IconFont = FeedbackIcon->GetFont();
    IconFont.Size = 28;
    FeedbackIcon->SetFont(IconFont);
    FeedbackIcon->SetVisibility(ESlateVisibility::Hidden);

    UHorizontalBoxSlot* IconSlot = Parent->AddChildToHorizontalBox(FeedbackIcon);
    IconSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
    IconSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));

    FeedbackIcons.Add(FeedbackIcon);

    return AnswerBox;
}

void UComputerWidget::EnterMazeMode()
{
	CurrentFile = EComputerFile::FibCpp;
	bMazeModeActive = true;
	UpdateSubmitButtonVisibility();

	if (ScreenSwitcher)
	{
		ScreenSwitcher->SetActiveWidget(EditorScreen);
	}

	if (FileTitleText)
	{
		FileTitleText->SetText(FText::FromString(TEXT("maze.exe")));
	}

	MazeRenderText = nullptr;

	if (CodeScroll)
	{
		CodeScroll->ClearChildren();
		CodeScroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);

		MazeRenderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MazeRenderText"));

		FSlateFontInfo MazeFont = FCoreStyle::GetDefaultFontStyle("Mono", 10);
		MazeRenderText->SetFont(MazeFont);
		
		MazeRenderText->SetAutoWrapText(false);
		MazeRenderText->SetLineHeightPercentage(1.0f);
		MazeRenderText->SetJustification(ETextJustify::Left);
		MazeRenderText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));

		CodeScroll->AddChild(MazeRenderText);
	}

	MazeGame.Reset();
	UpdateMazeRender();

	SetKeyboardFocus();
}

void UComputerWidget::ExitMazeMode()
{
	bMazeModeActive = false;
	MazeRenderText = nullptr;

	if (CodeScroll)
	{
		CodeScroll->SetScrollBarVisibility(ESlateVisibility::Visible);
	}
}

void UComputerWidget::UpdateMazeRender()
{
	if (!bMazeModeActive || !MazeRenderText)
	{
		return;
	}

	MazeRenderText->SetText(FText::FromString(MazeGame.BuildGridText()));

	if (FeedbackText)
	{
		FString HudText = FString::Printf(
			TEXT("%s\nNext remap in: %.1f s"),
			*MazeGame.BuildControlsText(),
			MazeGame.GetSecondsUntilRemap());

		if (MazeGame.IsCompleted())
		{
			HudText += TEXT("\nMaze complete.");
			FeedbackText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
			
			if (CurrentProgress == static_cast<int32>(EComputerFile::FibCpp))
			{
				EnsureBinaryCodeForFile(EComputerFile::FibCpp);
				OnPuzzleCompleted.Broadcast(EComputerFile::FibCpp);

				if (CurrentProgress <= MaxPuzzleCount)
				{
					CurrentProgress++;
					if (CurrentProgress == AllPuzzlesCompleteProgressValue)
					{
						OnAllPuzzlesCompleted.Broadcast();
					}
				}

				SaveProgress();
				PopulateHomeButtons();
				UpdateSubmitButtonVisibility();
			}
		}
		else
		{
			FeedbackText->SetColorAndOpacity(ColorLight);
		}

		FeedbackText->SetText(FText::FromString(HudText));
	}
}

void UComputerWidget::OnExitClicked()
{
	CacheCurrentEditorInputsToSubsystem();
	ShowHome();
}

void UComputerWidget::OnShutDownClicked()
{
	CloseComputer();
}

// Reset button no longer used; handler kept as no-op for any remaining bindings.
void UComputerWidget::OnResetClicked()
{
	// (Reset UI and logic removed.)
}

// On button click check answer
void UComputerWidget::OnCheckAnswerClicked()
{
    ValidateAnswers();
}

void UComputerWidget::OnSeventeenHintClicked()
{
	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("use 1's and 0's")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.5f, 1.f));
	}
}

void UComputerWidget::OnSeventeenBoxTextChanged(const FText& Text)
{
	for (UEditableTextBox* Box : AnswerBoxes)
	{
		if (!Box) continue;
		FString Current = Box->GetText().ToString();
		if (Current.Len() > 1)
		{
			Box->SetText(FText::FromString(Current.Right(1)));
		}
	}
}

// "BYPASS" puzzle cheat answer
bool UComputerWidget::CheckBypass() const
{
	for (const UEditableTextBox* Box : AnswerBoxes)
	{
		if (Box)
		{
			FString UserAnswer = Box->GetText().ToString().TrimStartAndEnd();
			UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT(""));
			if (UserAnswer.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
	}
	return false;
}


// Validate the answer put in box
bool UComputerWidget::ValidateAnswers()
{
    TArray<bool> BoxResults;
    bool bAllCorrect = false;
	
	if ( CheckBypass() )
	{
		const int32 PrevProgress = CurrentProgress;
		for (int32 i = 0; i < AnswerBoxes.Num(); ++i)
		{
			BoxResults.Add(true);
		}
		ShowFeedback(true, BoxResults);
		const bool bAlreadyCompleted = (static_cast<int32>(CurrentFile) < PrevProgress);
		const bool bAdvanced = (CurrentProgress != PrevProgress);
		const bool bSuccess = bAlreadyCompleted || bAdvanced;
		OnAnswerValidated.Broadcast(bSuccess);
		UpdateSubmitButtonVisibility();
		return bSuccess;
	}
	
    if (CurrentFile == EComputerFile::SumCpp && bIsTutorialMode)
    {
        if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT(""));

            bool bCorrect = UserAnswer.Equals(TEXT("world"), ESearchCase::IgnoreCase);
            BoxResults.Add(bCorrect);
            bAllCorrect = bCorrect;
        }
    }
    else if (CurrentFile == EComputerFile::SumCpp)
    {
        if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT(""));

            bool bCorrect = (UserAnswer.Equals(TEXT("x+y"), ESearchCase::IgnoreCase) ||
                           UserAnswer.Equals(TEXT("y+x"), ESearchCase::IgnoreCase));
            BoxResults.Add(bCorrect);
            bAllCorrect = bCorrect;
        }
    }
    else if (CurrentFile == EComputerFile::FibCpp)
    {
        if (AnswerBoxes.Num() >= 2 && AnswerBoxes[0] && AnswerBoxes[1])
        {
            FString Answer1 = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            Answer1 = Answer1.Replace(TEXT(" "), TEXT(""));

            FString Answer2 = AnswerBoxes[1]->GetText().ToString().TrimStartAndEnd();

            bool bFirstCorrect = (Answer1.Equals(TEXT("fib(n-1)+fib(n-2)"), ESearchCase::IgnoreCase) ||
                                 Answer1.Equals(TEXT("fib(n-2)+fib(n-1)"), ESearchCase::IgnoreCase));

            bool bSecondCorrect = Answer2.IsNumeric() && FCString::Atoi(*Answer2) > 0;

            BoxResults.Add(bFirstCorrect);
            BoxResults.Add(bSecondCorrect);
            bAllCorrect = bFirstCorrect && bSecondCorrect;
        }
    }
    else if (CurrentFile == EComputerFile::SeventeenC)
    {
        // Seventeen in binary = 10001 (5 digits, one box per digit)
        const TCHAR* Expected = TEXT("10001");
        const int32 ExpectedLen = 5;
        if (AnswerBoxes.Num() >= ExpectedLen)
        {
            bAllCorrect = true;
            for (int32 i = 0; i < ExpectedLen && AnswerBoxes[i]; ++i)
            {
                FString Digit = AnswerBoxes[i]->GetText().ToString().TrimStartAndEnd();
                bool bCorrect = (Digit.Len() == 1 && Digit[0] == Expected[i]);
                BoxResults.Add(bCorrect);
                if (!bCorrect) bAllCorrect = false;
            }
        }
    }
    else if (CurrentFile == EComputerFile::PrimeCpp)
    {
        if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT(""));

            bool bCorrect = UserAnswer.Equals(TEXT("n"), ESearchCase::IgnoreCase);
            BoxResults.Add(bCorrect);
            bAllCorrect = bCorrect;
        }
    }

    ShowFeedback(bAllCorrect, BoxResults);
    OnAnswerValidated.Broadcast(bAllCorrect);
    return bAllCorrect;
}

void UComputerWidget::ShowFeedback(bool bCorrect, const TArray<bool>& BoxResults)
{
    if (!FeedbackText) return;

    // Individual Box feedback icons
    for (int32 i = 0; i < BoxResults.Num() && i < FeedbackIcons.Num(); i++)
    {
        if (FeedbackIcons[i])
        {
            if (BoxResults[i])
            {
                FeedbackIcons[i]->SetText(FText::FromString(TEXT("✓")));
                FeedbackIcons[i]->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
            }
            else
            {
                FeedbackIcons[i]->SetText(FText::FromString(TEXT("✗")));
                FeedbackIcons[i]->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
            }
            FeedbackIcons[i]->SetVisibility(ESlateVisibility::Visible);
        }
    }
	
    if (bCorrect)
    {
        FeedbackText->SetText(FText::FromString(TEXT("✓ Correct!")));
        FeedbackText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f)); // Green
    	
    	// Updates and saves Puzzle Progress
	    if (static_cast<int32>(CurrentFile) == CurrentProgress)
    	{
			// show 4 bit string
			EnsureBinaryCodeForFile(CurrentFile);

			// One-time reward for completing sum.cpp depends on whether we're in the tutorial.
			if (CurrentFile == EComputerFile::SumCpp)
			{
				ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn());
				if (!Bryce)
				{
					FeedbackText->SetText(FText::FromString(TEXT("Reward failed: no player pawn")));
					FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
					return; // don't advance progress
				}

				const bool bTutorial = Bryce->IsTutorialActive();
				if (bTutorial)
				{
					if (!bTutorialCircuitRewardGranted)
					{
						// Tutorial reward for sum.cpp: Cable (player already starts with Circuit + Plastic).
						const FName CableId = TEXT("cable");
						const FText CableName = FText::FromString(TEXT("Cable"));
						const bool bAdded = Bryce->GiveItemById(CableId, 1, CableName);
						if (!bAdded)
						{
							FeedbackText->SetText(FText::FromString(TEXT("Inventory full: can't claim Cable.")));
							FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
							return; // don't advance progress
						}
						bTutorialCircuitRewardGranted = true;
						ShowTutorialOverlay(TEXT("Check your Inventory"));
					}
				}
				else
				{
					// Night 1+ reward: Battery
					if (!bSumBatteryRewardGranted)
					{
						const bool bAdded = Bryce->GiveItemById(Bryce->GetBatteryItemId(), 1, Bryce->GetBatteryDisplayName());
						if (!bAdded)
						{
							FeedbackText->SetText(FText::FromString(TEXT("Inventory full: can't claim Battery.")));
							FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
							return; // don't advance progress
						}
						bSumBatteryRewardGranted = true;
						Bryce->ShowGameNotification(FText::FromString(TEXT("Check your inventory")));
					}
				}
			}


    		OnPuzzleCompleted.Broadcast(CurrentFile);
			if (CurrentProgress <= MaxPuzzleCount)
			{
				CurrentProgress++;
				if (CurrentProgress == AllPuzzlesCompleteProgressValue)
				{
					OnAllPuzzlesCompleted.Broadcast();
				}
			}
    		SaveProgress();
    		UpdateSubmitButtonVisibility();
    	}
    }
    else
    {
        FeedbackText->SetText(FText::FromString(TEXT("✗ Incorrect.")));
        FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f)); // Red
    }
}

void UComputerWidget::UpdateSubmitButtonVisibility()
{
	if (CheckAnswerButton)
	{
		// Only show submit when this file is the current puzzle to solve (not yet completed).
		// Sliding puzzle is interactive and auto-completes when solved.
		const bool bIsAllDone = (CurrentProgress >= AllPuzzlesCompleteProgressValue);
		const bool bShowSubmit = (!bIsAllDone && CurrentFile != EComputerFile::None && CurrentFile != EComputerFile::SlideCpp && !bMazeModeActive
			&& static_cast<int32>(CurrentFile) == CurrentProgress);
		CheckAnswerButton->SetVisibility(bShowSubmit ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

// Save Progress
void UComputerWidget::SaveProgress()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			Sub->PuzzleProgress = FMath::Clamp<int32>(CurrentProgress, 1, AllPuzzlesCompleteProgressValue);
			Sub->bSumBatteryRewardGranted = bSumBatteryRewardGranted;
			Sub->bTutorialCircuitRewardGranted = bTutorialCircuitRewardGranted;
		}
	}
}

void UComputerWidget::CacheCurrentEditorInputsToSubsystem()
{
	if (!GetGameInstance()) return;
	UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return;
	if (CurrentFile != EComputerFile::None && AnswerBoxes.Num() > 0)
	{
		FComputerFileRuntimeState& State = Sub->FileRuntimeStates.FindOrAdd(CurrentFile);
		State.AnswerTexts.Empty();
		for (UEditableTextBox* Box : AnswerBoxes)
		{
			State.AnswerTexts.Add(Box ? Box->GetText().ToString() : FString());
		}
	}
	
	if (CurrentFile == EComputerFile::SlideCpp)
	{
		CacheSlidingStateToSubsystem();
	}
}

void UComputerWidget::RestoreCachedInputsForFile(EComputerFile FileToShow)
{
	if (!GetGameInstance()) return;
	UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return;

	if (AnswerBoxes.Num() > 0)
	{
		if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(FileToShow))
		{
			for (int32 i = 0; i < AnswerBoxes.Num() && i < State->AnswerTexts.Num(); ++i)
			{
				if (AnswerBoxes[i])
				{
					AnswerBoxes[i]->SetText(FText::FromString(State->AnswerTexts[i]));
				}
			}
		}
	}
}

void UComputerWidget::SetLastScreenHomeInSubsystem()
{
	if (!GetGameInstance()) return;
	if (UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>())
	{
		Sub->bWasInEditorLastTime = false;
		Sub->LastOpenFile = EComputerFile::None;
	}
}

void UComputerWidget::SetLastScreenEditorInSubsystem(EComputerFile FileToShow)
{
	if (!GetGameInstance()) return;
	if (UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>())
	{
		Sub->bWasInEditorLastTime = true;
		Sub->LastOpenFile = FileToShow;
	}
}

FString UComputerWidget::GenerateRandom4BitCode() const
{
	const int32 Value = FMath::RandRange(0, 15);
	FString Bits;
	Bits.Reserve(4);
	for (int32 i = 3; i >= 0; --i)
	{
		Bits.AppendChar(((Value >> i) & 1) ? '1' : '0');
	}
	return Bits;
}

FString UComputerWidget::GetBinaryCodeForFile(EComputerFile File) const
{
	if (!GetGameInstance()) return FString();
	const UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return FString();
	const int32 Index = static_cast<int32>(File) - 1;
	if (Index < 0 || Index >= MaxPuzzleCount) return FString();
	return Sub->PuzzleBinaryCodes.IsValidIndex(Index) ? Sub->PuzzleBinaryCodes[Index] : FString();
}

FString UComputerWidget::EnsureBinaryCodeForFile(EComputerFile File)
{
	if (!GetGameInstance()) return FString();
	UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return FString();
	if (Sub->PuzzleBinaryCodes.Num() < MaxPuzzleCount)
	{
		Sub->PuzzleBinaryCodes.SetNum(MaxPuzzleCount);
	}

	const int32 Index = static_cast<int32>(File) - 1;
	if (Index < 0 || Index >= MaxPuzzleCount)
	{
		return FString();
	}

	if (Sub->PuzzleBinaryCodes[Index].IsEmpty())
	{
		Sub->PuzzleBinaryCodes[Index] = GenerateRandom4BitCode();
	}
	return Sub->PuzzleBinaryCodes[Index];
}

FString UComputerWidget::BuildExpectedBinaryString() const
{
	if (!GetGameInstance()) return FString();
	const UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return FString();
	if (Sub->PuzzleBinaryCodes.Num() < MaxPuzzleCount) return FString();

	FString Out;
	Out.Reserve(MaxPuzzleCount * 4);
	for (int32 i = 0; i < MaxPuzzleCount; ++i)
	{
		const FString& Code = Sub->PuzzleBinaryCodes[i];
		if (Code.Len() != 4)
		{
			return FString();
		}
		Out += Code;
	}
	return Out;
}

void UComputerWidget::UpdateNightObjectiveFeedback(const FString& Msg, const FLinearColor& Color)
{
	if (!NightObjectiveFeedback) return;
	NightObjectiveFeedback->SetText(FText::FromString(Msg));
	NightObjectiveFeedback->SetColorAndOpacity(Color);
}



void UComputerWidget::ShowNightObjectiveCompletionBanner(const FString& Msg)
{
	if (!NightObjectiveCompletionText)
	{
		return;
	}
	NightObjectiveCompletionText->SetText(FText::FromString(Msg));
	NightObjectiveCompletionText->SetVisibility(ESlateVisibility::Visible);
	
	if (NightObjectiveInput)
	{
		NightObjectiveInput->SetIsReadOnly(true);
		NightObjectiveInput->SetIsEnabled(false);
	}
}

void UComputerWidget::HideNightObjectiveCompletionBanner()
{
	if (NightObjectiveCompletionText)
	{
		NightObjectiveCompletionText->SetVisibility(ESlateVisibility::Collapsed);
	}
	
	if (NightObjectiveInput)
	{
		NightObjectiveInput->SetIsReadOnly(false);
		NightObjectiveInput->SetIsEnabled(true);
	}
}

void UComputerWidget::CompleteNightFromComputerObjective()
{
	if (ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn()))
	{
		if (Bryce->IsTutorialActive())
		{
			UpdateNightObjectiveFeedback(TEXT("Finish the tutorial first."), FLinearColor(1.f, 0.75f, 0.2f, 1.f));
			return;
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			PersistRuntimeState();
			Flow->CompleteActiveNightFromObjective();
		}
	}
}

void UComputerWidget::ShowTutorialOverlay(const FString& Msg)
{
	if (TutorialOverlayText)
	{
		TutorialOverlayText->SetText(FText::FromString(Msg));
	}
	if (TutorialOverlayBorder)
	{
		TutorialOverlayBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UComputerWidget::HideTutorialOverlay()
{
	if (TutorialOverlayBorder)
	{
		TutorialOverlayBorder->SetVisibility(ESlateVisibility::Collapsed);
	}
}
