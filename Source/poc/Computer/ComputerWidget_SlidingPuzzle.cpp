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
#include "Components/EditableTextBox.h"
#include "ComputerProgressSubsystem.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

static constexpr int32 SLIDE_GRID_SIZE = 3;
static constexpr int32 SLIDE_CELL_COUNT = 9;

static constexpr int32 SLIDE_FIRST_EMPTY_TILE_ID = 7;

static bool IsSlideEmptyTileId(const int32 TileId)
{
	return TileId >= SLIDE_FIRST_EMPTY_TILE_ID;
}

static void GetSlideNeighborIndices(const int32 Index, int32& OutUp, int32& OutRight, int32& OutDown, int32& OutLeft)
{
	OutUp = OutRight = OutDown = OutLeft = INDEX_NONE;
	if (Index < 0 || Index >= SLIDE_CELL_COUNT) return;

	const int32 R = Index / SLIDE_GRID_SIZE;
	const int32 C = Index % SLIDE_GRID_SIZE;

	if (R > 0) OutUp = (R - 1) * SLIDE_GRID_SIZE + C;
	if (C < SLIDE_GRID_SIZE - 1) OutRight = R * SLIDE_GRID_SIZE + (C + 1);
	if (R < SLIDE_GRID_SIZE - 1) OutDown = (R + 1) * SLIDE_GRID_SIZE + C;
	if (C > 0) OutLeft = R * SLIDE_GRID_SIZE + (C - 1);
}

static int32 FindFirstEmptyIndex(const TArray<int32>& Order)
{
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		if (IsSlideEmptyTileId(Order[i]))
		{
			return i;
		}
	}
	return SLIDE_CELL_COUNT - 1;
}

