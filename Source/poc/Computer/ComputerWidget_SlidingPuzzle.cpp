// ComputerWidget_SlidingPuzzle.cpp
#include "ComputerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "ComputerProgressSubsystem.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

static constexpr int32 SLIDE_GRID_SIZE = 3;
static constexpr int32 SLIDE_TILE_COUNT = 9;

void UComputerWidget::BuildSlideCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("slide.cpp")));
    
    AddCodeLine(CodeVBox, TEXT("// FINAL TASK: Order the numbers like a keypad. I.E, the top row should be 1 2 3."));
    AddCodeLine(CodeVBox, TEXT("// Click a tile next to the empty slot to slide it."));
    AddCodeLine(CodeVBox, TEXT(""));
    
    EnsureSlidingStateInitialized();

    const bool bInteractable = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);

    SlidingGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("SlidingGrid"));
    SlidingGrid->SetSlotPadding(FMargin(6.f));
    {
        UVerticalBoxSlot* GridSlot = CodeVBox->AddChildToVerticalBox(SlidingGrid);
        GridSlot->SetHorizontalAlignment(HAlign_Center);
        GridSlot->SetVerticalAlignment(VAlign_Center);
        GridSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 16.f));
    }

    SlidingButtons.SetNum(SLIDE_TILE_COUNT);
    SlidingTileBorders.SetNum(SLIDE_TILE_COUNT);
    SlidingTileLabels.SetNum(SLIDE_TILE_COUNT);

    for (int32 Index = 0; Index < SLIDE_TILE_COUNT; ++Index)
    {
        const int32 Row = Index / SLIDE_GRID_SIZE;
        const int32 Col = Index % SLIDE_GRID_SIZE;

        USizeBox* TileSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("SlideTileSize_%d"), Index));
        TileSize->SetWidthOverride(150.f);
        TileSize->SetHeightOverride(150.f);

        UButton* TileButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("SlideTileButton_%d"), Index));
        TileButton->SetIsEnabled(bInteractable);
        TileButton->SetBackgroundColor(FLinearColor::Transparent);
        
        switch (Index)
        {
        case 0: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile0); break;
        case 1: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile1); break;
        case 2: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile2); break;
        case 3: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile3); break;
        case 4: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile4); break;
        case 5: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile5); break;
        case 6: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile6); break;
        case 7: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile7); break;
        case 8: TileButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideTile8); break;
        default: break;
        }

        UBorder* TileBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("SlideTileBorder_%d"), Index));
        TileBorder->SetPadding(FMargin(0.f));
        TileBorder->SetHorizontalAlignment(HAlign_Fill);
        TileBorder->SetVerticalAlignment(VAlign_Fill);

        UTextBlock* TileLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("SlideTileLabel_%d"), Index));
        TileLabel->SetJustification(ETextJustify::Center);
        FSlateFontInfo Font = TileLabel->GetFont();
        Font.Size = 42;
        TileLabel->SetFont(Font);
        TileLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        TileBorder->SetContent(TileLabel);

        TileButton->AddChild(TileBorder);
        TileSize->AddChild(TileButton);

		UUniformGridSlot* GridSlot = SlidingGrid->AddChildToUniformGrid(TileSize, Row, Col);
		GridSlot->SetHorizontalAlignment(HAlign_Fill);
		GridSlot->SetVerticalAlignment(VAlign_Fill);

        SlidingButtons[Index] = TileButton;
        SlidingTileBorders[Index] = TileBorder;
        SlidingTileLabels[Index] = TileLabel;
    }
    // shuffle button
    SlideShuffleButton = nullptr;
    if (!bCompleted)
    {
        UHorizontalBox* Controls = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SlideControls"));
        {
            UVerticalBoxSlot* ControlsSlot = CodeVBox->AddChildToVerticalBox(Controls);
            ControlsSlot->SetHorizontalAlignment(HAlign_Center);
            ControlsSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
        }

        SlideShuffleButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SlideShuffleButton"));
        {
            UHorizontalBoxSlot* HSlot = Controls->AddChildToHorizontalBox(SlideShuffleButton);
            HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
            SlideShuffleButton->SetBackgroundColor(FLinearColor(0.95f, 0.75f, 0.25f, 1.f));
            SlideShuffleButton->SetIsEnabled(bInteractable);
            SlideShuffleButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSlideShuffleClicked);

            UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SlideShuffleLabel"));
            Label->SetText(FText::FromString(TEXT("Shuffle")));
            FSlateFontInfo LFont = Label->GetFont();
            LFont.Size = 24;
            Label->SetFont(LFont);
            Label->SetJustification(ETextJustify::Center);
            Label->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
            SlideShuffleButton->AddChild(Label);
        }
    }

    UpdateSlidingPuzzleVisuals(bInteractable);
}