void UComputerWidget::BuildSlideCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
	if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("slide.cpp")));

	AddCodeLine(CodeVBox, TEXT("// FINAL TASK: Order the numbers like a keypad. I.E, the top row should be 1 2 3."));
	AddCodeLine(CodeVBox, TEXT("// I.E, the top row should be 1 2 3."));
	AddCodeLine(CodeVBox, TEXT("// Click a tile next to an empty slot to slide it."));
	AddCodeLine(CodeVBox, TEXT("// There are TWO empty slots. If a tile is next to both, repeated clicks will cycle: Up -> Right -> Down -> Left."));
	AddCodeLine(CodeVBox, TEXT("repeated clicks will cycle: Up -> Right -> Down -> Left."));

	EnsureSlidingStateInitialized();

	const bool bInteractable = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);
	
	UHorizontalBox* PuzzleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SlidePuzzleRow"));
	{
		UVerticalBoxSlot* RowSlot = CodeVBox->AddChildToVerticalBox(PuzzleRow);
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetVerticalAlignment(VAlign_Center);
		RowSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 16.f));
	}

	SlidingGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("SlidingGrid"));
	SlidingGrid->SetSlotPadding(FMargin(6.f));
	
	USizeBox* GridWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SlideGridWrapper"));
	GridWrapper->AddChild(SlidingGrid);
	{
		UHorizontalBoxSlot* GridSlot = PuzzleRow->AddChildToHorizontalBox(GridWrapper);
		GridSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		GridSlot->SetPadding(FMargin(0.f));
		GridSlot->SetHorizontalAlignment(HAlign_Center);
		GridSlot->SetVerticalAlignment(VAlign_Center);
	}
	
	UVerticalBox* SidePanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SlideSidePanel"));
	{
		UHorizontalBoxSlot* SideSlot = PuzzleRow->AddChildToHorizontalBox(SidePanel);
		SideSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		SideSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		SideSlot->SetHorizontalAlignment(HAlign_Left);
		SideSlot->SetVerticalAlignment(VAlign_Top);
	}

	UTextBlock* BypassLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SlideBypassLabel"));
	BypassLabel->SetText(FText::FromString(TEXT("Debug:")));
	{
		FSlateFontInfo Font = BypassLabel->GetFont();
		Font.Size = 20;
		BypassLabel->SetFont(Font);
	}
	BypassLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
	{
		UVerticalBoxSlot* VBoxSlot = SidePanel->AddChildToVerticalBox(BypassLabel);
		VBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
	}

	SlideBypassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("SlideBypassInput"));
	SlideBypassInput->SetHintText(FText::FromString(TEXT("Enter BYPASS")));
	SlideBypassInput->SetJustification(ETextJustify::Center);
	SlideBypassInput->SetIsEnabled(bInteractable);
	SlideBypassInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnSlideBypassCommitted);
	{
		FEditableTextBoxStyle Style = SlideBypassInput->WidgetStyle;
		FSlateFontInfo FontInfo = Style.TextStyle.Font;
		FontInfo.Size = 20;
		Style.TextStyle.SetFont(FontInfo);
		Style.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
		SlideBypassInput->WidgetStyle = Style;
	}
	{
		USizeBox* InputWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SlideBypassWrapper"));
		InputWrapper->SetMinDesiredWidth(220.f);
		InputWrapper->AddChild(SlideBypassInput);

		UVerticalBoxSlot* VBoxSlot = SidePanel->AddChildToVerticalBox(InputWrapper);
		VBoxSlot->SetPadding(FMargin(0.f));
	}

	SlidingButtons.SetNum(SLIDE_CELL_COUNT);
	SlidingTileBorders.SetNum(SLIDE_CELL_COUNT);
	SlidingTileLabels.SetNum(SLIDE_CELL_COUNT);

	for (int32 Index = 0; Index < SLIDE_CELL_COUNT; ++Index)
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
	if (SlidingTileOrder.Num() == SLIDE_CELL_COUNT)
	{
		return;
	}
	
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (Sub->bHasSlidingPuzzleState && Sub->SlidingTileOrder.Num() == SLIDE_CELL_COUNT)
			{
				SlidingTileOrder = Sub->SlidingTileOrder;
				SlidingEmptyIndex = FMath::Clamp(Sub->SlidingEmptyIndex, 0, SLIDE_CELL_COUNT - 1);
				SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
				SlidingTileLastChoiceDir.Empty();
				return;
			}
		}
	}
	
	SlidingTileOrder.SetNum(SLIDE_CELL_COUNT);
	for (int32 i = 0; i < SLIDE_CELL_COUNT; ++i)
	{
		SlidingTileOrder[i] = i;
	}
	SlidingEmptyIndex = SLIDE_CELL_COUNT - 1;
	SlidingTileLastChoiceDir.Empty();

	ScrambleSlidingPuzzle(80);
	CacheSlidingStateToSubsystem();
}

void UComputerWidget::ScrambleSlidingPuzzle(int32 NumMoves)
{
	if (SlidingTileOrder.Num() != SLIDE_CELL_COUNT) return;

	struct FMove
	{
		int32 FromIdx = INDEX_NONE;
		int32 ToEmptyIdx = INDEX_NONE;
	};

	auto GatherMoves = [&](TArray<FMove>& OutMoves)
	{
		OutMoves.Reset();
		for (int32 i = 0; i < SLIDE_CELL_COUNT; ++i)
		{
			const int32 TileId = SlidingTileOrder[i];
			if (IsSlideEmptyTileId(TileId))
			{
				continue;
			}

			int32 Up, Right, Down, Left;
			GetSlideNeighborIndices(i, Up, Right, Down, Left);

			auto AddIfEmpty = [&](int32 NeighborIdx)
			{
				if (NeighborIdx != INDEX_NONE && NeighborIdx >= 0 && NeighborIdx < SLIDE_CELL_COUNT)
				{
					if (IsSlideEmptyTileId(SlidingTileOrder[NeighborIdx]))
					{
						FMove M;
						M.FromIdx = i;
						M.ToEmptyIdx = NeighborIdx;
						OutMoves.Add(M);
					}
				}
			};

			AddIfEmpty(Up);
			AddIfEmpty(Right);
			AddIfEmpty(Down);
			AddIfEmpty(Left);
		}
	};

	TArray<FMove> Moves;
	for (int32 Move = 0; Move < NumMoves; ++Move)
	{
		GatherMoves(Moves);
		if (Moves.Num() == 0)
		{
			break;
		}
		const FMove Pick = Moves[FMath::RandRange(0, Moves.Num() - 1)];
		SlidingTileOrder.Swap(Pick.FromIdx, Pick.ToEmptyIdx);
	}
	
	if (IsSlidingPuzzleSolved())
	{
		GatherMoves(Moves);
		if (Moves.Num() > 0)
		{
			const FMove Pick = Moves[FMath::RandRange(0, Moves.Num() - 1)];
			SlidingTileOrder.Swap(Pick.FromIdx, Pick.ToEmptyIdx);
		}
	}

	SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
}