void UComputerWidget::EnsureSlidingStateInitialized()
{
    if (SlidingTileOrder.Num() == SLIDE_TILE_COUNT)
    {
        return;
    }
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
        {
            if (Sub->bHasSlidingPuzzleState && Sub->SlidingTileOrder.Num() == SLIDE_TILE_COUNT)
            {
                SlidingTileOrder = Sub->SlidingTileOrder;
                SlidingEmptyIndex = FMath::Clamp(Sub->SlidingEmptyIndex, 0, SLIDE_TILE_COUNT - 1);
                return;
            }
        }
    }
    SlidingTileOrder.SetNum(SLIDE_TILE_COUNT);
    for (int32 i = 0; i < SLIDE_TILE_COUNT; ++i)
    {
        SlidingTileOrder[i] = i;
    }
    SlidingEmptyIndex = SLIDE_TILE_COUNT - 1;

    ScrambleSlidingPuzzle(60);
    CacheSlidingStateToSubsystem();
}

void UComputerWidget::ScrambleSlidingPuzzle(int32 NumMoves)
{
    if (SlidingTileOrder.Num() != SLIDE_TILE_COUNT) return;

    auto GetNeighbors = [](int32 EmptyIdx, TArray<int32>& OutNeighbors)
    {
        OutNeighbors.Reset();
        const int32 R = EmptyIdx / SLIDE_GRID_SIZE;
        const int32 C = EmptyIdx % SLIDE_GRID_SIZE;

        auto AddIfValid = [&](int32 NR, int32 NC)
        {
            if (NR >= 0 && NR < SLIDE_GRID_SIZE && NC >= 0 && NC < SLIDE_GRID_SIZE)
            {
                OutNeighbors.Add(NR * SLIDE_GRID_SIZE + NC);
            }
        };

        AddIfValid(R - 1, C);
        AddIfValid(R + 1, C);
        AddIfValid(R, C - 1);
        AddIfValid(R, C + 1);
    };

    TArray<int32> Neighbors;
    for (int32 Move = 0; Move < NumMoves; ++Move)
    {
        GetNeighbors(SlidingEmptyIndex, Neighbors);
        if (Neighbors.Num() == 0) break;

        const int32 Pick = Neighbors[FMath::RandRange(0, Neighbors.Num() - 1)];
        SlidingTileOrder.Swap(Pick, SlidingEmptyIndex);
        SlidingEmptyIndex = Pick;
    }
    
    if (IsSlidingPuzzleSolved())
    {
        GetNeighbors(SlidingEmptyIndex, Neighbors);
        if (Neighbors.Num() > 0)
        {
            const int32 Pick = Neighbors[FMath::RandRange(0, Neighbors.Num() - 1)];
            SlidingTileOrder.Swap(Pick, SlidingEmptyIndex);
            SlidingEmptyIndex = Pick;
        }
    }
}

bool UComputerWidget::IsSlidingPuzzleSolved() const
{
    if (SlidingTileOrder.Num() != SLIDE_TILE_COUNT) return false;
    for (int32 i = 0; i < SLIDE_TILE_COUNT; ++i)
    {
        if (SlidingTileOrder[i] != i) return false;
    }
    return true;
}

FLinearColor UComputerWidget::GetSlidingTileColor(int32 TileId) const
{
    switch (TileId)
    {
    case 0: return FLinearColor(0.90f, 0.25f, 0.25f, 1.f);
    case 1: return FLinearColor(0.25f, 0.60f, 0.95f, 1.f);
    case 2: return FLinearColor(0.25f, 0.85f, 0.35f, 1.f);
    case 3: return FLinearColor(0.95f, 0.80f, 0.25f, 1.f);
    case 4: return FLinearColor(0.75f, 0.35f, 0.95f, 1.f);
    case 5: return FLinearColor(0.25f, 0.90f, 0.85f, 1.f);
    case 6: return FLinearColor(0.95f, 0.55f, 0.25f, 1.f);
    case 7: return FLinearColor(0.65f, 0.65f, 0.65f, 1.f);
    default:
        return FLinearColor(0.f, 0.f, 0.f, 0.f);
    }
}