bool UComputerWidget::IsSlidingPuzzleSolved() const
{
	if (SlidingTileOrder.Num() != SLIDE_CELL_COUNT) return false;
	
	for (int32 i = 0; i < 7; ++i)
	{
		if (SlidingTileOrder[i] != i)
		{
			return false;
		}
	}
	return IsSlideEmptyTileId(SlidingTileOrder[7]) && IsSlideEmptyTileId(SlidingTileOrder[8]);
}

FLinearColor UComputerWidget::GetSlidingTileColor(int32 TileId) const
{
	if (IsSlideEmptyTileId(TileId))
	{
		return FLinearColor(0.f, 0.f, 0.f, 0.f);
	}

	switch (TileId)
	{
	case 0: return FLinearColor(0.90f, 0.25f, 0.25f, 1.f);
	case 1: return FLinearColor(0.25f, 0.60f, 0.95f, 1.f);
	case 2: return FLinearColor(0.25f, 0.85f, 0.35f, 1.f);
	case 3: return FLinearColor(0.95f, 0.80f, 0.25f, 1.f);
	case 4: return FLinearColor(0.75f, 0.35f, 0.95f, 1.f);
	case 5: return FLinearColor(0.25f, 0.90f, 0.85f, 1.f);
	case 6: return FLinearColor(0.95f, 0.55f, 0.25f, 1.f);
	default:
		return FLinearColor(0.35f, 0.35f, 0.35f, 1.f);
	}
}

void UComputerWidget::UpdateSlidingPuzzleVisuals(bool bInteractable)
{
	if (SlidingTileOrder.Num() != SLIDE_CELL_COUNT) return;

	auto HasAdjacentEmpty = [&](int32 Pos) -> bool
	{
		int32 Up, Right, Down, Left;
		GetSlideNeighborIndices(Pos, Up, Right, Down, Left);
		const int32 Neigh[4] = { Up, Right, Down, Left };
		for (int32 k = 0; k < 4; ++k)
		{
			const int32 N = Neigh[k];
			if (N != INDEX_NONE && IsSlideEmptyTileId(SlidingTileOrder[N]))
			{
				return true;
			}
		}
		return false;
	};

	for (int32 Pos = 0; Pos < SLIDE_CELL_COUNT; ++Pos)
	{
		const int32 TileId = SlidingTileOrder[Pos];
		const bool bIsEmpty = IsSlideEmptyTileId(TileId);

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
			const bool bShowThis = (!bIsEmpty && bShowNumbers && TileId >= 0 && TileId <= 6);
			SlidingTileLabels[Pos]->SetText(bShowThis ? FText::AsNumber(TileId + 1) : FText::GetEmpty());
		}

		if (SlidingButtons.IsValidIndex(Pos) && SlidingButtons[Pos])
		{
			const bool bMovable = (!bIsEmpty && HasAdjacentEmpty(Pos));
			SlidingButtons[Pos]->SetIsEnabled(bInteractable && bMovable);
		}
	}
}

void UComputerWidget::HandleSlideTileClicked(int32 ClickedIndex)
{
	if (CurrentFile != EComputerFile::SlideCpp) return;
	if (SlidingTileOrder.Num() != SLIDE_CELL_COUNT) return;

	const bool bInteractable = (static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);
	if (!bInteractable) return;

	if (ClickedIndex < 0 || ClickedIndex >= SLIDE_CELL_COUNT) return;

	const int32 TileId = SlidingTileOrder[ClickedIndex];
	if (IsSlideEmptyTileId(TileId)) return;
	
	int32 Up, Right, Down, Left;
	GetSlideNeighborIndices(ClickedIndex, Up, Right, Down, Left);

	struct FChoice { int32 Dir = 0; int32 Dest = INDEX_NONE; };
	TArray<FChoice> Choices;

	auto AddIfEmpty = [&](int32 Dir, int32 Dest)
	{
		if (Dest != INDEX_NONE && Dest >= 0 && Dest < SLIDE_CELL_COUNT)
		{
			if (IsSlideEmptyTileId(SlidingTileOrder[Dest]))
			{
				FChoice C; C.Dir = Dir; C.Dest = Dest; Choices.Add(C);
			}
		}
	};

	AddIfEmpty(0, Up);
	AddIfEmpty(1, Right);
	AddIfEmpty(2, Down);
	AddIfEmpty(3, Left);

	if (Choices.Num() == 0)
	{
		return; // not adjacent to an empty slot
	}
	
	int32 ChosenDest = Choices[0].Dest;
	int32 ChosenDir = Choices[0].Dir;

	if (Choices.Num() >= 2)
	{
		const int32* LastDirPtr = SlidingTileLastChoiceDir.Find(TileId);
		const int32 LastDir = LastDirPtr ? *LastDirPtr : -1;
		
		int32 BestIdx = 0;
		int32 BestDir = 999;
		bool bFoundAfter = false;

		for (int32 i = 0; i < Choices.Num(); ++i)
		{
			if (Choices[i].Dir > LastDir)
			{
				BestIdx = i;
				BestDir = Choices[i].Dir;
				bFoundAfter = true;
				break;
			}
		}
		if (!bFoundAfter)
		{
			BestIdx = 0;
			BestDir = Choices[0].Dir;
		}

		ChosenDest = Choices[BestIdx].Dest;
		ChosenDir = BestDir;
		
		SlidingTileLastChoiceDir.Add(TileId, ChosenDir);
	}

	SlidingTileOrder.Swap(ClickedIndex, ChosenDest);
	SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
	CacheSlidingStateToSubsystem();
	UpdateSlidingPuzzleVisuals(true);

	if (IsSlidingPuzzleSolved())
	{
		if (SlideBypassInput)
		{
			SlideBypassInput->SetText(FText::GetEmpty());
		}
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
		Sub->SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
	}
}

void UComputerWidget::OnSlideBypassCommitted(const FText& Text, ETextCommit::Type CommitType)
{
	if (CurrentFile != EComputerFile::SlideCpp) return;
	if (CommitType != ETextCommit::OnEnter) return;

	const bool bInteractable = (static_cast<int32>(CurrentFile) == CurrentProgress && CurrentProgress <= MaxPuzzleCount);
	if (!bInteractable) return;

	FString S = Text.ToString().TrimStartAndEnd();
	S = S.Replace(TEXT(" "), TEXT(""));
	if (!S.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		return;
	}
	
	SlidingTileOrder.SetNum(SLIDE_CELL_COUNT);
	for (int32 i = 0; i < SLIDE_CELL_COUNT; ++i)
	{
		SlidingTileOrder[i] = i;
	}
	SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
	SlidingTileLastChoiceDir.Empty();
	CacheSlidingStateToSubsystem();
	UpdateSlidingPuzzleVisuals(true);

	if (SlideBypassInput)
	{
		SlideBypassInput->SetText(FText::GetEmpty());
	}

	ShowFeedback(true, TArray<bool>());
	LoadFile(EComputerFile::SlideCpp);
	SetLastScreenEditorInSubsystem(EComputerFile::SlideCpp);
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

	SlidingTileOrder.SetNum(SLIDE_CELL_COUNT);
	for (int32 i = 0; i < SLIDE_CELL_COUNT; ++i)
	{
		SlidingTileOrder[i] = i;
	}
	SlidingEmptyIndex = FindFirstEmptyIndex(SlidingTileOrder);
	SlidingTileLastChoiceDir.Empty();

	ScrambleSlidingPuzzle(80);
	CacheSlidingStateToSubsystem();
	UpdateSlidingPuzzleVisuals(true);

	if (SlideBypassInput)
	{
		SlideBypassInput->SetText(FText::GetEmpty());
	}
}