void UComputerWidget::UpdateSlidingPuzzleVisuals(bool bInteractable)
{
    if (SlidingTileOrder.Num() != SLIDE_TILE_COUNT) return;

    for (int32 Pos = 0; Pos < SLIDE_TILE_COUNT; ++Pos)
    {
        const int32 TileId = SlidingTileOrder[Pos];
        const bool bIsEmpty = (TileId == SlidingEmptyTileId);

        if (SlidingTileBorders.IsValidIndex(Pos) && SlidingTileBorders[Pos])
        {
			if (bIsEmpty)
			{
				SlidingTileBorders[Pos]->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
				SlidingTileBorders[Pos]->SetBrush(FSlateBrush());
			}
			else if (bUseSlidingTileTextures && SlidingTileTextures.IsValidIndex(TileId) && SlidingTileTextures[TileId])
			{
				FSlateBrush Brush;
				Brush.SetResourceObject(SlidingTileTextures[TileId]);
				Brush.DrawAs = ESlateBrushDrawType::Image;
				SlidingTileBorders[Pos]->SetBrush(Brush);
				SlidingTileBorders[Pos]->SetBrushColor(FLinearColor::White);
			}
			else
			{
				SlidingTileBorders[Pos]->SetBrush(FSlateBrush());
				SlidingTileBorders[Pos]->SetBrushColor(GetSlidingTileColor(TileId));
			}
        }
        if (SlidingTileLabels.IsValidIndex(Pos) && SlidingTileLabels[Pos])
        {
			const bool bShowNumbers = !bUseSlidingTileTextures;
			SlidingTileLabels[Pos]->SetText((bIsEmpty || !bShowNumbers) ? FText::GetEmpty() : FText::AsNumber(TileId + 1));
        }
        if (SlidingButtons.IsValidIndex(Pos) && SlidingButtons[Pos])
        {
            SlidingButtons[Pos]->SetIsEnabled(bInteractable && !bIsEmpty);
        }
    }
}

void UComputerWidget::HandleSlideTileClicked(int32 ClickedIndex)
{
    if (CurrentFile != EComputerFile::SlideCpp) return;
    if (SlidingTileOrder.Num() != SLIDE_TILE_COUNT) return;

    const bool bInteractable = (static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);
    if (!bInteractable) return;

    if (ClickedIndex < 0 || ClickedIndex >= SLIDE_TILE_COUNT) return;
    if (ClickedIndex == SlidingEmptyIndex) return;

    const int32 CR = ClickedIndex / SLIDE_GRID_SIZE;
    const int32 CC = ClickedIndex % SLIDE_GRID_SIZE;
    const int32 ER = SlidingEmptyIndex / SLIDE_GRID_SIZE;
    const int32 EC = SlidingEmptyIndex % SLIDE_GRID_SIZE;

    const int32 Manhattan = FMath::Abs(CR - ER) + FMath::Abs(CC - EC);
    if (Manhattan != 1)
    {
        return; // not adjacent
    }

    SlidingTileOrder.Swap(ClickedIndex, SlidingEmptyIndex);
    SlidingEmptyIndex = ClickedIndex;
    CacheSlidingStateToSubsystem();
    UpdateSlidingPuzzleVisuals(true);

    if (IsSlidingPuzzleSolved())
    {
        ShowFeedback(true, TArray<bool>());
        LoadFile(EComputerFile::SlideCpp);
        SetLastScreenEditorInSubsystem(EComputerFile::SlideCpp);
    }
}

void UComputerWidget::CacheSlidingStateToSubsystem()
{
    if (!GetGameInstance()) return;
    if (UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>())
    {
        Sub->bHasSlidingPuzzleState = true;
        Sub->SlidingTileOrder = SlidingTileOrder;
        Sub->SlidingEmptyIndex = SlidingEmptyIndex;
    }
}

void UComputerWidget::OnSlideTile0() { HandleSlideTileClicked(0); }
void UComputerWidget::OnSlideTile1() { HandleSlideTileClicked(1); }
void UComputerWidget::OnSlideTile2() { HandleSlideTileClicked(2); }
void UComputerWidget::OnSlideTile3() { HandleSlideTileClicked(3); }
void UComputerWidget::OnSlideTile4() { HandleSlideTileClicked(4); }
void UComputerWidget::OnSlideTile5() { HandleSlideTileClicked(5); }
void UComputerWidget::OnSlideTile6() { HandleSlideTileClicked(6); }
void UComputerWidget::OnSlideTile7() { HandleSlideTileClicked(7); }
void UComputerWidget::OnSlideTile8() { HandleSlideTileClicked(8); }

void UComputerWidget::OnSlideShuffleClicked()
{
    if (CurrentFile != EComputerFile::SlideCpp) return;
    const bool bInteractable = (static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);
    if (!bInteractable) return;
    SlidingTileOrder.SetNum(SLIDE_TILE_COUNT);
    for (int32 i = 0; i < SLIDE_TILE_COUNT; ++i)
    {
        SlidingTileOrder[i] = i;
    }
    SlidingEmptyIndex = SLIDE_TILE_COUNT - 1;
    ScrambleSlidingPuzzle(60);
    CacheSlidingStateToSubsystem();
    UpdateSlidingPuzzleVisuals(true);
}
