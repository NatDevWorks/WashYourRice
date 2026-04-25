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
#include "Styling/CoreStyle.h"
#include "FileButtonWidget.h"
#include "GameFramework/SaveGame.h"
#include "poc/BryceCharacter.h"
#include "ComputerProgressSubsystem.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Texture2D.h"
#include "Sound/SoundBase.h"
#include "poc/Audio/PocAudioUtils.h"
#include "Components/AudioComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/SlateBrush.h"
#include "InputCoreTypes.h"

static const int32 Z_OVERLAY = 100;

namespace
{
constexpr int32 Night2TrapHallwayWidth = 36;
constexpr int32 Night2TrapHallwayHeight = 10;
constexpr int32 Night2TrapHallwayFloorRow = Night2TrapHallwayHeight - 2;
constexpr float Night2TrapStandingY = static_cast<float>(Night2TrapHallwayFloorRow - 1);
constexpr float Night2TrapStartX = 2.0f;
constexpr float Night2TrapGoalX = static_cast<float>(Night2TrapHallwayWidth - 3);
constexpr float Night2TrapMoveSpeed = 8.0f;
constexpr float Night2TrapGravity = 28.0f;
constexpr float Night2TrapJumpVelocity = -10.5f;
constexpr float Night2TrapCycleDuration = 1.45f;
constexpr float Night2TrapActiveDuration = 0.62f;
constexpr int32 Night2TrapHallwayHazardCount = 6;
const int32 Night2TrapHallwayHazardXs[Night2TrapHallwayHazardCount] = { 8, 13, 18, 23, 28, 31 };
const float Night2TrapHallwayHazardPhases[Night2TrapHallwayHazardCount] = { 0.00f, 0.16f, 0.42f, 0.73f, 1.02f, 1.21f };
constexpr int32 Night2RedLightTrackCells = 30;
constexpr float Night2RedLightGoalProgress = 33.0f;
constexpr float Night2RedLightMoveSpeed = 8.25f;
constexpr float Night2RedLightGreenPhaseMinSeconds = 0.75f;
constexpr float Night2RedLightGreenPhaseMaxSeconds = 4.0f;
constexpr float Night2RedLightRedPhaseMinSeconds = 1.0f;
constexpr float Night2RedLightRedPhaseMaxSeconds = 4.0f;

/** Skews green length toward the 0.75–1s band while still allowing the full 0.5–3s range. */
float RandomNight2RedLightGreenPhaseDurationSeconds()
{
	constexpr float ShortGreenEnd = 1.0f;
	constexpr float ShortGreenWeight = 0.62f;
	if (FMath::FRand() < ShortGreenWeight)
	{
		return FMath::RandRange(Night2RedLightGreenPhaseMinSeconds, ShortGreenEnd);
	}
	return FMath::RandRange(ShortGreenEnd, Night2RedLightGreenPhaseMaxSeconds);
}
constexpr int32 Night2WordleMaxAttempts = 6;
constexpr int32 Night2WordleMaxWordLength = 5;
constexpr int32 Night2WordleWordCount = 4;
const TCHAR* Night2WordleWords[Night2WordleWordCount] = { TEXT("death"), TEXT("watch"), TEXT("kills"), TEXT("hunts") };

constexpr int32 Night3CubePieceCount = 4;
const int32 Night3CubeInitialRotations[Night3CubePieceCount] = { 1, 3, 2, 1 };

constexpr int32 Night3FroggerWidth = 35;
constexpr int32 Night3FroggerHeight = 12;
constexpr int32 Night3FroggerGoalRow = 1;
constexpr int32 Night3FroggerWaterTopRow = 2;
constexpr int32 Night3FroggerWaterBottomRow = 4;
constexpr int32 Night3FroggerSafeMidRow = 5;
constexpr int32 Night3FroggerRoadTopRow = 6;
constexpr int32 Night3FroggerRoadBottomRow = 8;
constexpr int32 Night3FroggerStartRow = 10;
constexpr float Night3FroggerStartX = 17.0f;
constexpr float Night3FroggerMinX = 1.0f;
constexpr float Night3FroggerMaxX = static_cast<float>(Night3FroggerWidth - 2);
constexpr int32 Night3FroggerGoalCount = 5;
const int32 Night3FroggerGoalCenters[Night3FroggerGoalCount] = { 4, 10, 17, 24, 30 };
constexpr int32 Night3FroggerLaneCount = 6;
const float Night3FroggerLaneSpeeds[Night3FroggerLaneCount] = { 3.0f, -3.8f, 2.7f, 4.4f, -5.2f, 5.8f };
const int32 Night3FroggerLaneLengths[Night3FroggerLaneCount] = { 7, 6, 8, 3, 4, 3 };
const int32 Night3FroggerLaneCounts[Night3FroggerLaneCount] = { 2, 3, 2, 3, 2, 3 };
const float Night3FroggerLaneInitialOffsets[Night3FroggerLaneCount] = { 1.0f, 9.0f, 4.5f, 2.0f, 11.0f, 6.0f };
const TCHAR Night3FroggerLaneChars[Night3FroggerLaneCount] = { '=', '=', '=', 'X', 'X', 'X' };

TCHAR GetNight3FroggerLaneChar(const int32 LaneIndex, const int32 Segment, const int32 SegmentCount)
{
	if (LaneIndex >= 0 && LaneIndex < 3)
	{
		return (Segment == 0 || Segment == SegmentCount - 1) ? TEXT('0') : TEXT('=');
	}

	return Night3FroggerLaneChars[LaneIndex];
}

constexpr int32 Night3AsteroidCount = 6;
constexpr int32 Night3AsteroidTargetDestroyed = 10;
constexpr float Night3AsteroidBoardWidth = 560.0f;
constexpr float Night3AsteroidBoardHeight = 340.0f;
constexpr float Night3AsteroidSpawnMinX = Night3AsteroidBoardWidth + 20.0f;
constexpr float Night3AsteroidSpawnMaxX = Night3AsteroidBoardWidth + 260.0f;
constexpr float Night3AsteroidMinY = 34.0f;
constexpr float Night3AsteroidMaxY = Night3AsteroidBoardHeight - 34.0f;

void GenerateNight3AsteroidFromSeed(const int32 Seed, const int32 Index, float& OutX, float& OutY, float& OutSpeed, float& OutSize, float& OutAngle, float& OutSpinSpeed)
{
	const int32 SafeSeed = FMath::Max(0, Seed);
	OutX = Night3AsteroidSpawnMinX + static_cast<float>((SafeSeed * 53 + Index * 47) % 240);
	OutY = Night3AsteroidMinY + static_cast<float>((SafeSeed * 37 + Index * 71) % static_cast<int32>(Night3AsteroidMaxY - Night3AsteroidMinY));
	OutSpeed = 110.0f + static_cast<float>((SafeSeed * 19 + Index * 23) % 85);
	OutSize = 34.0f + static_cast<float>((SafeSeed * 11 + Index * 17) % 22);
	OutAngle = static_cast<float>((SafeSeed * 41 + Index * 67) % 360);
	const float SpinBase = 55.0f + static_cast<float>((SafeSeed * 13 + Index * 29) % 55);
	OutSpinSpeed = ((SafeSeed + Index) % 2 == 0) ? SpinBase : -SpinBase;
}

enum class ENight3CircuitPieceKind : uint8
{
	Straight,
	Corner
};

constexpr int32 Night3CircuitGridSize = 4;
constexpr int32 Night3CircuitCellCount = Night3CircuitGridSize * Night3CircuitGridSize;
constexpr int32 Night3CircuitStartIndex = 0;
constexpr int32 Night3CircuitSinkIndex = 7;
constexpr int32 Night3CircuitStartSide = 3; // west
constexpr int32 Night3CircuitSinkSide = 1;  // east
const ENight3CircuitPieceKind Night3CircuitPieceKinds[Night3CircuitCellCount] =
{
	ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Corner,  ENight3CircuitPieceKind::Corner,   ENight3CircuitPieceKind::Straight,
	ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Corner,
	ENight3CircuitPieceKind::Corner,   ENight3CircuitPieceKind::Corner,  ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Corner,
	ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Corner,  ENight3CircuitPieceKind::Straight, ENight3CircuitPieceKind::Corner
};
const int32 Night3CircuitBaseRotations[Night3CircuitCellCount] =
{
	1, 3, 2, 0,
	0, 0, 1, 1,
	1, 0, 1, 0,
	1, 3, 0, 2
};
const bool Night3CircuitTurnable[Night3CircuitCellCount] =
{
	false, true,  false, false,
	false, false, false, false,
	false, true,  false, true,
	false, false, false, false
};

uint8 GetNight3CircuitConnectionMask(const ENight3CircuitPieceKind Kind, const int32 Rotation)
{
	switch (Kind)
	{
	case ENight3CircuitPieceKind::Straight:
		return (Rotation % 2 == 0) ? static_cast<uint8>((1 << 0) | (1 << 2)) : static_cast<uint8>((1 << 1) | (1 << 3));
	case ENight3CircuitPieceKind::Corner:
	default:
		switch ((Rotation % 4 + 4) % 4)
		{
		case 0: return static_cast<uint8>((1 << 0) | (1 << 1));
		case 1: return static_cast<uint8>((1 << 1) | (1 << 2));
		case 2: return static_cast<uint8>((1 << 2) | (1 << 3));
		default: return static_cast<uint8>((1 << 3) | (1 << 0));
		}
	}
}

FString GetNight3CircuitGlyph(const ENight3CircuitPieceKind Kind, const int32 Rotation)
{
	if (Kind == ENight3CircuitPieceKind::Straight)
	{
		return (Rotation % 2 == 0) ? TEXT("║") : TEXT("═");
	}

	switch ((Rotation % 4 + 4) % 4)
	{
	case 0: return TEXT("╚");
	case 1: return TEXT("╔");
	case 2: return TEXT("╗");
	default: return TEXT("╝");
	}
}

int32 GetNight3CircuitNeighborIndex(const int32 Index, const int32 Direction)
{
	const int32 Row = Index / Night3CircuitGridSize;
	const int32 Col = Index % Night3CircuitGridSize;
	switch (Direction)
	{
	case 0: return (Row > 0) ? (Index - Night3CircuitGridSize) : INDEX_NONE;
	case 1: return (Col < Night3CircuitGridSize - 1) ? (Index + 1) : INDEX_NONE;
	case 2: return (Row < Night3CircuitGridSize - 1) ? (Index + Night3CircuitGridSize) : INDEX_NONE;
	case 3: return (Col > 0) ? (Index - 1) : INDEX_NONE;
	default: return INDEX_NONE;
	}
}

int32 GetNight3CircuitOppositeDirection(const int32 Direction)
{
	return (Direction + 2) % 4;
}

void GetNight3CircuitEnergizedCells(const TArray<int32>& Rotations, TSet<int32>& OutEnergized)
{
	OutEnergized.Reset();
	if (Rotations.Num() != Night3CircuitCellCount)
	{
		return;
	}

	const uint8 StartMask = GetNight3CircuitConnectionMask(Night3CircuitPieceKinds[Night3CircuitStartIndex], Rotations[Night3CircuitStartIndex]);
	if ((StartMask & (1 << Night3CircuitStartSide)) == 0)
	{
		return;
	}

	TArray<int32> Frontier;
	Frontier.Add(Night3CircuitStartIndex);
	OutEnergized.Add(Night3CircuitStartIndex);

	for (int32 FrontierIndex = 0; FrontierIndex < Frontier.Num(); ++FrontierIndex)
	{
		const int32 CellIndex = Frontier[FrontierIndex];
		const uint8 CellMask = GetNight3CircuitConnectionMask(Night3CircuitPieceKinds[CellIndex], Rotations[CellIndex]);
		for (int32 Direction = 0; Direction < 4; ++Direction)
		{
			if ((CellMask & (1 << Direction)) == 0)
			{
				continue;
			}

			const int32 NeighborIndex = GetNight3CircuitNeighborIndex(CellIndex, Direction);
			if (NeighborIndex == INDEX_NONE || OutEnergized.Contains(NeighborIndex))
			{
				continue;
			}

			const uint8 NeighborMask = GetNight3CircuitConnectionMask(Night3CircuitPieceKinds[NeighborIndex], Rotations[NeighborIndex]);
			if ((NeighborMask & (1 << GetNight3CircuitOppositeDirection(Direction))) == 0)
			{
				continue;
			}

			OutEnergized.Add(NeighborIndex);
			Frontier.Add(NeighborIndex);
		}
	}
}

bool IsNight3CircuitSolvedForRotations(const TArray<int32>& Rotations)
{
	TSet<int32> Energized;
	GetNight3CircuitEnergizedCells(Rotations, Energized);
	if (!Energized.Contains(Night3CircuitSinkIndex))
	{
		return false;
	}

	const uint8 SinkMask = GetNight3CircuitConnectionMask(Night3CircuitPieceKinds[Night3CircuitSinkIndex], Rotations[Night3CircuitSinkIndex]);
	return (SinkMask & (1 << Night3CircuitSinkSide)) != 0;
}

bool IsNight3CubeSolvedForRotations(const TArray<int32>& Rotations)
{
	if (Rotations.Num() != Night3CubePieceCount)
	{
		return false;
	}

	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		if (((Rotations[Index] % 4) + 4) % 4 != 0)
		{
			return false;
		}
	}

	return true;
}

float WrapNight3FroggerLaneOffset(float Value)
{
	const float TrackWidth = static_cast<float>(Night3FroggerWidth - 2);
	if (TrackWidth <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	Value = FMath::Fmod(Value, TrackWidth);
	if (Value < 0.0f)
	{
		Value += TrackWidth;
	}
	return Value;
}

bool IsNight3FroggerWaterRow(const int32 Row)
{
	return Row >= Night3FroggerWaterTopRow && Row <= Night3FroggerWaterBottomRow;
}

bool IsNight3FroggerRoadRow(const int32 Row)
{
	return Row >= Night3FroggerRoadTopRow && Row <= Night3FroggerRoadBottomRow;
}

int32 GetNight3FroggerLaneIndexFromRow(const int32 Row)
{
	if (IsNight3FroggerWaterRow(Row))
	{
		return Row - Night3FroggerWaterTopRow;
	}

	if (IsNight3FroggerRoadRow(Row))
	{
		return 3 + (Row - Night3FroggerRoadTopRow);
	}

	return INDEX_NONE;
}

bool IsNight3FroggerGoalColumn(const int32 Col)
{
	for (int32 GoalIndex = 0; GoalIndex < Night3FroggerGoalCount; ++GoalIndex)
	{
		if (FMath::Abs(Col - Night3FroggerGoalCenters[GoalIndex]) <= 1)
		{
			return true;
		}
	}

	return false;
}

bool IsNight3FroggerLaneOccupiedAt(const float PlayerX, const int32 LaneIndex, const TArray<float>& LaneOffsets)
{
	if (!LaneOffsets.IsValidIndex(LaneIndex) || LaneIndex < 0 || LaneIndex >= Night3FroggerLaneCount)
	{
		return false;
	}

	const float TrackWidth = static_cast<float>(Night3FroggerWidth - 2);
	const float LocalX = PlayerX - 1.0f;
	const float Spacing = TrackWidth / static_cast<float>(Night3FroggerLaneCounts[LaneIndex]);
	for (int32 ObjectIndex = 0; ObjectIndex < Night3FroggerLaneCounts[LaneIndex]; ++ObjectIndex)
	{
		const float Start = WrapNight3FroggerLaneOffset(LaneOffsets[LaneIndex] + (Spacing * static_cast<float>(ObjectIndex)));
		const float End = Start + static_cast<float>(Night3FroggerLaneLengths[LaneIndex]);
		const bool bContains = (End <= TrackWidth)
			? (LocalX >= Start && LocalX < End)
			: (LocalX >= Start || LocalX < (End - TrackWidth));
		if (bContains)
		{
			return true;
		}
	}

	return false;
}

void DrawNight3FroggerLaneObjects(FString& RowText, const int32 LaneIndex, const float LaneOffset)
{
	if (LaneIndex < 0 || LaneIndex >= Night3FroggerLaneCount)
	{
		return;
	}

	const int32 TrackWidth = Night3FroggerWidth - 2;
	const float Spacing = static_cast<float>(TrackWidth) / static_cast<float>(Night3FroggerLaneCounts[LaneIndex]);
	for (int32 ObjectIndex = 0; ObjectIndex < Night3FroggerLaneCounts[LaneIndex]; ++ObjectIndex)
	{
		const float Start = WrapNight3FroggerLaneOffset(LaneOffset + (Spacing * static_cast<float>(ObjectIndex)));
		const int32 StartCell = FMath::FloorToInt(Start);
		for (int32 Segment = 0; Segment < Night3FroggerLaneLengths[LaneIndex]; ++Segment)
		{
			const int32 DrawX = 1 + ((StartCell + Segment) % TrackWidth);
			if (RowText.IsValidIndex(DrawX))
			{
				RowText[DrawX] = GetNight3FroggerLaneChar(LaneIndex, Segment, Night3FroggerLaneLengths[LaneIndex]);
			}
		}
	}
}

int32 ChooseNight2WordleIndexDifferentFrom(int32 PreviousIndex)
{
    if (Night2WordleWordCount <= 1)
    {
        return 0;
    }

    int32 NewIndex = PreviousIndex;
    while (NewIndex == PreviousIndex)
    {
        NewIndex = FMath::RandRange(0, Night2WordleWordCount - 1);
    }
    return NewIndex;
}
}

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

    if (Night2MusicMemorySounds.Num() == 0)
    {
        Night2MusicMemorySounds.SetNum(9);
    	
        Night2MusicMemorySounds[0] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/c4.c4'"));
        Night2MusicMemorySounds[1] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/d4.d4'"));
    	Night2MusicMemorySounds[2] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/e4.e4'"));
    	Night2MusicMemorySounds[3] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/f4.f4'"));
    	Night2MusicMemorySounds[4] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/g4.g4'"));
    	Night2MusicMemorySounds[5] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/a-4.a-4'"));
    	Night2MusicMemorySounds[6] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/b4.b4'"));
    	Night2MusicMemorySounds[7] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/c5.c5'"));
    	Night2MusicMemorySounds[8] = LoadObject<USoundBase>(nullptr, TEXT("/Script/Engine.SoundWave'/Game/Assets/mp3_Notes/d5.d5'"));
        // .through index 8.
        // Leaving entries as nullptr keeps the puzzle silent for that pad
    }

    if (!Night2RiddleImageTexture)
    {
        Night2RiddleImageTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Script/Engine.Texture2D'/Game/Assets/riddle.riddle'"));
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
		TEXT("If you're seeing this, that means you were caught up in these stupid tests too...\n\n"
			"You have to be careful if you want to get through the night. Enemies will start to come after you eventually.\n\n"
			"I heard they're scared of having lights held at them... Maybe one of these puzzles will give you something for a flashlight? If you get a working one, try pressing F to toggle it.\n\n"
			"DEBUG\n"
			"- Fix the flashlight with the battery from sum.cpp.\n"
			"- Radar Enemy: spawns with radio static noise. Shine the flashlight at it for 3 seconds to despawn it. If you fail to do so within 10 seconds, you enter a puzzle where you must tune the radio to freeze the garbled string and type the red binary string to escape.\n"
			"- Jumpscare Enemy: spawns with a laugh noise. Shine the flashlight at it for 3 seconds to despawn it. If you do not, it will approach you and jumpscare you when it reaches you, draining 20% sanity.\n"
			"- Stalker Enemy: spawns with glass breaking on Night 2 / 3. Use the Boards from the Melody puzzle to patch the nearby window when this happens. If you neglect this, he will enter and slowly walk toward you, killing you instantly on contact. The boards are infinite.")));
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

	const float SafeViewportScale = FMath::Max(0.01f, ViewportScale);
	const float ViewW = FMath::Max(1.0f, ViewportSize.X / SafeViewportScale);
	const float ViewH = FMath::Max(1.0f, ViewportSize.Y / SafeViewportScale);
	const bool bHomeActive = ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == HomeScreen;
	const bool bEditorActive = ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen;
	const float Gap = FMath::Clamp(ViewW * 0.018f, 12.0f, 28.0f);
	const float Pad = FMath::Clamp(ViewW * 0.015f, 10.0f, 24.0f);
	const float EditorGap = bMazeModeActive
		? Gap + FMath::Clamp(ViewW * 0.045f, 50.0f, 110.0f)
		: Gap;
	const float PuzzleNotepadInset = (!bHomeActive && !bIsTutorialMode)
		? FMath::Clamp(ViewW * 0.008f, 8.0f, 18.0f)
		: 0.0f;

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
		const bool bWideHome = !bIsTutorialMode && ViewW >= 1200.0f && Aspect >= 1.45f;
		const bool bShowObjective = !bIsTutorialMode;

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
			BottomBarCanvasSlot->SetSize(FVector2D(190.f, FMath::Max(ButtonBarHeight, 86.0f)));
		}

		if (ObjectiveBox)
		{
			ObjectiveBox->SetVisibility(bShowObjective ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}

		float ObjectiveWidth = FMath::Clamp(ViewW * (bWideHome ? 0.34f : 0.62f), 320.f, bWideHome ? 620.f : 760.f);
		ObjectiveWidth = FMath::Min(ObjectiveWidth, ViewW - (Pad * 2.0f));
		const float ObjectiveHeight = FMath::Clamp(ViewH * 0.20f, 145.f, 210.f);

		const float ContentTop = TopBandY + ProgressHeight + Gap;
		const float ObjectiveTop = bShowObjective ? (ViewH - Pad - ObjectiveHeight) : (ViewH - Pad);

		float HomeListWidth = 460.0f;
		float HomeListHeight = 160.0f;
		float HomeListCenterX = 0.0f;
		float HomeListY = ContentTop;
		float EffectiveNotepadWidth = NotepadWidth;
		float EffectiveNotepadHeight = NotepadHeight;
		float NotepadCenterX = 0.0f;
		float NotepadY = ContentTop;

		const int32 VisibleButtonCount = FMath::Max(HomeFileButtons.Num(), 1);
		const float RowGap = FMath::Clamp(ViewH * 0.012f, 6.0f, 12.0f);
		const float ButtonHeight = 78.0f;
		const float DesiredListHeight = FMath::Max(96.0f, (VisibleButtonCount * ButtonHeight) + ((VisibleButtonCount - 1) * RowGap) + 12.0f);

		if (!bIsTutorialMode)
		{
			NotepadSizeBox->SetVisibility(ESlateVisibility::Visible);

			if (bWideHome)
			{
				HomeListWidth = FMath::Clamp(ViewW * 0.33f, 420.f, 560.f);
				EffectiveNotepadWidth = FMath::Clamp(ViewW * 0.27f, 360.f, 460.f);
				EffectiveNotepadHeight = FMath::Clamp(ViewH * 0.42f, 260.f, 420.f);

				const float GroupGap = FMath::Clamp(ViewW * 0.025f, 20.0f, 40.0f);
				HomeListCenterX = -((EffectiveNotepadWidth + GroupGap) * 0.5f);
				NotepadCenterX = ((HomeListWidth + GroupGap) * 0.5f);
				HomeListY = ContentTop;
				NotepadY = ContentTop;

				HomeListHeight = FMath::Min(FMath::Max(DesiredListHeight, 160.0f), FMath::Max(120.0f, ObjectiveTop - ContentTop - Gap));
			}
			else
			{
				EffectiveNotepadWidth = FMath::Clamp(ViewW * 0.52f, 360.f, 620.f);
				EffectiveNotepadHeight = FMath::Clamp(ViewH * 0.20f, 150.f, 220.f);
				HomeListWidth = FMath::Min(FMath::Clamp(ViewW * 0.52f, 360.f, 620.f), ViewW - (Pad * 2.0f));

				HomeListCenterX = 0.0f;
				NotepadCenterX = 0.0f;
				NotepadY = ContentTop;
				HomeListY = ContentTop + EffectiveNotepadHeight + Gap;

				HomeListHeight = FMath::Min(FMath::Max(DesiredListHeight, 96.0f), FMath::Max(96.0f, ObjectiveTop - HomeListY - Gap));
			}

			if (NotepadCanvasSlot)
			{
				NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
				NotepadCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
				NotepadCanvasSlot->SetPosition(FVector2D(NotepadCenterX, NotepadY));
				NotepadCanvasSlot->SetSize(FVector2D(EffectiveNotepadWidth, EffectiveNotepadHeight));
			}

			if (ObjectiveBoxCanvasSlot)
			{
				ObjectiveBoxCanvasSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
				ObjectiveBoxCanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
				ObjectiveBoxCanvasSlot->SetPosition(FVector2D(0.f, -Pad));
				ObjectiveBoxCanvasSlot->SetSize(FVector2D(ObjectiveWidth, ObjectiveHeight));
			}
		}
		else
		{
			NotepadSizeBox->SetVisibility(ESlateVisibility::Collapsed);
			HomeListWidth = FMath::Clamp(ViewW * 0.48f, 360.f, 620.f);
			HomeListCenterX = 0.0f;
			HomeListY = ContentTop;
			HomeListHeight = FMath::Min(FMath::Max(DesiredListHeight, 96.0f), FMath::Max(120.0f, ObjectiveTop - HomeListY - Gap));

			if (ObjectiveBoxCanvasSlot)
			{
				ObjectiveBoxCanvasSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
				ObjectiveBoxCanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
				ObjectiveBoxCanvasSlot->SetPosition(FVector2D(0.f, -Pad));
				ObjectiveBoxCanvasSlot->SetSize(FVector2D(ObjectiveWidth, ObjectiveHeight));
			}
		}

		NotepadWidth = EffectiveNotepadWidth;
		NotepadHeight = EffectiveNotepadHeight;
		NotepadSizeBox->SetWidthOverride(NotepadWidth);
		NotepadSizeBox->SetHeightOverride(NotepadHeight);

		if (HomeFileListCanvasSlot)
		{
			HomeFileListCanvasSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			HomeFileListCanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
			HomeFileListCanvasSlot->SetPosition(FVector2D(HomeListCenterX, HomeListY));
			HomeFileListCanvasSlot->SetSize(FVector2D(HomeListWidth, HomeListHeight));
		}
		if (HomeFileListSizeBox)
		{
			HomeFileListSizeBox->SetWidthOverride(HomeListWidth);
			HomeFileListSizeBox->SetHeightOverride(HomeListHeight);
		}

		if (NightObjectivePrompt)
		{
			NightObjectivePrompt->SetWrapTextAt(FMath::Max(220.f, ObjectiveWidth - 24.f));
			FSlateFontInfo Font = NightObjectivePrompt->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 24.f), 14, 18);
			NightObjectivePrompt->SetFont(Font);
		}
		if (NightObjectiveFeedback)
		{
			NightObjectiveFeedback->SetWrapTextAt(FMath::Max(220.f, ObjectiveWidth - 24.f));
			FSlateFontInfo Font = NightObjectiveFeedback->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 26.f), 14, 18);
			NightObjectiveFeedback->SetFont(Font);
		}
		if (NightObjectiveInput)
		{
			FEditableTextBoxStyle Style = NightObjectiveInput->WidgetStyle;
			FSlateFontInfo FontInfo = Style.TextStyle.Font;
			FontInfo.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 20.f), 16, 22);
			Style.TextStyle.SetFont(FontInfo);
			NightObjectiveInput->WidgetStyle = Style;
		}
		if (NightObjectiveCompletionText)
		{
			NightObjectiveCompletionText->SetWrapTextAt(FMath::Max(220.f, ObjectiveWidth - 24.f));
			FSlateFontInfo Font = NightObjectiveCompletionText->GetFont();
			Font.Size = FMath::Clamp(FMath::RoundToInt(ObjectiveWidth / 20.f), 16, 26);
			NightObjectiveCompletionText->SetFont(Font);
		}

		if (NotepadTitleText)
		{
			FSlateFontInfo TitleFont = NotepadTitleText->GetFont();
			TitleFont.Size = FMath::Clamp(FMath::RoundToInt(NotepadWidth / 16.0f), 18, 30);
			NotepadTitleText->SetFont(TitleFont);
		}
		if (NotepadBodyText)
		{
			NotepadBodyText->SetWrapTextAt(FMath::Max(180.0f, NotepadWidth - 48.0f));
			FSlateFontInfo BodyFont = NotepadBodyText->GetFont();
			BodyFont.Size = FMath::Clamp(FMath::RoundToInt(FMath::Min(NotepadWidth / 22.0f, NotepadHeight / 14.5f)), 13, 18);
			NotepadBodyText->SetFont(BodyFont);
		}

		const float ButtonWidth = HomeListWidth;
		const bool bStackBinary = ButtonWidth < 500.0f;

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
				ButtonVBoxSlot->SetHorizontalAlignment(HAlign_Fill);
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
		NotepadCanvasSlot->SetPosition(FVector2D(-(Pad + PuzzleNotepadInset), Pad + 40.0f));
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
		NotepadCanvasSlot->SetPosition(FVector2D(-(Pad + PuzzleNotepadInset), Pad + 40.0f));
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
		EditorCanvasSlot->SetPosition(FVector2D(-(NotepadWidth + EditorGap) * 0.5f, 0.0f));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		NotepadCanvasSlot->SetAlignment(FVector2D(0.0f, 0.5f));
		NotepadCanvasSlot->SetPosition(FVector2D((EditorWidth * 0.5f) + (Gap * 0.5f) - 30.0f, 0.0f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}
	else
	{
		EditorWidth = FMath::Min(FMath::Clamp(ViewW - (Pad * 2.0f), 520.0f, 980.0f), ViewW - (Pad * 2.0f));
		NotepadWidth = FMath::Min(FMath::Clamp(ViewW - (Pad * 2.0f), 320.0f, 620.0f), ViewW - (Pad * 2.0f));
		NotepadHeight = FMath::Clamp(ViewH * 0.20f, 150.0f, 220.0f);
		const float MaxEditorHeightFromViewport = ViewH - NotepadHeight - EditorGap - (Pad * 2.0f);
		EditorHeight = FMath::Clamp(MaxEditorHeightFromViewport, 320.0f, 620.0f);

		EditorCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		EditorCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		EditorCanvasSlot->SetPosition(FVector2D(0.0f, -((NotepadHeight + EditorGap) * 0.5f)));
		EditorCanvasSlot->SetSize(FVector2D(EditorWidth, EditorHeight));

		NotepadCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		NotepadCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NotepadCanvasSlot->SetPosition(FVector2D(-PuzzleNotepadInset, (EditorHeight + EditorGap) * 0.5f));
		NotepadCanvasSlot->SetSize(FVector2D(NotepadWidth, NotepadHeight));
	}

	if (NotepadSizeBox && !bIsTutorialMode && !bHomeActive)
	{
		NotepadSizeBox->SetVisibility(ESlateVisibility::Visible);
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
			bNight2WoodenBoardsRewardGranted = Sub->bNight2WoodenBoardsRewardGranted;
			bNight3RiceBowlRewardGranted = Sub->bNight3RiceBowlRewardGranted;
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
	if (BypassButton) { BypassButton->OnClicked.AddDynamic(this, &UComputerWidget::OnBypassClicked); }
	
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

	RefreshNightObjectiveUIState();

	if (bIsTutorialMode)
	{
		ShowTutorialOverlay(TEXT("Complete the puzzle"));

		if (NightObjectivePrompt)
			NightObjectivePrompt->SetVisibility(ESlateVisibility::Collapsed);
		if (NightObjectiveInput)
			NightObjectiveInput->SetVisibility(ESlateVisibility::Collapsed);
		if (NightObjectiveBypassButton)
			NightObjectiveBypassButton->SetVisibility(ESlateVisibility::Collapsed);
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

	if (bMazeModeActive && MazeRenderText)
	{
		MazeGame.Tick(InDeltaTime);
		UpdateMazeRender();
		return;
	}

	if (IsNight2TrapHallwayFile(CurrentFile) && Night2TrapHallwayRenderText)
	{
		TickNight2TrapHallway(InDeltaTime);
	}

	if (IsNight2RedLightFile(CurrentFile) && Night2RedLightRenderText)
	{
		TickNight2RedLight(InDeltaTime);
	}

	if (IsNight3FroggerFile(CurrentFile) && Night3FroggerRenderText)
	{
		TickNight3Frogger(InDeltaTime);
	}

	if (IsNight3AsteroidsFile(CurrentFile) && Night3AsteroidsCanvas)
	{
		TickNight3Asteroids(InDeltaTime);
	}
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

	if (IsNight2RedLightFile(CurrentFile) && ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen)
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::SpaceBar && !InKeyEvent.IsRepeat())
		{
			EnsureNight2RedLightStateInitialized();
			const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
			if (!bPuzzleSolved)
			{
				const bool bWantsToMove = !bNight2RedLightIsMoving;
				if (bWantsToMove && IsNight2RedLightCurrentlyRed())
				{
					++Night2RedLightStrikes;
					Night2RedLightProgress = 0.0f;
					bNight2RedLightIsMoving = false;
					if (FeedbackText)
					{
						FeedbackText->SetText(FText::FromString(TEXT("You started moving on red. Back to the start.")));
						FeedbackText->SetColorAndOpacity(FLinearColor(1.0f, 0.4f, 0.4f, 1.f));
					}
				}
				else
				{
					bNight2RedLightIsMoving = bWantsToMove;
					if (FeedbackText)
					{
						FeedbackText->SetText(FText::FromString(bNight2RedLightIsMoving ? TEXT("Moving.") : TEXT("Stopped.")));
						FeedbackText->SetColorAndOpacity(FLinearColor(0.88f, 0.88f, 0.5f, 1.f));
					}
				}
				CacheCurrentEditorInputsToSubsystem();
				RefreshNight2RedLightText();
			}
			return FReply::Handled();
		}
	}

	if (IsNight3FroggerFile(CurrentFile) && ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen)
	{
		const FKey Key = InKeyEvent.GetKey();
		if (!InKeyEvent.IsRepeat())
		{
			if (Key == EKeys::W || Key == EKeys::Up)
			{
				MoveNight3Frogger(0, -1);
				return FReply::Handled();
			}
			if (Key == EKeys::S || Key == EKeys::Down)
			{
				MoveNight3Frogger(0, 1);
				return FReply::Handled();
			}
			if (Key == EKeys::A || Key == EKeys::Left)
			{
				MoveNight3Frogger(-1, 0);
				return FReply::Handled();
			}
			if (Key == EKeys::D || Key == EKeys::Right)
			{
				MoveNight3Frogger(1, 0);
				return FReply::Handled();
			}
			if (Key == EKeys::R)
			{
				EnsureNight3FroggerStateInitialized();
				ResetNight3FroggerState(false);
				if (FeedbackText)
				{
					FeedbackText->SetText(FText::FromString(TEXT("Frogger reset.")));
					FeedbackText->SetColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.5f, 1.f));
				}
				CacheCurrentEditorInputsToSubsystem();
				RefreshNight3FroggerText();
				return FReply::Handled();
			}
		}
	}

	if (IsNight2TrapHallwayFile(CurrentFile) && ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen)
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::A || Key == EKeys::Left)
		{
			bNight2TrapHallwayMoveLeft = true;
			return FReply::Handled();
		}
		if (Key == EKeys::D || Key == EKeys::Right)
		{
			bNight2TrapHallwayMoveRight = true;
			return FReply::Handled();
		}
		if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::SpaceBar)
		{
			EnsureNight2TrapHallwayStateInitialized();
			const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
			const bool bIsGrounded = Night2TrapHallwayPlayerY >= (Night2TrapStandingY - 0.02f);
			if (!bPuzzleSolved && bIsGrounded)
			{
				Night2TrapHallwayVelocityY = Night2TrapJumpVelocity;
				RefreshNight2TrapHallwayText();
			}
			return FReply::Handled();
		}
		if (Key == EKeys::S || Key == EKeys::Down)
		{
			EnsureNight2TrapHallwayStateInitialized();
			ResetNight2TrapHallwayState(false);
			if (FeedbackText)
			{
				FeedbackText->SetText(FText::FromString(TEXT("Hallway reset.")));
				FeedbackText->SetColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.5f, 1.f));
			}
			CacheCurrentEditorInputsToSubsystem();
			RefreshNight2TrapHallwayText();
			return FReply::Handled();
		}
	}
	
    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UComputerWidget::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsNight2TrapHallwayFile(CurrentFile) && ScreenSwitcher && ScreenSwitcher->GetActiveWidget() == EditorScreen)
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::A || Key == EKeys::Left)
		{
			bNight2TrapHallwayMoveLeft = false;
			return FReply::Handled();
		}
		if (Key == EKeys::D || Key == EKeys::Right)
		{
			bNight2TrapHallwayMoveRight = false;
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyUp(InGeometry, InKeyEvent);
}

// Closes Computer Interface
void UComputerWidget::CloseComputer()
{
	StopNight2MusicMemoryPlayback();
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
	BottomBarCanvasSlot->SetPosition(FVector2D(12.f, -8.f));
	BottomBarCanvasSlot->SetSize(FVector2D(190.f, 86.f));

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
	ObjectiveBoxCanvasSlot->SetSize(FVector2D(520.f, 190.f));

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

	NightObjectiveCompletionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NightObjectiveCompletionText"));
	NightObjectiveCompletionText->SetText(FText::GetEmpty());
	{
		FSlateFontInfo Font = NightObjectiveCompletionText->GetFont();
		Font.Size = 22;
		NightObjectiveCompletionText->SetFont(Font);
	}
	NightObjectiveCompletionText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
	NightObjectiveCompletionText->SetJustification(ETextJustify::Center);
	NightObjectiveCompletionText->SetAutoWrapText(true);
	NightObjectiveCompletionText->SetVisibility(ESlateVisibility::Collapsed);
	{
		UVerticalBoxSlot* CompletionSlot = ObjectiveBox->AddChildToVerticalBox(NightObjectiveCompletionText);
		CompletionSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 6.f));
	}

	UHorizontalBox* NightObjectiveInputRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("NightObjectiveInputRow"));
	{
		UVerticalBoxSlot* InputRowSlot = ObjectiveBox->AddChildToVerticalBox(NightObjectiveInputRow);
		InputRowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
	}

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
	{
		UHorizontalBoxSlot* InputSlot = NightObjectiveInputRow->AddChildToHorizontalBox(NightObjectiveInput);
		InputSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		InputSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	}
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

	NightObjectiveBypassButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("NightObjectiveBypassButton"));
	NightObjectiveBypassButton->SetBackgroundColor(FLinearColor(0.92f, 0.62f, 0.18f, 1.f));
	{
		UHorizontalBoxSlot* BypassSlot = NightObjectiveInputRow->AddChildToHorizontalBox(NightObjectiveBypassButton);
		BypassSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		BypassSlot->SetHorizontalAlignment(HAlign_Right);
		NightObjectiveBypassButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNightObjectiveBypassClicked);

		UTextBlock* BypassLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NightObjectiveBypassLabel"));
		BypassLabel->SetText(FText::FromString(TEXT("Bypass")));
		FSlateFontInfo BypassFont = BypassLabel->GetFont();
		BypassFont.Size = 22;
		BypassLabel->SetFont(BypassFont);
		BypassLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		BypassLabel->SetJustification(ETextJustify::Center);
		NightObjectiveBypassButton->AddChild(BypassLabel);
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

	// allow only 0/1
	for (TCHAR C : Input)
	{
		if (C != '0' && C != '1')
		{
			UpdateNightObjectiveFeedback(TEXT("Input must be binary (0/1)."), FLinearColor(1.f, 0.3f, 0.3f, 1.f));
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
		if (ActiveNightNumber == 3)
		{
			if (GrantNight3RiceBowlReward())
			{
				UpdateNightObjectiveFeedback(TEXT("The bowl of rice is now in your inventory. Take it to the door."), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
				ShowNightObjectiveCompletionBanner(TEXT("BOWL OF RICE ACQUIRED"));
			}
		}
		else
		{
			UpdateNightObjectiveFeedback(FString::Printf(TEXT("Correct. Night %d completed!"), ActiveNightNumber), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
			ShowNightObjectiveCompletionBanner(FString::Printf(TEXT("NIGHT %d COMPLETE"), ActiveNightNumber));
			CompleteNightFromComputerObjective();
		}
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

    BypassButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BypassButton"));
    {
        UHorizontalBoxSlot* HSlot = BottomBar->AddChildToHorizontalBox(BypassButton);
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        HSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
        BypassButton->SetBackgroundColor(FLinearColor(0.92f, 0.62f, 0.18f, 1.f));

        UTextBlock* BypassLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CheckBypassLabel"));
        BypassLabel->SetText(FText::FromString(TEXT("Bypass")));
        FSlateFontInfo Font = BypassLabel->GetFont(); Font.Size = 24; BypassLabel->SetFont(Font);
        BypassLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        BypassLabel->SetJustification(ETextJustify::Center);
        BypassButton->AddChild(BypassLabel);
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

int32 UComputerWidget::GetActiveNightNumberForComputer() const
{
#if WITH_DEV_AUTOMATION_TESTS
	if (TestNightNumberOverride > 0)
	{
		return TestNightNumberOverride;
	}
#endif

	if (const ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn()))
	{
		return FMath::Max(1, Bryce->GetCurrentNightNumber());
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			return FMath::Max(1, Flow->GetActiveNightNumber());
		}
	}

	return 1;
}

bool UComputerWidget::IsNight2MusicMemoryFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 2 && File == EComputerFile::SumCpp;
}

bool UComputerWidget::IsNight2RiddleFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 2 && File == EComputerFile::FibCpp;
}

bool UComputerWidget::IsNight2TrapHallwayFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 2 && File == EComputerFile::SeventeenC;
}

bool UComputerWidget::IsNight2RedLightFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 2 && File == EComputerFile::PrimeCpp;
}

bool UComputerWidget::IsNight2WordleFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 2 && File == EComputerFile::SlideCpp;
}

bool UComputerWidget::IsNight3CircuitFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 3 && File == EComputerFile::SumCpp;
}

bool UComputerWidget::IsNight3CubeFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 3 && File == EComputerFile::FibCpp;
}

bool UComputerWidget::IsNight3FroggerFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 3 && File == EComputerFile::SeventeenC;
}

bool UComputerWidget::IsNight3AsteroidsFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 3 && File == EComputerFile::PrimeCpp;
}

bool UComputerWidget::IsNight3FinalRiddleFile(EComputerFile File) const
{
	return !bIsTutorialMode && GetActiveNightNumberForComputer() == 3 && File == EComputerFile::SlideCpp;
}

FString UComputerWidget::GetFileName(EComputerFile File)
{
	switch (File)
	{
	case EComputerFile::SumCpp: return bIsTutorialMode ? TEXT("helloworld.py") : (IsNight2MusicMemoryFile(File) ? TEXT("melody.exe") : (IsNight3CircuitFile(File) ? TEXT("circuit.exe") : TEXT("sum.cpp")));
	case EComputerFile::FibCpp: return IsNight2RiddleFile(File) ? TEXT("riddle.txt") : (IsNight3CubeFile(File) ? TEXT("cube.exe") : TEXT("maze.exe"));
	case EComputerFile::SeventeenC: return IsNight2TrapHallwayFile(File) ? TEXT("hallway.exe") : (IsNight3FroggerFile(File) ? TEXT("frogger.exe") : TEXT("Seventeen.c"));
	// case EComputerFile::FactCpp: return TEXT("fact.cpp");
	case EComputerFile::PrimeCpp: return IsNight2RedLightFile(File) ? TEXT("redlight.exe") : (IsNight3AsteroidsFile(File) ? TEXT("asteroids.exe") : TEXT("prime.cpp"));
	case EComputerFile::SlideCpp: return IsNight2WordleFile(File) ? TEXT("wordle.exe") : (IsNight3FinalRiddleFile(File) ? TEXT("final.txt") : TEXT("slide.cpp"));
	default: return TEXT("");
	}
}

// Displays Home Screen
void UComputerWidget::ShowHome()
{
	StopNight2MusicMemoryPlayback();
	SetLastScreenHomeInSubsystem();
	ScreenSwitcher->SetActiveWidget(HomeScreen);
	PopulateHomeButtons();
	ExitMazeMode();
	RefreshNightObjectiveUIState();
	UpdateResponsiveLayout(true);
}

// Displays file editor
void UComputerWidget::ShowEditor(EComputerFile FileToShow)
{
	StopNight2MusicMemoryPlayback();
	CacheCurrentEditorInputsToSubsystem();
	SetLastScreenEditorInSubsystem(FileToShow);
	if (FileToShow == EComputerFile::FibCpp && !IsNight2RiddleFile(FileToShow) && !IsNight3CubeFile(FileToShow))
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
	if (IsNight2TrapHallwayFile(FileToShow) || IsNight2RedLightFile(FileToShow) || IsNight3FroggerFile(FileToShow))
	{
		SetKeyboardFocus();
	}
}


#if WITH_DEV_AUTOMATION_TESTS
void UComputerWidget::InitTest()
{
	if (!WidgetTree || !ScreenSwitcher || !HomeScreen || !EditorScreen)
	{
		RebuildWidget();
	}

	TestNightNumberOverride = 1;
	bTestSkipWorldDependentRewards = true;
}

void UComputerWidget::ShowHomeTest()
{
	StopNight2MusicMemoryPlayback();
	if (ScreenSwitcher && HomeScreen)
	{
		ScreenSwitcher->SetActiveWidget(HomeScreen);
	}
	ExitMazeMode();
	PopulateHomeButtons();
	UpdateResponsiveLayout(false);
}

void UComputerWidget::ShowEditorTest(EComputerFile FileToShow)
{
	StopNight2MusicMemoryPlayback();
	if (FileToShow == EComputerFile::FibCpp && !IsNight2RiddleFile(FileToShow) && !IsNight3CubeFile(FileToShow))
	{
		EnterMazeMode();
		return;
	}

	ExitMazeMode();
	CurrentFile = FileToShow;
	if (ScreenSwitcher && EditorScreen)
	{
		ScreenSwitcher->SetActiveWidget(EditorScreen);
	}
	LoadFile(FileToShow);
	if (FeedbackText)
	{
		FeedbackText->SetText(FText::GetEmpty());
	}
	UpdateSubmitButtonVisibility();
	UpdateResponsiveLayout(false);
}

void UComputerWidget::SetTestNightNumber(int32 NightNumber)
{
	TestNightNumberOverride = FMath::Max(1, NightNumber);
}

void UComputerWidget::SetTestCurrentProgress(int32 InProgress)
{
	CurrentProgress = FMath::Clamp(InProgress, 1, AllPuzzlesCompleteProgressValue);
	UpdateSubmitButtonVisibility();
}

void UComputerWidget::SetTestSkipWorldDependentRewards(bool bSkip)
{
	bTestSkipWorldDependentRewards = bSkip;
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
	Night3CircuitStatusText = nullptr;
	Night3CircuitGrid = nullptr;
	Night3CircuitButtons.Empty();
	Night3CircuitBorders.Empty();
	Night3CircuitTexts.Empty();
	Night3CubeStatusText = nullptr;
	Night3CubePieceLayers.Empty();
	Night3CubeRotateButtons.Empty();
	Night3CubeRotateButtonTexts.Empty();
	Night2TrapHallwayStatusText = nullptr;
	Night2TrapHallwayRenderText = nullptr;
	Night2TrapHallwayBypassInput = nullptr;
	bNight2TrapHallwayMoveLeft = false;
	bNight2TrapHallwayMoveRight = false;
	Night2RedLightStatusText = nullptr;
	Night2RedLightRenderText = nullptr;
	Night2RedLightBypassInput = nullptr;
	Night2WordleStatusText = nullptr;
	Night2WordleGrid = nullptr;
	Night2WordleTileBorders.Empty();
	Night2WordleTileTexts.Empty();
	Night2WordleGuessInput = nullptr;
	Night2WordleBypassInput = nullptr;
	Night3FroggerStatusText = nullptr;
	Night3FroggerRenderText = nullptr;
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
			else if (IsNight2MusicMemoryFile(FileToShow))
				BuildNight2MusicMemory(CodeVBox, bFileCompleted);
			else if (IsNight3CircuitFile(FileToShow))
				BuildNight3Circuit(CodeVBox, bFileCompleted);
			else
				BuildSumCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::FibCpp:
			if (IsNight2RiddleFile(FileToShow))
				BuildNight2Riddle(CodeVBox, bFileCompleted);
			else if (IsNight3CubeFile(FileToShow))
				BuildNight3Cube(CodeVBox, bFileCompleted);
			else
				BuildFibCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::SeventeenC:
			if (IsNight2TrapHallwayFile(FileToShow))
				BuildNight2TrapHallway(CodeVBox, bFileCompleted);
			else if (IsNight3FroggerFile(FileToShow))
				BuildNight3Frogger(CodeVBox, bFileCompleted);
			else
				BuildSeventeenC(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::PrimeCpp:
			if (IsNight2RedLightFile(FileToShow))
				BuildNight2RedLight(CodeVBox, bFileCompleted);
			else if (IsNight3AsteroidsFile(FileToShow))
				BuildNight3Asteroids(CodeVBox, bFileCompleted);
			else
				BuildPrimeCpp(CodeVBox, bFileCompleted);
			break;
		case EComputerFile::SlideCpp:
			if (IsNight2WordleFile(FileToShow))
				BuildNight2Wordle(CodeVBox, bFileCompleted);
			else if (IsNight3FinalRiddleFile(FileToShow))
				BuildNight3FinalRiddle(CodeVBox, bFileCompleted);
			else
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

FString UComputerWidget::SerializeMusicMemoryIndices(const TArray<int32>& InValues) const
{
	FString Out;
	for (int32 Index = 0; Index < InValues.Num(); ++Index)
	{
		if (Index > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::FromInt(InValues[Index]);
	}
	return Out;
}

TArray<int32> UComputerWidget::DeserializeMusicMemoryIndices(const FString& InText) const
{
	TArray<int32> Out;
	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT(","), true);
	for (const FString& Part : Parts)
	{
		if (!Part.IsNumeric())
		{
			continue;
		}
		const int32 Value = FCString::Atoi(*Part);
		if (Value >= 0 && Value < 9)
		{
			Out.Add(Value);
		}
	}
	return Out;
}

void UComputerWidget::EnsureNight2MusicMemoryStateInitialized()
{
	if (!GetGameInstance())
	{
		return;
	}

	UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub)
	{
		return;
	}

	constexpr int32 SequenceLength = 6;
	FComputerFileRuntimeState& State = Sub->FileRuntimeStates.FindOrAdd(EComputerFile::SumCpp);
	Night2MusicMemorySequence = (State.AnswerTexts.Num() > 0) ? DeserializeMusicMemoryIndices(State.AnswerTexts[0]) : TArray<int32>();
	Night2MusicMemoryPlayerInput = (State.AnswerTexts.Num() > 1) ? DeserializeMusicMemoryIndices(State.AnswerTexts[1]) : TArray<int32>();

	Night2MusicMemorySequence.RemoveAll([](int32 Value) { return Value < 0 || Value >= 9; });
	Night2MusicMemoryPlayerInput.RemoveAll([](int32 Value) { return Value < 0 || Value >= 9; });

	if (Night2MusicMemorySequence.Num() != SequenceLength)
	{
		Night2MusicMemorySequence.Reset();
		for (int32 Index = 0; Index < SequenceLength; ++Index)
		{
			Night2MusicMemorySequence.Add(FMath::RandRange(0, 8));
		}
	}

	if (Night2MusicMemoryPlayerInput.Num() > SequenceLength)
	{
		Night2MusicMemoryPlayerInput.SetNum(SequenceLength);
	}

	State.AnswerTexts.SetNum(2);
	State.AnswerTexts[0] = SerializeMusicMemoryIndices(Night2MusicMemorySequence);
	State.AnswerTexts[1] = SerializeMusicMemoryIndices(Night2MusicMemoryPlayerInput);
}

void UComputerWidget::RefreshNight2MusicMemoryText()
{
	static const TCHAR* NoteNames[9] = { TEXT("C"), TEXT("D"), TEXT("E"), TEXT("F"), TEXT("G"), TEXT("A"), TEXT("B"), TEXT("C5"), TEXT("D5") };
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);

	if (Night2MusicMemoryStatusText)
	{
		if (bCompleted)
		{
			Night2MusicMemoryStatusText->SetText(FText::FromString(TEXT("Melody recovered. Binary string unlocked.")));
			Night2MusicMemoryStatusText->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
		}
		else if (bNight2MusicMemoryIsPlaying)
		{
			Night2MusicMemoryStatusText->SetText(FText::FromString(TEXT("Watch the flashing yellow pad...")));
			Night2MusicMemoryStatusText->SetColorAndOpacity(FLinearColor(0.95f, 0.35f, 0.10f, 1.0f));
		}
		else
		{
			Night2MusicMemoryStatusText->SetText(FText::FromString(TEXT("Replay the 6-note melody by clicking the matching buttons.")));
			Night2MusicMemoryStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}

	if (Night2MusicMemoryInputText)
	{
		FString InputLine = FString::Printf(TEXT("Input: %d / %d"), Night2MusicMemoryPlayerInput.Num(), Night2MusicMemorySequence.Num());
		if (Night2MusicMemoryPlayerInput.Num() > 0)
		{
			InputLine += TEXT("    ");
			for (int32 Index = 0; Index < Night2MusicMemoryPlayerInput.Num(); ++Index)
			{
				if (Index > 0)
				{
					InputLine += TEXT(" - ");
				}
				const int32 Value = Night2MusicMemoryPlayerInput[Index];
				InputLine += (Value >= 0 && Value < 9) ? NoteNames[Value] : TEXT("?");
			}
		}
		Night2MusicMemoryInputText->SetText(FText::FromString(InputLine));
	}

	// Keep the pads enabled while the melody plays so Unreal does not apply the dimmed
	// disabled-button style over the accessibility flash. Clicks during playback are
	// still ignored by HandleNight2MusicMemoryButtonPressed.
	for (UButton* Button : Night2MusicMemoryButtons)
	{
		if (Button)
		{
			Button->SetIsEnabled(!bCompleted);
		}
	}

	UpdateNight2MusicMemoryButtonVisuals();

	if (Night2MusicMemoryReplayButton)
	{
		Night2MusicMemoryReplayButton->SetIsEnabled(!bNight2MusicMemoryIsPlaying && Night2MusicMemorySequence.Num() > 0);
	}

	if (Night2MusicMemoryClearButton)
	{
		Night2MusicMemoryClearButton->SetIsEnabled(!bNight2MusicMemoryIsPlaying && !bCompleted);
	}

	if (Night2MusicMemoryBypassInput)
	{
		Night2MusicMemoryBypassInput->SetIsEnabled(!bNight2MusicMemoryIsPlaying && !bCompleted);
	}
}

void UComputerWidget::UpdateNight2MusicMemoryButtonVisuals()
{
	static const TCHAR* NoteNames[9] = { TEXT("C"), TEXT("D"), TEXT("E"), TEXT("F"), TEXT("G"), TEXT("A"), TEXT("B"), TEXT("C5"), TEXT("D5") };

	for (int32 Index = 0; Index < Night2MusicMemoryButtons.Num(); ++Index)
	{
		const bool bHighlighted = (Index == Night2MusicMemoryHighlightedIndex);
		const FLinearColor BaseColor = Night2MusicMemoryButtonBaseColors.IsValidIndex(Index)
			? Night2MusicMemoryButtonBaseColors[Index]
			: FLinearColor(0.75f, 0.82f, 0.95f, 1.f);

		if (UButton* Button = Night2MusicMemoryButtons[Index])
		{
			// High-contrast flash for players who cannot hear the melody.
			// Dim non-active pads during playback so the active note stands out.
			Button->SetBackgroundColor(bHighlighted ? FLinearColor(1.0f, 0.92f, 0.05f, 1.f) : BaseColor);
			Button->SetRenderOpacity((Night2MusicMemoryHighlightedIndex != INDEX_NONE && !bHighlighted) ? 0.52f : 1.0f);
		}

		if (Night2MusicMemoryButtonTexts.IsValidIndex(Index) && Night2MusicMemoryButtonTexts[Index])
		{
			UTextBlock* Label = Night2MusicMemoryButtonTexts[Index];
			const FString NoteLabel = (Index >= 0 && Index < 9) ? FString(NoteNames[Index]) : FString(TEXT("?"));
			Label->SetText(FText::FromString(bHighlighted ? FString::Printf(TEXT(">> %s <<"), *NoteLabel) : NoteLabel));

			FSlateFontInfo LabelFont = Label->GetFont();
			LabelFont.Size = bHighlighted ? 34 : 24;
			Label->SetFont(LabelFont);

			Label->SetColorAndOpacity(bHighlighted
				? FLinearColor(0.02f, 0.02f, 0.02f, 1.f)
				: FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}
}

void UComputerWidget::ClearNight2MusicMemoryHighlight()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Night2MusicMemoryHighlightTimerHandle);
	}
	Night2MusicMemoryHighlightedIndex = INDEX_NONE;
	UpdateNight2MusicMemoryButtonVisuals();
}

void UComputerWidget::HighlightNight2MusicMemoryButton(int32 ButtonIndex, float HighlightDuration)
{
	if (!Night2MusicMemoryButtons.IsValidIndex(ButtonIndex))
	{
		ClearNight2MusicMemoryHighlight();
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Night2MusicMemoryHighlightTimerHandle);
	}

	Night2MusicMemoryHighlightedIndex = ButtonIndex;
	UpdateNight2MusicMemoryButtonVisuals();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			Night2MusicMemoryHighlightTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this, ButtonIndex]()
			{
				if (Night2MusicMemoryHighlightedIndex == ButtonIndex)
				{
					Night2MusicMemoryHighlightedIndex = INDEX_NONE;
					UpdateNight2MusicMemoryButtonVisuals();
				}
			}),
			HighlightDuration,
			false);
	}
}

void UComputerWidget::PlayNight2MusicMemoryButtonSound(int32 ButtonIndex)
{
	const int32 SafeIndex = FMath::Clamp(ButtonIndex, 0, 8);
	HighlightNight2MusicMemoryButton(SafeIndex, 0.55f);

	if (Night2MusicMemoryStatusText && bNight2MusicMemoryIsPlaying)
	{
		const int32 VisibleStep = FMath::Clamp(Night2MusicMemoryPlaybackIndex + 1, 1, Night2MusicMemorySequence.Num());
		Night2MusicMemoryStatusText->SetText(FText::FromString(FString::Printf(TEXT("Watch the flashing yellow pad... %d / %d"), VisibleStep, Night2MusicMemorySequence.Num())));
	}

	if (Night2MusicMemorySounds.Num() <= SafeIndex || !Night2MusicMemorySounds[SafeIndex])
	{
		return;
	}

	if (!PocAudioUtils::IsMasterVolumeMuted())
	{
		UGameplayStatics::SpawnSound2D(this, Night2MusicMemorySounds[SafeIndex], PocAudioUtils::ScaleByMasterVolume(1.0f));
	}
}

void UComputerWidget::StopNight2MusicMemoryPlayback()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Night2MusicMemoryPlaybackTimerHandle);
	}
	bNight2MusicMemoryInitialPlaybackQueued = false;
	bNight2MusicMemoryIsPlaying = false;
	Night2MusicMemoryPlaybackIndex = INDEX_NONE;
	ClearNight2MusicMemoryHighlight();
	RefreshNight2MusicMemoryText();
}

void UComputerWidget::StartNight2MusicMemoryPlayback()
{
	if (!IsNight2MusicMemoryFile(CurrentFile) || Night2MusicMemorySequence.Num() == 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	StopNight2MusicMemoryPlayback();
	bNight2MusicMemoryIsPlaying = true;
	Night2MusicMemoryPlaybackIndex = 0;
	RefreshNight2MusicMemoryText();

	PlayNight2MusicMemoryButtonSound(Night2MusicMemorySequence[Night2MusicMemoryPlaybackIndex]);
	++Night2MusicMemoryPlaybackIndex;

	World->GetTimerManager().SetTimer(
		Night2MusicMemoryPlaybackTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (Night2MusicMemoryPlaybackIndex < 0 || Night2MusicMemoryPlaybackIndex >= Night2MusicMemorySequence.Num())
			{
				StopNight2MusicMemoryPlayback();
				return;
			}

			PlayNight2MusicMemoryButtonSound(Night2MusicMemorySequence[Night2MusicMemoryPlaybackIndex]);
			++Night2MusicMemoryPlaybackIndex;
		}),
		0.55f,
		true);
}

void UComputerWidget::QueueNight2MusicMemoryInitialPlayback()
{
	if (!IsNight2MusicMemoryFile(CurrentFile) || static_cast<int32>(CurrentFile) < CurrentProgress)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	bNight2MusicMemoryInitialPlaybackQueued = true;
	World->GetTimerManager().ClearTimer(Night2MusicMemoryPlaybackTimerHandle);
	World->GetTimerManager().SetTimer(
		Night2MusicMemoryPlaybackTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bNight2MusicMemoryInitialPlaybackQueued = false;
			if (CurrentFile == EComputerFile::SumCpp && IsNight2MusicMemoryFile(CurrentFile))
			{
				StartNight2MusicMemoryPlayback();
			}
		}),
		0.25f,
		false);
}

void UComputerWidget::EvaluateNight2MusicMemoryInput()
{
	if (Night2MusicMemorySequence.Num() == 0)
	{
		return;
	}

	if (Night2MusicMemoryPlayerInput.Num() < Night2MusicMemorySequence.Num())
	{
		RefreshNight2MusicMemoryText();
		return;
	}

	const bool bCorrect = Night2MusicMemoryPlayerInput == Night2MusicMemorySequence;
	ShowFeedback(bCorrect, TArray<bool>());
	OnAnswerValidated.Broadcast(bCorrect);
	if (!bCorrect)
	{
		Night2MusicMemoryPlayerInput.Reset();
	}
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2MusicMemoryText();
}

void UComputerWidget::HandleNight2MusicMemoryButtonPressed(int32 ButtonIndex)
{
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanInteract = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress && !bNight2MusicMemoryIsPlaying);
	if (!bCanInteract)
	{
		return;
	}

	PlayNight2MusicMemoryButtonSound(ButtonIndex);
	Night2MusicMemoryPlayerInput.Add(ButtonIndex);
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2MusicMemoryText();

	if (Night2MusicMemoryPlayerInput.Num() >= Night2MusicMemorySequence.Num())
	{
		EvaluateNight2MusicMemoryInput();
	}
}


void UComputerWidget::EnsureNight3CircuitStateInitialized()
{
	if (bNight3CircuitInitialized)
	{
		return;
	}

	bNight3CircuitInitialized = true;
	Night3CircuitRotations.SetNum(Night3CircuitCellCount);
	for (int32 Index = 0; Index < Night3CircuitCellCount; ++Index)
	{
		Night3CircuitRotations[Index] = Night3CircuitBaseRotations[Index];
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::SumCpp))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight3CircuitState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

FString UComputerWidget::SerializeNight3CircuitState() const
{
	if (Night3CircuitRotations.Num() != Night3CircuitCellCount)
	{
		return FString();
	}

	FString Out;
	for (int32 Index = 0; Index < Night3CircuitCellCount; ++Index)
	{
		if (Index > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::FromInt(Night3CircuitRotations[Index]);
	}
	return Out;
}

void UComputerWidget::DeserializeNight3CircuitState(const FString& InText)
{
	Night3CircuitRotations.SetNum(Night3CircuitCellCount);
	for (int32 Index = 0; Index < Night3CircuitCellCount; ++Index)
	{
		Night3CircuitRotations[Index] = Night3CircuitBaseRotations[Index];
	}

	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT(","), true);
	if (Parts.Num() != Night3CircuitCellCount)
	{
		return;
	}

	for (int32 Index = 0; Index < Night3CircuitCellCount; ++Index)
	{
		const int32 ParsedRotation = FCString::Atoi(*Parts[Index]);
		Night3CircuitRotations[Index] = (Night3CircuitPieceKinds[Index] == ENight3CircuitPieceKind::Straight)
			? (ParsedRotation % 2 + 2) % 2
			: (ParsedRotation % 4 + 4) % 4;
	}
}

void UComputerWidget::RefreshNight3CircuitBoard()
{
	if (!Night3CircuitStatusText)
	{
		return;
	}

	EnsureNight3CircuitStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanInteract = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress);

	TSet<int32> Energized;
	GetNight3CircuitEnergizedCells(Night3CircuitRotations, Energized);
	const bool bSolved = IsNight3CircuitSolvedForRotations(Night3CircuitRotations);

	for (int32 Index = 0; Index < Night3CircuitCellCount; ++Index)
	{
		if (Night3CircuitTexts.IsValidIndex(Index) && Night3CircuitTexts[Index])
		{
			const FString Glyph = GetNight3CircuitGlyph(Night3CircuitPieceKinds[Index], Night3CircuitRotations[Index]);
			FString TileLabel = Glyph;
			FSlateFontInfo TileFont = FCoreStyle::GetDefaultFontStyle("Bold", 60);
			if (Index == Night3CircuitStartIndex)
			{
				TileLabel = FString::Printf(TEXT("IN\n%s"), *Glyph);
				TileFont = FCoreStyle::GetDefaultFontStyle("Regular", 30);
			}
			else if (Index == Night3CircuitSinkIndex)
			{
				TileLabel = FString::Printf(TEXT("OUT\n%s"), *Glyph);
				TileFont = FCoreStyle::GetDefaultFontStyle("Regular", 30);
			}

			Night3CircuitTexts[Index]->SetText(FText::FromString(TileLabel));
			Night3CircuitTexts[Index]->SetFont(TileFont);
			Night3CircuitTexts[Index]->SetColorAndOpacity(FLinearColor(0.05f, 0.05f, 0.05f, 1.f));
		}

		if (Night3CircuitBorders.IsValidIndex(Index) && Night3CircuitBorders[Index])
		{
			FLinearColor CellColor = Night3CircuitTurnable[Index]
				? FLinearColor(0.42f, 0.66f, 0.93f, 1.f)
				: FLinearColor(0.67f, 0.70f, 0.74f, 1.f);

			if (Index == Night3CircuitStartIndex)
			{
				CellColor = FLinearColor(0.87f, 0.47f, 0.28f, 1.f);
			}
			else if (Index == Night3CircuitSinkIndex)
			{
				CellColor = FLinearColor(0.40f, 0.72f, 0.44f, 1.f);
			}

			if (Energized.Contains(Index))
			{
				CellColor = FLinearColor(0.96f, 0.82f, 0.36f, 1.f);
				if (Index == Night3CircuitSinkIndex && !bSolved)
				{
					CellColor = FLinearColor(0.76f, 0.87f, 0.38f, 1.f);
				}
			}
			if (Index == Night3CircuitSinkIndex && bSolved)
			{
				CellColor = FLinearColor(0.45f, 0.90f, 0.55f, 1.f);
			}
			Night3CircuitBorders[Index]->SetBrushColor(CellColor);
		}

		if (Night3CircuitButtons.IsValidIndex(Index) && Night3CircuitButtons[Index])
		{
			Night3CircuitButtons[Index]->SetIsEnabled(bCanInteract && Night3CircuitTurnable[Index]);
		}
	}

	if (Night3CircuitStatusText)
	{
		if (bCompleted)
		{
			Night3CircuitStatusText->SetText(FText::FromString(TEXT("Circuit restored. Binary string unlocked.")));
			Night3CircuitStatusText->SetColorAndOpacity(FLinearColor(0.20f, 0.55f, 0.20f, 1.f));
		}
		else
		{
			Night3CircuitStatusText->SetText(FText::FromString(TEXT("Route power from the orange IN panel to the green OUT panel. Only the 3 blue panels rotate.")));
			Night3CircuitStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}
}

void UComputerWidget::HandleNight3CircuitTileClicked(int32 TileIndex)
{
	EnsureNight3CircuitStateInitialized();
	if (!Night3CircuitTurnable[TileIndex] || static_cast<int32>(CurrentFile) != CurrentProgress || static_cast<int32>(CurrentFile) > MaxPuzzleCount)
	{
		RefreshNight3CircuitBoard();
		return;
	}

	if (Night3CircuitPieceKinds[TileIndex] == ENight3CircuitPieceKind::Straight)
	{
		Night3CircuitRotations[TileIndex] = (Night3CircuitRotations[TileIndex] + 1) % 2;
	}
	else
	{
		Night3CircuitRotations[TileIndex] = (Night3CircuitRotations[TileIndex] + 1) % 4;
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3CircuitBoard();
	if (IsNight3CircuitSolvedForRotations(Night3CircuitRotations))
	{
		CompleteNight3Circuit();
		OnAnswerValidated.Broadcast(true);
	}
}

void UComputerWidget::CompleteNight3Circuit()
{
	if (CurrentFile != EComputerFile::SumCpp || !IsNight3CircuitFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	EnsureBinaryCodeForFile(EComputerFile::SumCpp);
	OnPuzzleCompleted.Broadcast(EComputerFile::SumCpp);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Circuit restored. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.18f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight3CircuitBoard();
}

void UComputerWidget::EnsureNight3CubeStateInitialized()
{
	if (bNight3CubeInitialized)
	{
		return;
	}

	bNight3CubeInitialized = true;
	Night3CubeRotations.SetNum(Night3CubePieceCount);
	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		Night3CubeRotations[Index] = Night3CubeInitialRotations[Index];
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::FibCpp))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight3CubeState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

FString UComputerWidget::SerializeNight3CubeState() const
{
	if (Night3CubeRotations.Num() != Night3CubePieceCount)
	{
		return FString();
	}

	FString Out;
	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		if (Index > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::FromInt(((Night3CubeRotations[Index] % 4) + 4) % 4);
	}
	return Out;
}

void UComputerWidget::DeserializeNight3CubeState(const FString& InText)
{
	Night3CubeRotations.SetNum(Night3CubePieceCount);
	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		Night3CubeRotations[Index] = Night3CubeInitialRotations[Index];
	}

	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT(","), true);
	if (Parts.Num() != Night3CubePieceCount)
	{
		return;
	}

	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		Night3CubeRotations[Index] = (FCString::Atoi(*Parts[Index]) % 4 + 4) % 4;
	}
}

void UComputerWidget::RefreshNight3CubeBoard()
{
	if (!Night3CubeStatusText)
	{
		return;
	}

	EnsureNight3CubeStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanInteract = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress);

	static const FLinearColor PieceColors[Night3CubePieceCount] =
	{
		FLinearColor(0.98f, 0.62f, 0.75f, 1.f),
		FLinearColor(0.57f, 0.87f, 0.95f, 1.f),
		FLinearColor(0.98f, 0.88f, 0.53f, 1.f),
		FLinearColor(0.73f, 0.94f, 0.73f, 1.f)
	};

	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		if (Night3CubePieceLayers.IsValidIndex(Index) && Night3CubePieceLayers[Index])
		{
			Night3CubePieceLayers[Index]->SetRenderTransformAngle(static_cast<float>(Night3CubeRotations[Index] * 90));
			Night3CubePieceLayers[Index]->SetRenderOpacity(bCompleted ? 0.92f : 0.88f);
		}

		if (Night3CubeRotateButtons.IsValidIndex(Index) && Night3CubeRotateButtons[Index])
		{
			Night3CubeRotateButtons[Index]->SetIsEnabled(bCanInteract);
			Night3CubeRotateButtons[Index]->SetBackgroundColor(PieceColors[Index]);
		}

		if (Night3CubeRotateButtonTexts.IsValidIndex(Index) && Night3CubeRotateButtonTexts[Index])
		{
			Night3CubeRotateButtonTexts[Index]->SetText(FText::FromString(FString::Printf(TEXT("Piece %c  (%d°)"), TCHAR('A' + Index), Night3CubeRotations[Index] * 90)));
		}
	}

	if (bCompleted)
	{
		Night3CubeStatusText->SetText(FText::FromString(TEXT("Cube reconstructed. Binary string unlocked.")));
		Night3CubeStatusText->SetColorAndOpacity(FLinearColor(0.20f, 0.55f, 0.20f, 1.f));
	}
	else
	{
		Night3CubeStatusText->SetText(FText::FromString(TEXT("Rotate each colored piece until its lines sit directly on top of the gray cube outline.")));
		Night3CubeStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
	}
}

void UComputerWidget::HandleNight3CubePieceClicked(int32 PieceIndex)
{
	EnsureNight3CubeStateInitialized();
	if (!Night3CubeRotations.IsValidIndex(PieceIndex) || static_cast<int32>(CurrentFile) != CurrentProgress || static_cast<int32>(CurrentFile) > MaxPuzzleCount)
	{
		RefreshNight3CubeBoard();
		return;
	}

	Night3CubeRotations[PieceIndex] = (Night3CubeRotations[PieceIndex] + 1) % 4;
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3CubeBoard();
	if (IsNight3CubeSolvedForRotations(Night3CubeRotations))
	{
		CompleteNight3Cube();
		OnAnswerValidated.Broadcast(true);
	}
}

void UComputerWidget::CompleteNight3Cube()
{
	if (CurrentFile != EComputerFile::FibCpp || !IsNight3CubeFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	for (int32 Index = 0; Index < Night3CubePieceCount; ++Index)
	{
		if (Night3CubeRotations.IsValidIndex(Index))
		{
			Night3CubeRotations[Index] = 0;
		}
	}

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

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Cube reconstructed. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.18f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight3CubeBoard();
}

void UComputerWidget::EnsureNight3FroggerStateInitialized()
{
	if (bNight3FroggerInitialized)
	{
		return;
	}

	bNight3FroggerInitialized = true;
	Night3FroggerLaneOffsets.SetNum(Night3FroggerLaneCount);
	ResetNight3FroggerState(true);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::SeventeenC))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight3FroggerState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

void UComputerWidget::ResetNight3FroggerState(bool bResetDeathsAndLanes)
{
	Night3FroggerPlayerX = Night3FroggerStartX;
	Night3FroggerPlayerRow = Night3FroggerStartRow;

	if (bResetDeathsAndLanes)
	{
		Night3FroggerDeaths = 0;
		Night3FroggerLaneOffsets.SetNum(Night3FroggerLaneCount);
		for (int32 LaneIndex = 0; LaneIndex < Night3FroggerLaneCount; ++LaneIndex)
		{
			Night3FroggerLaneOffsets[LaneIndex] = Night3FroggerLaneInitialOffsets[LaneIndex];
		}
	}
}

FString UComputerWidget::SerializeNight3FroggerState() const
{
	FString Out = FString::Printf(TEXT("%.3f|%d|%d"), Night3FroggerPlayerX, Night3FroggerPlayerRow, Night3FroggerDeaths);
	for (int32 LaneIndex = 0; LaneIndex < Night3FroggerLaneOffsets.Num(); ++LaneIndex)
	{
		Out += FString::Printf(TEXT("|%.3f"), Night3FroggerLaneOffsets[LaneIndex]);
	}
	return Out;
}

void UComputerWidget::DeserializeNight3FroggerState(const FString& InText)
{
	ResetNight3FroggerState(true);

	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT("|"), true);
	if (Parts.Num() < 3)
	{
		return;
	}

	Night3FroggerPlayerX = FMath::Clamp(FCString::Atof(*Parts[0]), Night3FroggerMinX, Night3FroggerMaxX);
	Night3FroggerPlayerRow = FMath::Clamp(FCString::Atoi(*Parts[1]), Night3FroggerGoalRow, Night3FroggerStartRow);
	Night3FroggerDeaths = FMath::Max(0, FCString::Atoi(*Parts[2]));
	for (int32 LaneIndex = 0; LaneIndex < Night3FroggerLaneCount && (LaneIndex + 3) < Parts.Num(); ++LaneIndex)
	{
		Night3FroggerLaneOffsets[LaneIndex] = WrapNight3FroggerLaneOffset(FCString::Atof(*Parts[LaneIndex + 3]));
	}
}

void UComputerWidget::RefreshNight3FroggerText()
{
	if (!Night3FroggerRenderText)
	{
		return;
	}

	EnsureNight3FroggerStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	TArray<FString> Rows;
	Rows.SetNum(Night3FroggerHeight);
	for (int32 Row = 0; Row < Night3FroggerHeight; ++Row)
	{
		Rows[Row] = FString::ChrN(Night3FroggerWidth, ' ');
	}

	for (int32 X = 0; X < Night3FroggerWidth; ++X)
	{
		Rows[0][X] = '#';
		Rows[Night3FroggerHeight - 1][X] = '#';
	}
	for (int32 Row = 1; Row < Night3FroggerHeight - 1; ++Row)
	{
		Rows[Row][0] = '#';
		Rows[Row][Night3FroggerWidth - 1] = '#';
		for (int32 Col = 1; Col < Night3FroggerWidth - 1; ++Col)
		{
			TCHAR FillChar = ' ';
			if (Row >= Night3FroggerWaterTopRow && Row <= Night3FroggerWaterBottomRow)
			{
				FillChar = '~';
			}
			else if (Row == Night3FroggerSafeMidRow || Row == Night3FroggerStartRow)
			{
				FillChar = '=';
			}
			else if (Row >= Night3FroggerRoadTopRow && Row <= Night3FroggerRoadBottomRow)
			{
				FillChar = '.';
			}
			Rows[Row][Col] = FillChar;
		}
	}

	for (int32 Col = 1; Col < Night3FroggerWidth - 1; ++Col)
	{
		Rows[Night3FroggerGoalRow][Col] = IsNight3FroggerGoalColumn(Col) ? 'U' : ' ';
	}

	for (int32 LaneIndex = 0; LaneIndex < Night3FroggerLaneCount; ++LaneIndex)
	{
		const int32 Row = (LaneIndex < 3) ? (Night3FroggerWaterTopRow + LaneIndex) : (Night3FroggerRoadTopRow + (LaneIndex - 3));
		DrawNight3FroggerLaneObjects(Rows[Row], LaneIndex, Night3FroggerLaneOffsets.IsValidIndex(LaneIndex) ? Night3FroggerLaneOffsets[LaneIndex] : 0.0f);
	}

	const int32 PlayerCol = FMath::Clamp(FMath::RoundToInt(Night3FroggerPlayerX), 1, Night3FroggerWidth - 2);
	const int32 PlayerRow = FMath::Clamp(Night3FroggerPlayerRow, 1, Night3FroggerHeight - 2);
	Rows[PlayerRow][PlayerCol] = '@';

	Night3FroggerRenderText->SetText(FText::FromString(FString::Join(Rows, TEXT("\n"))));

	if (Night3FroggerStatusText)
	{
		if (bCompleted)
		{
			Night3FroggerStatusText->SetText(FText::FromString(TEXT("Frog escaped the highway. Binary string unlocked.")));
			Night3FroggerStatusText->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
		}
		else
		{
			Night3FroggerStatusText->SetText(FText::FromString(FString::Printf(TEXT("WASD / Arrows move  |  R reset\nCross the road, ride the logs, and jump into any top goal. Deaths: %d"), Night3FroggerDeaths)));
			Night3FroggerStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}
}

void UComputerWidget::CompleteNight3Frogger()
{
	if (CurrentFile != EComputerFile::SeventeenC || !IsNight3FroggerFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	Night3FroggerPlayerRow = Night3FroggerGoalRow;
	Night3FroggerPlayerX = static_cast<float>(Night3FroggerGoalCenters[2]);

	EnsureBinaryCodeForFile(EComputerFile::SeventeenC);
	OnPuzzleCompleted.Broadcast(EComputerFile::SeventeenC);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Frog escaped the highway. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.18f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight3FroggerText();
}

void UComputerWidget::MoveNight3Frogger(int32 DeltaX, int32 DeltaRow)
{
	EnsureNight3FroggerStateInitialized();
	if (CurrentFile != EComputerFile::SeventeenC || !IsNight3FroggerFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		RefreshNight3FroggerText();
		return;
	}

	Night3FroggerPlayerX = FMath::Clamp(Night3FroggerPlayerX + static_cast<float>(DeltaX), Night3FroggerMinX, Night3FroggerMaxX);
	Night3FroggerPlayerRow = FMath::Clamp(Night3FroggerPlayerRow + DeltaRow, Night3FroggerGoalRow, Night3FroggerStartRow);
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3FroggerText();
}

void UComputerWidget::TickNight3Frogger(float InDeltaTime)
{
	EnsureNight3FroggerStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	if (bCompleted)
	{
		RefreshNight3FroggerText();
		return;
	}

	for (int32 LaneIndex = 0; LaneIndex < Night3FroggerLaneCount; ++LaneIndex)
	{
		Night3FroggerLaneOffsets[LaneIndex] = WrapNight3FroggerLaneOffset(Night3FroggerLaneOffsets[LaneIndex] + (Night3FroggerLaneSpeeds[LaneIndex] * InDeltaTime));
	}

	auto ResetAfterFailure = [this](const FString& Message)
	{
		++Night3FroggerDeaths;
		ResetNight3FroggerState(false);
		if (FeedbackText)
		{
			FeedbackText->SetText(FText::FromString(Message));
			FeedbackText->SetColorAndOpacity(FLinearColor(1.0f, 0.4f, 0.4f, 1.f));
		}
		CacheCurrentEditorInputsToSubsystem();
		RefreshNight3FroggerText();
	};

	if (IsNight3FroggerWaterRow(Night3FroggerPlayerRow))
	{
		const int32 LaneIndex = GetNight3FroggerLaneIndexFromRow(Night3FroggerPlayerRow);
		const bool bOnLog = IsNight3FroggerLaneOccupiedAt(Night3FroggerPlayerX, LaneIndex, Night3FroggerLaneOffsets);
		if (!bOnLog)
		{
			ResetAfterFailure(TEXT("You fell into the river."));
			return;
		}

		Night3FroggerPlayerX += Night3FroggerLaneSpeeds[LaneIndex] * InDeltaTime;
		if (Night3FroggerPlayerX < Night3FroggerMinX || Night3FroggerPlayerX > Night3FroggerMaxX)
		{
			ResetAfterFailure(TEXT("A log carried you off-screen."));
			return;
		}
	}
	else if (IsNight3FroggerRoadRow(Night3FroggerPlayerRow))
	{
		const int32 LaneIndex = GetNight3FroggerLaneIndexFromRow(Night3FroggerPlayerRow);
		if (IsNight3FroggerLaneOccupiedAt(Night3FroggerPlayerX, LaneIndex, Night3FroggerLaneOffsets))
		{
			ResetAfterFailure(TEXT("You were flattened by traffic."));
			return;
		}
	}
	else if (Night3FroggerPlayerRow == Night3FroggerGoalRow)
	{
		if (IsNight3FroggerGoalColumn(FMath::RoundToInt(Night3FroggerPlayerX)))
		{
			CompleteNight3Frogger();
			OnAnswerValidated.Broadcast(true);
			return;
		}

		ResetAfterFailure(TEXT("You missed the goal pad."));
		return;
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3FroggerText();
}

void UComputerWidget::OnNight3CubePiece0()
{
	HandleNight3CubePieceClicked(0);
}

void UComputerWidget::OnNight3CubePiece1()
{
	HandleNight3CubePieceClicked(1);
}

void UComputerWidget::OnNight3CubePiece2()
{
	HandleNight3CubePieceClicked(2);
}

void UComputerWidget::OnNight3CubePiece3()
{
	HandleNight3CubePieceClicked(3);
}

void UComputerWidget::OnNight3Asteroid0() { HandleNight3AsteroidClicked(0); }
void UComputerWidget::OnNight3Asteroid1() { HandleNight3AsteroidClicked(1); }
void UComputerWidget::OnNight3Asteroid2() { HandleNight3AsteroidClicked(2); }
void UComputerWidget::OnNight3Asteroid3() { HandleNight3AsteroidClicked(3); }
void UComputerWidget::OnNight3Asteroid4() { HandleNight3AsteroidClicked(4); }
void UComputerWidget::OnNight3Asteroid5() { HandleNight3AsteroidClicked(5); }

void UComputerWidget::OnNight3CircuitTile1()
{
	HandleNight3CircuitTileClicked(1);
}

void UComputerWidget::OnNight3CircuitTile9()
{
	HandleNight3CircuitTileClicked(9);
}

void UComputerWidget::OnNight3CircuitTile11()
{
	HandleNight3CircuitTileClicked(11);
}


void UComputerWidget::EnsureNight3AsteroidsStateInitialized()
{
	if (bNight3AsteroidsInitialized)
	{
		return;
	}

	bNight3AsteroidsInitialized = true;
	ResetNight3AsteroidsState(true);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::PrimeCpp))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight3AsteroidsState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

void UComputerWidget::ResetNight3AsteroidsState(bool bResetDestroyedCount)
{
	Night3AsteroidButtons.SetNum(Night3AsteroidCount);
	Night3AsteroidTexts.SetNum(Night3AsteroidCount);
	Night3AsteroidXs.SetNum(Night3AsteroidCount);
	Night3AsteroidYs.SetNum(Night3AsteroidCount);
	Night3AsteroidSpeeds.SetNum(Night3AsteroidCount);
	Night3AsteroidSizes.SetNum(Night3AsteroidCount);
	Night3AsteroidAngles.SetNum(Night3AsteroidCount);
	Night3AsteroidSpinSpeeds.SetNum(Night3AsteroidCount);

	if (bResetDestroyedCount)
	{
		Night3AsteroidsDestroyed = 0;
	}

	for (int32 Index = 0; Index < Night3AsteroidCount; ++Index)
	{
		GenerateNight3AsteroidFromSeed(3 + Index * 5, Index,
			Night3AsteroidXs[Index],
			Night3AsteroidYs[Index],
			Night3AsteroidSpeeds[Index],
			Night3AsteroidSizes[Index],
			Night3AsteroidAngles[Index],
			Night3AsteroidSpinSpeeds[Index]);
	}
}

FString UComputerWidget::SerializeNight3AsteroidsState() const
{
	FString Out = FString::Printf(TEXT("%d"), Night3AsteroidsDestroyed);
	for (int32 Index = 0; Index < Night3AsteroidCount; ++Index)
	{
		Out += FString::Printf(TEXT("|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f"),
			Night3AsteroidXs.IsValidIndex(Index) ? Night3AsteroidXs[Index] : 0.0f,
			Night3AsteroidYs.IsValidIndex(Index) ? Night3AsteroidYs[Index] : 0.0f,
			Night3AsteroidSpeeds.IsValidIndex(Index) ? Night3AsteroidSpeeds[Index] : 0.0f,
			Night3AsteroidSizes.IsValidIndex(Index) ? Night3AsteroidSizes[Index] : 0.0f,
			Night3AsteroidAngles.IsValidIndex(Index) ? Night3AsteroidAngles[Index] : 0.0f,
			Night3AsteroidSpinSpeeds.IsValidIndex(Index) ? Night3AsteroidSpinSpeeds[Index] : 0.0f);
	}
	return Out;
}

void UComputerWidget::DeserializeNight3AsteroidsState(const FString& InText)
{
	ResetNight3AsteroidsState(true);

	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT("|"), true);
	if (Parts.Num() < 1)
	{
		return;
	}

	Night3AsteroidsDestroyed = FMath::Max(0, FCString::Atoi(*Parts[0]));
	for (int32 Index = 0; Index < Night3AsteroidCount; ++Index)
	{
		const int32 Base = 1 + Index * 6;
		if (Parts.Num() <= Base + 5)
		{
			break;
		}
		Night3AsteroidXs[Index] = FCString::Atof(*Parts[Base]);
		Night3AsteroidYs[Index] = FCString::Atof(*Parts[Base + 1]);
		Night3AsteroidSpeeds[Index] = FCString::Atof(*Parts[Base + 2]);
		Night3AsteroidSizes[Index] = FCString::Atof(*Parts[Base + 3]);
		Night3AsteroidAngles[Index] = FCString::Atof(*Parts[Base + 4]);
		Night3AsteroidSpinSpeeds[Index] = FCString::Atof(*Parts[Base + 5]);
	}
}

void UComputerWidget::RefreshNight3AsteroidsBoard()
{
	EnsureNight3AsteroidsStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanInteract = (!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress);

	for (int32 Index = 0; Index < Night3AsteroidCount; ++Index)
	{
		if (Night3AsteroidButtons.IsValidIndex(Index) && Night3AsteroidButtons[Index])
		{
			Night3AsteroidButtons[Index]->SetIsEnabled(bCanInteract);
			Night3AsteroidButtons[Index]->SetBackgroundColor(FLinearColor(0.44f, 0.31f, 0.18f, 0.96f));
			Night3AsteroidButtons[Index]->SetRenderOpacity(bCompleted ? 0.70f : 1.0f);
			Night3AsteroidButtons[Index]->SetRenderTransformAngle(Night3AsteroidAngles.IsValidIndex(Index) ? Night3AsteroidAngles[Index] : 0.0f);
			if (UCanvasPanelSlot* AsteroidSlot = Cast<UCanvasPanelSlot>(Night3AsteroidButtons[Index]->Slot))
			{
				const float Size = Night3AsteroidSizes.IsValidIndex(Index) ? Night3AsteroidSizes[Index] : 42.0f;
				const float X = Night3AsteroidXs.IsValidIndex(Index) ? Night3AsteroidXs[Index] : Night3AsteroidSpawnMinX;
				const float Y = Night3AsteroidYs.IsValidIndex(Index) ? Night3AsteroidYs[Index] : Night3AsteroidMinY;
				AsteroidSlot->SetAutoSize(false);
				AsteroidSlot->SetSize(FVector2D(Size, Size));
				AsteroidSlot->SetPosition(FVector2D(X - Size * 0.5f, Y - Size * 0.5f));
			}
		}
		if (Night3AsteroidTexts.IsValidIndex(Index) && Night3AsteroidTexts[Index])
		{
			Night3AsteroidTexts[Index]->SetText(FText::FromString(TEXT("✦")));
		}
	}

	if (Night3AsteroidsStatusText)
	{
		if (bCompleted)
		{
			Night3AsteroidsStatusText->SetText(FText::FromString(TEXT("Asteroid field cleared. Binary string unlocked.")));
			Night3AsteroidsStatusText->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
		}
		else
		{
			Night3AsteroidsStatusText->SetText(FText::FromString(FString::Printf(TEXT("Destroy 10 asteroids before they drift away. Destroyed: %d / %d"), Night3AsteroidsDestroyed, Night3AsteroidTargetDestroyed)));
			Night3AsteroidsStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}
}

void UComputerWidget::TickNight3Asteroids(float InDeltaTime)
{
	EnsureNight3AsteroidsStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	if (bCompleted)
	{
		RefreshNight3AsteroidsBoard();
		return;
	}

	for (int32 Index = 0; Index < Night3AsteroidCount; ++Index)
	{
		if (!Night3AsteroidXs.IsValidIndex(Index))
		{
			continue;
		}
		Night3AsteroidXs[Index] -= Night3AsteroidSpeeds[Index] * InDeltaTime;
		Night3AsteroidAngles[Index] = FMath::Fmod(Night3AsteroidAngles[Index] + (Night3AsteroidSpinSpeeds[Index] * InDeltaTime), 360.0f);
		if (Night3AsteroidXs[Index] < -Night3AsteroidSizes[Index])
		{
			GenerateNight3AsteroidFromSeed(100 + Night3AsteroidsDestroyed * 7 + Index * 13, Index,
				Night3AsteroidXs[Index],
				Night3AsteroidYs[Index],
				Night3AsteroidSpeeds[Index],
				Night3AsteroidSizes[Index],
				Night3AsteroidAngles[Index],
				Night3AsteroidSpinSpeeds[Index]);
		}
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3AsteroidsBoard();
}

void UComputerWidget::HandleNight3AsteroidClicked(int32 AsteroidIndex)
{
	EnsureNight3AsteroidsStateInitialized();
	if (CurrentFile != EComputerFile::PrimeCpp || !IsNight3AsteroidsFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		RefreshNight3AsteroidsBoard();
		return;
	}

	if (!Night3AsteroidXs.IsValidIndex(AsteroidIndex))
	{
		return;
	}

	++Night3AsteroidsDestroyed;
	if (Night3AsteroidsDestroyed >= Night3AsteroidTargetDestroyed)
	{
		CompleteNight3Asteroids();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	GenerateNight3AsteroidFromSeed(200 + Night3AsteroidsDestroyed * 11 + AsteroidIndex * 5, AsteroidIndex,
		Night3AsteroidXs[AsteroidIndex],
		Night3AsteroidYs[AsteroidIndex],
		Night3AsteroidSpeeds[AsteroidIndex],
		Night3AsteroidSizes[AsteroidIndex],
		Night3AsteroidAngles[AsteroidIndex],
		Night3AsteroidSpinSpeeds[AsteroidIndex]);

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(FString::Printf(TEXT("Asteroid destroyed. %d / %d cleared."), Night3AsteroidsDestroyed, Night3AsteroidTargetDestroyed)));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.18f, 1.f));
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight3AsteroidsBoard();
}

void UComputerWidget::CompleteNight3Asteroids()
{
	if (CurrentFile != EComputerFile::PrimeCpp || !IsNight3AsteroidsFile(CurrentFile) || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	Night3AsteroidsDestroyed = Night3AsteroidTargetDestroyed;

	EnsureBinaryCodeForFile(EComputerFile::PrimeCpp);
	OnPuzzleCompleted.Broadcast(EComputerFile::PrimeCpp);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Asteroid field cleared. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.18f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight3AsteroidsBoard();
}

void UComputerWidget::EnsureNight2TrapHallwayStateInitialized()
{
	if (bNight2TrapHallwayInitialized)
	{
		return;
	}

	bNight2TrapHallwayInitialized = true;
	ResetNight2TrapHallwayState(true);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::SeventeenC))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight2TrapHallwayState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

void UComputerWidget::ResetNight2TrapHallwayState(bool bResetElapsedTime)
{
	Night2TrapHallwayPlayerX = Night2TrapStartX;
	Night2TrapHallwayPlayerY = Night2TrapStandingY;
	Night2TrapHallwayVelocityY = 0.0f;
	bNight2TrapHallwayMoveLeft = false;
	bNight2TrapHallwayMoveRight = false;
	if (bResetElapsedTime)
	{
		Night2TrapHallwayElapsed = 0.0f;
		Night2TrapHallwayDeaths = 0;
	}
}

FString UComputerWidget::SerializeNight2TrapHallwayState() const
{
	return FString::Printf(TEXT("%.3f,%.3f,%.3f,%.3f,%d"),
		Night2TrapHallwayPlayerX,
		Night2TrapHallwayPlayerY,
		Night2TrapHallwayVelocityY,
		Night2TrapHallwayElapsed,
		Night2TrapHallwayDeaths);
}

void UComputerWidget::DeserializeNight2TrapHallwayState(const FString& InText)
{
	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT(","), true);
	if (Parts.Num() != 5)
	{
		ResetNight2TrapHallwayState(true);
		return;
	}

	Night2TrapHallwayPlayerX = FCString::Atof(*Parts[0]);
	Night2TrapHallwayPlayerY = FCString::Atof(*Parts[1]);
	Night2TrapHallwayVelocityY = FCString::Atof(*Parts[2]);
	Night2TrapHallwayElapsed = FCString::Atof(*Parts[3]);
	Night2TrapHallwayDeaths = FCString::Atoi(*Parts[4]);

	Night2TrapHallwayPlayerX = FMath::Clamp(Night2TrapHallwayPlayerX, 1.0f, Night2TrapGoalX);
	Night2TrapHallwayPlayerY = FMath::Clamp(Night2TrapHallwayPlayerY, 0.0f, Night2TrapStandingY);
	Night2TrapHallwayElapsed = FMath::Max(0.0f, Night2TrapHallwayElapsed);
	Night2TrapHallwayDeaths = FMath::Max(0, Night2TrapHallwayDeaths);
	if (Night2TrapHallwayPlayerY >= Night2TrapStandingY)
	{
		Night2TrapHallwayPlayerY = Night2TrapStandingY;
		Night2TrapHallwayVelocityY = 0.0f;
	}
}

void UComputerWidget::CompleteNight2TrapHallway()
{
	if (CurrentFile != EComputerFile::SeventeenC || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	EnsureBinaryCodeForFile(EComputerFile::SeventeenC);
	OnPuzzleCompleted.Broadcast(EComputerFile::SeventeenC);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Hallway clear. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight2TrapHallwayText();
}

void UComputerWidget::RefreshNight2TrapHallwayText()
{
	if (!Night2TrapHallwayRenderText)
	{
		return;
	}

	EnsureNight2TrapHallwayStateInitialized();

	TArray<FString> Rows;
	Rows.SetNum(Night2TrapHallwayHeight);
	for (int32 Y = 0; Y < Night2TrapHallwayHeight; ++Y)
	{
		Rows[Y] = FString::ChrN(Night2TrapHallwayWidth, ' ');
	}

	for (int32 X = 0; X < Night2TrapHallwayWidth; ++X)
	{
		Rows[0][X] = '#';
		Rows[Night2TrapHallwayFloorRow][X] = (X == 0 || X == Night2TrapHallwayWidth - 1) ? '#' : '=';
		Rows[Night2TrapHallwayHeight - 1][X] = '#';
	}
	for (int32 Y = 1; Y < Night2TrapHallwayHeight - 1; ++Y)
	{
		Rows[Y][0] = '#';
		Rows[Y][Night2TrapHallwayWidth - 1] = '#';
	}

	Rows[Night2TrapHallwayFloorRow - 1][1] = 'S';
	Rows[Night2TrapHallwayFloorRow - 2][static_cast<int32>(Night2TrapGoalX)] = '|';
	Rows[Night2TrapHallwayFloorRow - 1][static_cast<int32>(Night2TrapGoalX)] = '>';

	for (int32 HazardIndex = 0; HazardIndex < Night2TrapHallwayHazardCount; ++HazardIndex)
	{
		const int32 HazardX = Night2TrapHallwayHazardXs[HazardIndex];
		const float LocalTime = FMath::Fmod(Night2TrapHallwayElapsed + Night2TrapHallwayHazardPhases[HazardIndex], Night2TrapCycleDuration);
		const bool bActive = LocalTime < Night2TrapActiveDuration;
		Rows[Night2TrapHallwayFloorRow - 1][HazardX] = bActive ? '^' : '.';
		Rows[Night2TrapHallwayFloorRow - 2][HazardX] = bActive ? '^' : ' ';
	}

	const int32 PlayerX = FMath::Clamp(FMath::RoundToInt(Night2TrapHallwayPlayerX), 1, Night2TrapHallwayWidth - 2);
	const int32 PlayerY = FMath::Clamp(FMath::RoundToInt(Night2TrapHallwayPlayerY), 1, Night2TrapHallwayFloorRow - 1);
	Rows[PlayerY][PlayerX] = '@';

	Night2TrapHallwayRenderText->SetText(FText::FromString(FString::Join(Rows, TEXT("\n"))));

	if (Night2TrapHallwayStatusText)
	{
		if (static_cast<int32>(CurrentFile) < CurrentProgress)
		{
			Night2TrapHallwayStatusText->SetText(FText::FromString(TEXT("Trap hallway cleared. Binary string unlocked.")));
			Night2TrapHallwayStatusText->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
		}
		else
		{
			Night2TrapHallwayStatusText->SetText(FText::FromString(FString::Printf(TEXT("W jump  |  A/D move  |  S reset\nReach the > door without touching the spikes.  Deaths: %d"), Night2TrapHallwayDeaths)));
			Night2TrapHallwayStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}
}

void UComputerWidget::TickNight2TrapHallway(float InDeltaTime)
{
	EnsureNight2TrapHallwayStateInitialized();

	const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanPlay = (!bPuzzleSolved && static_cast<int32>(CurrentFile) == CurrentProgress);
	if (!bCanPlay)
	{
		RefreshNight2TrapHallwayText();
		return;
	}

	Night2TrapHallwayElapsed += InDeltaTime;

	float MoveDirection = 0.0f;
	if (bNight2TrapHallwayMoveLeft != bNight2TrapHallwayMoveRight)
	{
		MoveDirection = bNight2TrapHallwayMoveRight ? 1.0f : -1.0f;
	}
	Night2TrapHallwayPlayerX = FMath::Clamp(Night2TrapHallwayPlayerX + (MoveDirection * Night2TrapMoveSpeed * InDeltaTime), 1.0f, Night2TrapGoalX);

	Night2TrapHallwayVelocityY += Night2TrapGravity * InDeltaTime;
	Night2TrapHallwayPlayerY += Night2TrapHallwayVelocityY * InDeltaTime;
	if (Night2TrapHallwayPlayerY >= Night2TrapStandingY)
	{
		Night2TrapHallwayPlayerY = Night2TrapStandingY;
		Night2TrapHallwayVelocityY = 0.0f;
	}

	for (int32 HazardIndex = 0; HazardIndex < Night2TrapHallwayHazardCount; ++HazardIndex)
	{
		const float LocalTime = FMath::Fmod(Night2TrapHallwayElapsed + Night2TrapHallwayHazardPhases[HazardIndex], Night2TrapCycleDuration);
		const bool bActive = LocalTime < Night2TrapActiveDuration;
		if (!bActive)
		{
			continue;
		}

		const float HazardX = static_cast<float>(Night2TrapHallwayHazardXs[HazardIndex]);
		const bool bHitHorizontally = FMath::Abs(Night2TrapHallwayPlayerX - HazardX) <= 0.45f;
		const bool bLowEnoughToHit = Night2TrapHallwayPlayerY >= (Night2TrapStandingY - 1.45f);
		if (bHitHorizontally && bLowEnoughToHit)
		{
			++Night2TrapHallwayDeaths;
			ResetNight2TrapHallwayState(false);
			if (FeedbackText)
			{
				FeedbackText->SetText(FText::FromString(TEXT("A trap killed you. Try again.")));
				FeedbackText->SetColorAndOpacity(FLinearColor(1.0f, 0.4f, 0.4f, 1.f));
			}
			CacheCurrentEditorInputsToSubsystem();
			RefreshNight2TrapHallwayText();
			return;
		}
	}

	if (Night2TrapHallwayPlayerX >= (Night2TrapGoalX - 0.15f))
	{
		CompleteNight2TrapHallway();
		return;
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2TrapHallwayText();
}

bool UComputerWidget::IsNight2RedLightCurrentlyRed() const
{
	return bNight2RedLightPhaseIsRed;
}

void UComputerWidget::EnsureNight2RedLightStateInitialized()
{
	if (bNight2RedLightInitialized)
	{
		return;
	}

	bNight2RedLightInitialized = true;
	ResetNight2RedLightState(true);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::PrimeCpp))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight2RedLightState(State->AnswerTexts[0]);
				}
			}
		}
	}
}

void UComputerWidget::ResetNight2RedLightState(bool bResetElapsedTime)
{
	Night2RedLightProgress = 0.0f;
	bNight2RedLightIsMoving = false;
	if (bResetElapsedTime)
	{
		Night2RedLightElapsed = 0.0f;
		Night2RedLightStrikes = 0;
		Night2RedLightPhaseElapsed = 0.0f;
		bNight2RedLightPhaseIsRed = false;
		Night2RedLightPhaseDuration = RandomNight2RedLightGreenPhaseDurationSeconds();
	}
}

FString UComputerWidget::SerializeNight2RedLightState() const
{
	return FString::Printf(TEXT("%.3f|%.3f|%d|%d|%.3f|%d|%.3f"),
		Night2RedLightProgress,
		Night2RedLightElapsed,
		bNight2RedLightIsMoving ? 1 : 0,
		Night2RedLightStrikes,
		Night2RedLightPhaseElapsed,
		bNight2RedLightPhaseIsRed ? 1 : 0,
		Night2RedLightPhaseDuration);
}

void UComputerWidget::DeserializeNight2RedLightState(const FString& InText)
{
	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT("|"), false);
	if (Parts.Num() >= 4)
	{
		Night2RedLightProgress = FCString::Atof(*Parts[0]);
		Night2RedLightElapsed = FCString::Atof(*Parts[1]);
		bNight2RedLightIsMoving = FCString::Atoi(*Parts[2]) != 0;
		Night2RedLightStrikes = FCString::Atoi(*Parts[3]);
		if (Parts.Num() >= 7)
		{
			Night2RedLightPhaseElapsed = FMath::Max(0.0f, FCString::Atof(*Parts[4]));
			bNight2RedLightPhaseIsRed = FCString::Atoi(*Parts[5]) != 0;
			const float PhaseMin = bNight2RedLightPhaseIsRed ? Night2RedLightRedPhaseMinSeconds : Night2RedLightGreenPhaseMinSeconds;
			const float PhaseMax = bNight2RedLightPhaseIsRed ? Night2RedLightRedPhaseMaxSeconds : Night2RedLightGreenPhaseMaxSeconds;
			Night2RedLightPhaseDuration = FMath::Clamp(FCString::Atof(*Parts[6]), PhaseMin, PhaseMax);
		}
		else
		{
			Night2RedLightPhaseElapsed = 0.0f;
			bNight2RedLightPhaseIsRed = false;
			Night2RedLightPhaseDuration = RandomNight2RedLightGreenPhaseDurationSeconds();
		}
	}
}

void UComputerWidget::CompleteNight2RedLight()
{
	if (CurrentFile != EComputerFile::PrimeCpp || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	Night2RedLightProgress = Night2RedLightGoalProgress;
	bNight2RedLightIsMoving = false;

	EnsureBinaryCodeForFile(EComputerFile::PrimeCpp);
	OnPuzzleCompleted.Broadcast(EComputerFile::PrimeCpp);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Track clear. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight2RedLightText();
}

void UComputerWidget::RefreshNight2RedLightText()
{
	if (!Night2RedLightRenderText)
	{
		return;
	}

	EnsureNight2RedLightStateInitialized();

	const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bRed = IsNight2RedLightCurrentlyRed();
	const float DisplayProgress = bPuzzleSolved ? Night2RedLightGoalProgress : Night2RedLightProgress;
	const int32 PlayerCell = FMath::Clamp(FMath::RoundToInt((DisplayProgress / Night2RedLightGoalProgress) * (Night2RedLightTrackCells - 1)), 0, Night2RedLightTrackCells - 1);

	FString Track = FString::ChrN(Night2RedLightTrackCells, '-');
	if (Track.Len() > 0)
	{
		Track[0] = 'S';
		Track[Night2RedLightTrackCells - 1] = 'G';
		Track[PlayerCell] = '@';
	}

	const FString LightLabel = bPuzzleSolved ? TEXT("CLEAR") : (bRed ? TEXT("RED") : TEXT("GREEN"));
	const FString MotionLabel = bPuzzleSolved ? TEXT("STOPPED") : (bNight2RedLightIsMoving ? TEXT("MOVING") : TEXT("STOPPED"));
	const FString Render = FString::Printf(
	TEXT("Track : |%s|"),
	*Track);
	Night2RedLightRenderText->SetText(FText::FromString(Render));

	if (Night2RedLightStatusText)
	{
		if (bPuzzleSolved)
		{
			Night2RedLightStatusText->SetText(FText::FromString(TEXT("Red light / green light cleared. Binary string unlocked.")));
			Night2RedLightStatusText->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
		}
		else
		{
			Night2RedLightStatusText->SetText(FText::FromString(FString::Printf(TEXT("Press Space to start or stop moving. Reach G without moving on RED.  Strikes: %d"), Night2RedLightStrikes)));
			Night2RedLightStatusText->SetColorAndOpacity(bRed ? FLinearColor(0.8f, 0.15f, 0.15f, 1.f) : FLinearColor(0.15f, 0.55f, 0.15f, 1.f));
		}
	}
}

void UComputerWidget::TickNight2RedLight(float InDeltaTime)
{
	EnsureNight2RedLightStateInitialized();

	const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const bool bCanPlay = (!bPuzzleSolved && static_cast<int32>(CurrentFile) == CurrentProgress);
	if (!bCanPlay)
	{
		RefreshNight2RedLightText();
		return;
	}

	Night2RedLightElapsed += InDeltaTime;
	Night2RedLightPhaseElapsed += InDeltaTime;
	while (Night2RedLightPhaseElapsed >= Night2RedLightPhaseDuration)
	{
		Night2RedLightPhaseElapsed -= Night2RedLightPhaseDuration;
		bNight2RedLightPhaseIsRed = !bNight2RedLightPhaseIsRed;
		Night2RedLightPhaseDuration = bNight2RedLightPhaseIsRed
			? FMath::RandRange(Night2RedLightRedPhaseMinSeconds, Night2RedLightRedPhaseMaxSeconds)
			: RandomNight2RedLightGreenPhaseDurationSeconds();
	}

	if (bNight2RedLightIsMoving && IsNight2RedLightCurrentlyRed())
	{
		++Night2RedLightStrikes;
		Night2RedLightProgress = 0.0f;
		bNight2RedLightIsMoving = false;
		if (FeedbackText)
		{
			FeedbackText->SetText(FText::FromString(TEXT("You moved on red. Back to the start.")));
			FeedbackText->SetColorAndOpacity(FLinearColor(1.0f, 0.4f, 0.4f, 1.f));
		}
		CacheCurrentEditorInputsToSubsystem();
		RefreshNight2RedLightText();
		return;
	}

	if (bNight2RedLightIsMoving)
	{
		Night2RedLightProgress = FMath::Clamp(Night2RedLightProgress + (Night2RedLightMoveSpeed * InDeltaTime), 0.0f, Night2RedLightGoalProgress);
		if (Night2RedLightProgress >= (Night2RedLightGoalProgress - KINDA_SMALL_NUMBER))
		{
			CompleteNight2RedLight();
			return;
		}
	}

	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2RedLightText();
}


void UComputerWidget::EnsureNight2WordleStateInitialized()
{
	if (bNight2WordleInitialized)
	{
		return;
	}

	bNight2WordleInitialized = true;
	Night2WordleGuesses.Reset();
	Night2WordleCurrentWordIndex = INDEX_NONE;
	Night2WordlePreviousWordIndex = INDEX_NONE;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UComputerProgressSubsystem* Sub = GI->GetSubsystem<UComputerProgressSubsystem>())
		{
			if (const FComputerFileRuntimeState* State = Sub->FileRuntimeStates.Find(EComputerFile::SlideCpp))
			{
				if (State->AnswerTexts.Num() > 0)
				{
					DeserializeNight2WordleState(State->AnswerTexts[0]);
				}
			}
		}
	}

	if (Night2WordleCurrentWordIndex == INDEX_NONE || Night2WordleCurrentWordIndex < 0 || Night2WordleCurrentWordIndex >= Night2WordleWordCount)
	{
		StartNewNight2WordleRound(true);
	}
}

void UComputerWidget::StartNewNight2WordleRound(bool bChooseDifferentWord)
{
	if (bChooseDifferentWord)
	{
		if (Night2WordleCurrentWordIndex != INDEX_NONE)
		{
			Night2WordlePreviousWordIndex = Night2WordleCurrentWordIndex;
		}
		Night2WordleCurrentWordIndex = ChooseNight2WordleIndexDifferentFrom(Night2WordlePreviousWordIndex);
	}
	else if (Night2WordleCurrentWordIndex == INDEX_NONE)
	{
		Night2WordleCurrentWordIndex = FMath::RandRange(0, Night2WordleWordCount - 1);
	}

	Night2WordleGuesses.Reset();
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2WordleBoard();
}

FString UComputerWidget::SerializeNight2WordleState() const
{
	FString GuessBlob;
	for (int32 Index = 0; Index < Night2WordleGuesses.Num(); ++Index)
	{
		if (Index > 0)
		{
			GuessBlob += TEXT(",");
		}
		GuessBlob += Night2WordleGuesses[Index];
	}

	return FString::Printf(TEXT("%d|%d|%s"), Night2WordleCurrentWordIndex, Night2WordlePreviousWordIndex, *GuessBlob);
}

void UComputerWidget::DeserializeNight2WordleState(const FString& InText)
{
	TArray<FString> Parts;
	InText.ParseIntoArray(Parts, TEXT("|"), false);
	if (Parts.Num() < 3)
	{
		return;
	}

	Night2WordleCurrentWordIndex = FCString::Atoi(*Parts[0]);
	Night2WordlePreviousWordIndex = FCString::Atoi(*Parts[1]);
	Night2WordleGuesses.Reset();
	if (!Parts[2].IsEmpty())
	{
		Parts[2].ParseIntoArray(Night2WordleGuesses, TEXT(","), true);
	}

	Night2WordleGuesses.RemoveAll([](const FString& Guess)
	{
		return Guess.IsEmpty() || Guess.Len() > Night2WordleMaxWordLength;
	});

	if (Night2WordleCurrentWordIndex < 0 || Night2WordleCurrentWordIndex >= Night2WordleWordCount)
	{
		Night2WordleCurrentWordIndex = INDEX_NONE;
	}
	if (Night2WordlePreviousWordIndex < -1 || Night2WordlePreviousWordIndex >= Night2WordleWordCount)
	{
		Night2WordlePreviousWordIndex = INDEX_NONE;
	}
}

TArray<int32> UComputerWidget::EvaluateNight2WordleGuess(const FString& GuessText) const
{
	TArray<int32> Result;
	if (Night2WordleCurrentWordIndex < 0 || Night2WordleCurrentWordIndex >= Night2WordleWordCount)
	{
		return Result;
	}

	const FString Target = FString(Night2WordleWords[Night2WordleCurrentWordIndex]).ToLower();
	Result.Init(0, Target.Len());
	TArray<int32> RemainingCounts;
	RemainingCounts.Init(0, 26);

	for (int32 Index = 0; Index < Target.Len(); ++Index)
	{
		const TCHAR TargetCh = Target[Index];
		if (Index < GuessText.Len() && GuessText[Index] == TargetCh)
		{
			Result[Index] = 2;
		}
		else if (TargetCh >= 'a' && TargetCh <= 'z')
		{
			RemainingCounts[TargetCh - 'a']++;
		}
	}

	for (int32 Index = 0; Index < Target.Len() && Index < GuessText.Len(); ++Index)
	{
		if (Result[Index] == 2)
		{
			continue;
		}

		const TCHAR GuessCh = GuessText[Index];
		if (GuessCh >= 'a' && GuessCh <= 'z')
		{
			int32& Count = RemainingCounts[GuessCh - 'a'];
			if (Count > 0)
			{
				Result[Index] = 1;
				--Count;
			}
		}
	}

	return Result;
}

void UComputerWidget::RefreshNight2WordleBoard()
{
	if (!Night2WordleStatusText)
	{
		return;
	}

	EnsureNight2WordleStateInitialized();
	const bool bCompleted = (static_cast<int32>(CurrentFile) < CurrentProgress);
	const FString Target = (Night2WordleCurrentWordIndex >= 0 && Night2WordleCurrentWordIndex < Night2WordleWordCount)
		? FString(Night2WordleWords[Night2WordleCurrentWordIndex]).ToLower()
		: FString();
	const int32 WordLength = Target.IsEmpty() ? 5 : Target.Len();

	if (Night2WordleStatusText)
	{
		if (bCompleted)
		{
			Night2WordleStatusText->SetText(FText::FromString(FString::Printf(TEXT("Pattern recovered: %s. Binary string unlocked."), *Target.ToUpper())));
			Night2WordleStatusText->SetColorAndOpacity(FLinearColor(0.55f, 0.12f, 0.16f, 1.f));
		}
		else
		{
			Night2WordleStatusText->SetText(FText::FromString(FString::Printf(TEXT("Recover the hidden %d-letter kill-word in 6 tries. Attempt %d / 6."), WordLength, Night2WordleGuesses.Num() + 1)));
			Night2WordleStatusText->SetColorAndOpacity(FLinearColor(0.07f, 0.10f, 0.15f, 1.f));
		}
	}

	for (int32 Row = 0; Row < Night2WordleMaxAttempts; ++Row)
	{
		FString Guess = Night2WordleGuesses.IsValidIndex(Row) ? Night2WordleGuesses[Row].ToUpper() : FString();
		TArray<int32> Eval = Night2WordleGuesses.IsValidIndex(Row) ? EvaluateNight2WordleGuess(Night2WordleGuesses[Row]) : TArray<int32>();
		for (int32 Col = 0; Col < Night2WordleMaxWordLength; ++Col)
		{
			const int32 TileIndex = (Row * Night2WordleMaxWordLength) + Col;
			if (!Night2WordleTileBorders.IsValidIndex(TileIndex) || !Night2WordleTileTexts.IsValidIndex(TileIndex))
			{
				continue;
			}

			UBorder* TileBorder = Night2WordleTileBorders[TileIndex];
			UTextBlock* TileText = Night2WordleTileTexts[TileIndex];
			if (!TileBorder || !TileText)
			{
				continue;
			}

			if (Col >= WordLength)
			{
				TileBorder->SetVisibility(ESlateVisibility::Hidden);
				TileText->SetText(FText::GetEmpty());
				continue;
			}

			TileBorder->SetVisibility(ESlateVisibility::Visible);
			TileText->SetText(FText::FromString((Col < Guess.Len()) ? Guess.Mid(Col, 1) : TEXT("")));

			FLinearColor TileColor(0.09f, 0.11f, 0.16f, 1.f);
			FLinearColor LetterColor(0.78f, 0.89f, 0.96f, 1.f);
			if (Eval.IsValidIndex(Col))
			{
				switch (Eval[Col])
				{
				case 2:
					TileColor = FLinearColor(0.50f, 0.10f, 0.14f, 1.f);
					LetterColor = FLinearColor(1.0f, 0.90f, 0.90f, 1.f);
					break;
				case 1:
					TileColor = FLinearColor(0.63f, 0.47f, 0.31f, 1.f);
					LetterColor = FLinearColor(0.99f, 0.95f, 0.88f, 1.f);
					break;
				default:
					TileColor = FLinearColor(0.17f, 0.20f, 0.24f, 1.f);
					LetterColor = FLinearColor(0.70f, 0.76f, 0.82f, 1.f);
					break;
				}
			}
			else if (Col < Guess.Len())
			{
				TileColor = FLinearColor(0.15f, 0.18f, 0.24f, 1.f);
			}
			TileBorder->SetBrushColor(TileColor);
			TileText->SetColorAndOpacity(LetterColor);
		}
	}

	if (Night2WordleGuessInput)
	{
		Night2WordleGuessInput->SetIsEnabled(!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress);
		Night2WordleGuessInput->SetHintText(FText::FromString(FString::Printf(TEXT("Enter a %d-letter guess and press Enter"), WordLength)));
	}
	if (Night2WordleBypassInput)
	{
		Night2WordleBypassInput->SetIsEnabled(!bCompleted && static_cast<int32>(CurrentFile) == CurrentProgress);
	}
}

void UComputerWidget::CompleteNight2Wordle()
{
	if (CurrentFile != EComputerFile::SlideCpp || static_cast<int32>(CurrentFile) != CurrentProgress)
	{
		return;
	}

	EnsureBinaryCodeForFile(EComputerFile::SlideCpp);
	OnPuzzleCompleted.Broadcast(EComputerFile::SlideCpp);

	if (CurrentProgress <= MaxPuzzleCount)
	{
		CurrentProgress++;
		if (CurrentProgress == AllPuzzlesCompleteProgressValue)
		{
			OnAllPuzzlesCompleted.Broadcast();
		}
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Pattern solved. Binary string unlocked.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.90f, 0.18f, 0.22f, 1.f));
	}

	SaveProgress();
	CacheCurrentEditorInputsToSubsystem();
	PopulateHomeButtons();
	UpdateSubmitButtonVisibility();
	RefreshNight2WordleBoard();
}

void UComputerWidget::SubmitNight2WordleGuess(const FString& GuessText)
{
	EnsureNight2WordleStateInitialized();
	const bool bPuzzleSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
	if (bPuzzleSolved || static_cast<int32>(CurrentFile) != CurrentProgress || Night2WordleCurrentWordIndex < 0 || Night2WordleCurrentWordIndex >= Night2WordleWordCount)
	{
		return;
	}

	FString Guess = GuessText.TrimStartAndEnd().ToLower();
	Guess.ReplaceInline(TEXT(" "), TEXT(""));
	Guess.ReplaceInline(TEXT("\t"), TEXT(""));
	Guess.ReplaceInline(TEXT("\n"), TEXT(""));
	Guess.ReplaceInline(TEXT("\r"), TEXT(""));

	const FString Target = FString(Night2WordleWords[Night2WordleCurrentWordIndex]).ToLower();
	if (Guess.Len() != Target.Len())
	{
		if (FeedbackText)
		{
			FeedbackText->SetText(FText::FromString(FString::Printf(TEXT("Guess must be %d letters."), Target.Len())));
			FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
		}
		return;
	}

	for (TCHAR Ch : Guess)
	{
		if (!FChar::IsAlpha(Ch))
		{
			if (FeedbackText)
			{
				FeedbackText->SetText(FText::FromString(TEXT("Guesses must use letters only.")));
				FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
			}
			return;
		}
	}

	Night2WordleGuesses.Add(Guess);
	RefreshNight2WordleBoard();

	if (Guess.Equals(Target, ESearchCase::IgnoreCase))
	{
		CompleteNight2Wordle();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (FeedbackText)
	{
		FeedbackText->SetText(FText::FromString(TEXT("Pattern mismatch.")));
		FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.45f, 0.20f, 1.f));
	}

	if (Night2WordleGuesses.Num() >= Night2WordleMaxAttempts)
	{
		const FString FailedWord = Target.ToUpper();
		StartNewNight2WordleRound(true);
		if (FeedbackText)
		{
			FeedbackText->SetText(FText::FromString(FString::Printf(TEXT("Out of attempts. The word was %s. New pattern loaded."), *FailedWord)));
			FeedbackText->SetColorAndOpacity(FLinearColor(0.95f, 0.45f, 0.20f, 1.f));
		}
		OnAnswerValidated.Broadcast(false);
	}
	else
	{
		CacheCurrentEditorInputsToSubsystem();
		RefreshNight2WordleBoard();
	}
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

	float RemapIntervalSeconds = 5.f;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			switch (Flow->GetActiveDifficulty())
			{
			case EGameDifficulty::Easy:
				RemapIntervalSeconds = 10.f;
				break;

			case EGameDifficulty::Normal:
				RemapIntervalSeconds = 7.5f;
				break;

			case EGameDifficulty::Hard:
			default:
				RemapIntervalSeconds = 5.f;
				break;
			}
		}
	}

	MazeGame.Reset(RemapIntervalSeconds);
	UpdateMazeRender();
	UpdateResponsiveLayout(true);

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

	if (NotepadSizeBox && !bIsTutorialMode)
	{
		NotepadSizeBox->SetVisibility(ESlateVisibility::Visible);
	}

	UpdateResponsiveLayout(true);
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

void UComputerWidget::OnNight2MusicMemoryReplayClicked()
{
	StartNight2MusicMemoryPlayback();
}

void UComputerWidget::OnNight2MusicMemoryClearClicked()
{
	Night2MusicMemoryPlayerInput.Reset();
	ClearNight2MusicMemoryHighlight();
	CacheCurrentEditorInputsToSubsystem();
	RefreshNight2MusicMemoryText();
}

void UComputerWidget::OnNight2MusicMemoryBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter || !IsNight2MusicMemoryFile(CurrentFile))
	{
		return;
	}

	const FString Value = Text.ToString().TrimStartAndEnd();
	if (Night2MusicMemoryBypassInput)
	{
		Night2MusicMemoryBypassInput->SetText(FText::GetEmpty());
	}

	if (static_cast<int32>(CurrentFile) == CurrentProgress && Value.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		ShowFeedback(true, TArray<bool>());
		OnAnswerValidated.Broadcast(true);
		CacheCurrentEditorInputsToSubsystem();
		RefreshNight2MusicMemoryText();
	}
}

void UComputerWidget::OnNight2TrapHallwayBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter || !IsNight2TrapHallwayFile(CurrentFile))
	{
		return;
	}

	const FString Value = Text.ToString().TrimStartAndEnd();
	if (Night2TrapHallwayBypassInput)
	{
		Night2TrapHallwayBypassInput->SetText(FText::GetEmpty());
	}

	if (static_cast<int32>(CurrentFile) == CurrentProgress && Value.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		CompleteNight2TrapHallway();
		OnAnswerValidated.Broadcast(true);
	}
}

void UComputerWidget::OnNight2RedLightBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter || !IsNight2RedLightFile(CurrentFile))
	{
		return;
	}

	const FString Value = Text.ToString().TrimStartAndEnd();
	if (Night2RedLightBypassInput)
	{
		Night2RedLightBypassInput->SetText(FText::GetEmpty());
	}

	if (static_cast<int32>(CurrentFile) == CurrentProgress && Value.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		CompleteNight2RedLight();
		OnAnswerValidated.Broadcast(true);
	}
}

void UComputerWidget::OnNight2WordleGuessCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter || !IsNight2WordleFile(CurrentFile))
	{
		return;
	}

	const FString GuessValue = Text.ToString();
	if (Night2WordleGuessInput)
	{
		Night2WordleGuessInput->SetText(FText::GetEmpty());
	}

	SubmitNight2WordleGuess(GuessValue);
}

void UComputerWidget::OnNight2WordleBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter || !IsNight2WordleFile(CurrentFile))
	{
		return;
	}

	const FString Value = Text.ToString().TrimStartAndEnd();
	if (Night2WordleBypassInput)
	{
		Night2WordleBypassInput->SetText(FText::GetEmpty());
	}

	if (static_cast<int32>(CurrentFile) == CurrentProgress && Value.Equals(TEXT("BYPASS"), ESearchCase::IgnoreCase))
	{
		CompleteNight2Wordle();
		OnAnswerValidated.Broadcast(true);
	}
}

void UComputerWidget::OnNight2MusicMemoryButton0() { HandleNight2MusicMemoryButtonPressed(0); }
void UComputerWidget::OnNight2MusicMemoryButton1() { HandleNight2MusicMemoryButtonPressed(1); }
void UComputerWidget::OnNight2MusicMemoryButton2() { HandleNight2MusicMemoryButtonPressed(2); }
void UComputerWidget::OnNight2MusicMemoryButton3() { HandleNight2MusicMemoryButtonPressed(3); }
void UComputerWidget::OnNight2MusicMemoryButton4() { HandleNight2MusicMemoryButtonPressed(4); }
void UComputerWidget::OnNight2MusicMemoryButton5() { HandleNight2MusicMemoryButtonPressed(5); }
void UComputerWidget::OnNight2MusicMemoryButton6() { HandleNight2MusicMemoryButtonPressed(6); }
void UComputerWidget::OnNight2MusicMemoryButton7() { HandleNight2MusicMemoryButtonPressed(7); }
void UComputerWidget::OnNight2MusicMemoryButton8() { HandleNight2MusicMemoryButtonPressed(8); }

void UComputerWidget::OnBypassClicked()
{
	BypassCurrentPuzzle();
}

void UComputerWidget::OnNightObjectiveBypassClicked()
{
	int32 ActiveNightNumber = 1;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			ActiveNightNumber = FMath::Max(1, Flow->GetActiveNightNumber());
		}
	}

	if (ActiveNightNumber == 3)
	{
		if (GrantNight3RiceBowlReward())
		{
			UpdateNightObjectiveFeedback(TEXT("Bypass accepted. The bowl of rice is now in your inventory."), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
			ShowNightObjectiveCompletionBanner(TEXT("BOWL OF RICE ACQUIRED"));
		}
		return;
	}

	UpdateNightObjectiveFeedback(FString::Printf(TEXT("Bypass accepted. Night %d completed!"), ActiveNightNumber), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
	ShowNightObjectiveCompletionBanner(FString::Printf(TEXT("NIGHT %d COMPLETE"), ActiveNightNumber));
	CompleteNightFromComputerObjective();
}

bool UComputerWidget::CanBypassCurrentPuzzle() const
{
	return CurrentFile != EComputerFile::None
		&& CurrentProgress <= MaxPuzzleCount
		&& static_cast<int32>(CurrentFile) == CurrentProgress;
}

void UComputerWidget::BypassCurrentPuzzle()
{
	if (!CanBypassCurrentPuzzle())
	{
		return;
	}

	if (CurrentFile == EComputerFile::SumCpp && IsNight2MusicMemoryFile(CurrentFile))
	{
		ShowFeedback(true, TArray<bool>());
		OnAnswerValidated.Broadcast(true);
		CacheCurrentEditorInputsToSubsystem();
		RefreshNight2MusicMemoryText();
		return;
	}

	if (CurrentFile == EComputerFile::SumCpp && IsNight3CircuitFile(CurrentFile))
	{
		CompleteNight3Circuit();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::FibCpp && IsNight3CubeFile(CurrentFile))
	{
		CompleteNight3Cube();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::SeventeenC && IsNight3FroggerFile(CurrentFile))
	{
		CompleteNight3Frogger();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::PrimeCpp && IsNight3AsteroidsFile(CurrentFile))
	{
		CompleteNight3Asteroids();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::SeventeenC && IsNight2TrapHallwayFile(CurrentFile))
	{
		CompleteNight2TrapHallway();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::PrimeCpp && IsNight2RedLightFile(CurrentFile))
	{
		CompleteNight2RedLight();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::SlideCpp && IsNight2WordleFile(CurrentFile))
	{
		CompleteNight2Wordle();
		OnAnswerValidated.Broadcast(true);
		return;
	}

	if (CurrentFile == EComputerFile::SlideCpp && IsNight3FinalRiddleFile(CurrentFile))
	{
		TArray<bool> BoxResults;
		BoxResults.Init(true, AnswerBoxes.Num());
		ShowFeedback(true, BoxResults);
		OnAnswerValidated.Broadcast(true);
		UpdateSubmitButtonVisibility();
		return;
	}

	if (CurrentFile == EComputerFile::SlideCpp)
	{
		SlidingTileOrder.SetNum(9);
		for (int32 i = 0; i < 9; ++i)
		{
			SlidingTileOrder[i] = i;
		}

		SlidingEmptyIndex = 7;
		for (int32 i = 0; i < SlidingTileOrder.Num(); ++i)
		{
			if (SlidingTileOrder[i] >= 7)
			{
				SlidingEmptyIndex = i;
				break;
			}
		}

		SlidingTileLastChoiceDir.Empty();
		CacheSlidingStateToSubsystem();
		UpdateSlidingPuzzleVisuals(true);
		ShowFeedback(true, TArray<bool>());
		LoadFile(EComputerFile::SlideCpp);
		SetLastScreenEditorInSubsystem(EComputerFile::SlideCpp);
		OnAnswerValidated.Broadcast(true);
		return;
	}

	TArray<bool> BoxResults;
	BoxResults.Init(true, AnswerBoxes.Num());
	ShowFeedback(true, BoxResults);
	OnAnswerValidated.Broadcast(true);
	UpdateSubmitButtonVisibility();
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
	
    if (CurrentFile == EComputerFile::SumCpp && IsNight2MusicMemoryFile(CurrentFile))
    {
        EvaluateNight2MusicMemoryInput();
        const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
        OnAnswerValidated.Broadcast(bSolved);
        return bSolved;
    }
    else if (CurrentFile == EComputerFile::SumCpp && IsNight3CircuitFile(CurrentFile))
    {
        const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
        OnAnswerValidated.Broadcast(bSolved);
        return bSolved;
    }
    else if (CurrentFile == EComputerFile::FibCpp && IsNight3CubeFile(CurrentFile))
    {
        const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
        OnAnswerValidated.Broadcast(bSolved);
        return bSolved;
    }
    else if (CurrentFile == EComputerFile::SumCpp && bIsTutorialMode)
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
        if (IsNight2RiddleFile(CurrentFile))
        {
            if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
            {
                FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd().ToLower();
                FString NormalizedAnswer;
                NormalizedAnswer.Reserve(UserAnswer.Len());
                for (TCHAR Ch : UserAnswer)
                {
                    if (FChar::IsAlnum(Ch))
                    {
                        NormalizedAnswer.AppendChar(Ch);
                    }
                }

                const bool bCorrect = (NormalizedAnswer == TEXT("coffin") || NormalizedAnswer == TEXT("acoffin"));
                BoxResults.Add(bCorrect);
                bAllCorrect = bCorrect;
            }
        }
        else if (AnswerBoxes.Num() >= 2 && AnswerBoxes[0] && AnswerBoxes[1])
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
        if (IsNight2TrapHallwayFile(CurrentFile) || IsNight3FroggerFile(CurrentFile))
        {
            const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
            OnAnswerValidated.Broadcast(bSolved);
            return bSolved;
        }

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
        if (IsNight2RedLightFile(CurrentFile) || IsNight3AsteroidsFile(CurrentFile))
        {
            const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
            OnAnswerValidated.Broadcast(bSolved);
            return bSolved;
        }

        if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT(""));

            bool bCorrect = UserAnswer.Equals(TEXT("n"), ESearchCase::IgnoreCase);
            BoxResults.Add(bCorrect);
            bAllCorrect = bCorrect;
        }
    }
    else if (CurrentFile == EComputerFile::SlideCpp)
    {
        if (IsNight2WordleFile(CurrentFile))
        {
            const bool bSolved = (static_cast<int32>(CurrentFile) < CurrentProgress);
            OnAnswerValidated.Broadcast(bSolved);
            return bSolved;
        }

        if (IsNight3FinalRiddleFile(CurrentFile) && AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd().ToLower();
            FString NormalizedAnswer;
            NormalizedAnswer.Reserve(UserAnswer.Len());
            for (TCHAR Ch : UserAnswer)
            {
                if (FChar::IsAlnum(Ch))
                {
                    NormalizedAnswer.AppendChar(Ch);
                }
            }

            const bool bCorrect = (NormalizedAnswer == TEXT("rice") || NormalizedAnswer == TEXT("yourrice") || NormalizedAnswer == TEXT("washyourrice"));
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
#if WITH_DEV_AUTOMATION_TESTS
			if (bTestSkipWorldDependentRewards)
			{
				OnPuzzleCompleted.Broadcast(CurrentFile);
				if (CurrentProgress <= MaxPuzzleCount)
				{
					CurrentProgress++;
					if (CurrentProgress == AllPuzzlesCompleteProgressValue)
					{
						OnAllPuzzlesCompleted.Broadcast();
					}
				}
				UpdateSubmitButtonVisibility();
				return;
			}
#endif
			// show 4 bit string
			EnsureBinaryCodeForFile(CurrentFile);

			// One-time reward for completing sum.cpp depends on whether we're in the tutorial.
			if (CurrentFile == EComputerFile::SumCpp && !IsNight2MusicMemoryFile(CurrentFile))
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
						//Bryce->ShowGameNotification(FText::FromString(TEXT("Check your inventory")));
						ShowTutorialOverlay(TEXT("Check your Inventory"));
					}
				}
			}
			else if (CurrentFile == EComputerFile::SumCpp && IsNight2MusicMemoryFile(CurrentFile))
			{
				ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn());
				if (!Bryce)
				{
					FeedbackText->SetText(FText::FromString(TEXT("Reward failed: no player pawn")));
					FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
					return; // don't advance progress
				}

				if (!bNight2WoodenBoardsRewardGranted)
				{
					const bool bAdded = Bryce->GiveItemById(Bryce->GetWoodenBoardsItemId(), 1, Bryce->GetWoodenBoardsDisplayName());
					if (!bAdded)
					{
						FeedbackText->SetText(FText::FromString(TEXT("Inventory full: can't claim Wooden Boards.")));
						FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f));
						return; // don't advance progress
					}

					bNight2WoodenBoardsRewardGranted = true;
					
					ShowTutorialOverlay(TEXT("Check your Inventory"));
					Bryce->ShowGameNotification(FText::FromString(TEXT("Check your Inventory")));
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
	const bool bIsAllDone = (CurrentProgress >= AllPuzzlesCompleteProgressValue);
	const bool bCanBypass = (!bIsAllDone && CanBypassCurrentPuzzle());

	if (CheckAnswerButton)
	{
		// Only show submit when this file is the current puzzle to solve (not yet completed).
		// Sliding puzzle is interactive and auto-completes when solved.
		const bool bShowSubmit = (!bIsAllDone && CurrentFile != EComputerFile::None && !bMazeModeActive
			&& (CurrentFile != EComputerFile::SlideCpp || IsNight3FinalRiddleFile(CurrentFile))
			&& !IsNight2MusicMemoryFile(CurrentFile) && !IsNight2TrapHallwayFile(CurrentFile) && !IsNight2RedLightFile(CurrentFile)
			&& !IsNight3CircuitFile(CurrentFile) && !IsNight3CubeFile(CurrentFile) && !IsNight3FroggerFile(CurrentFile) && !IsNight3AsteroidsFile(CurrentFile)
			&& static_cast<int32>(CurrentFile) == CurrentProgress);
		CheckAnswerButton->SetVisibility(bShowSubmit ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (BypassButton)
	{
		BypassButton->SetVisibility(bCanBypass ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		BypassButton->SetIsEnabled(bCanBypass);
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
			Sub->bNight2WoodenBoardsRewardGranted = bNight2WoodenBoardsRewardGranted;
			Sub->bNight3RiceBowlRewardGranted = bNight3RiceBowlRewardGranted;
		}
	}
}

void UComputerWidget::CacheCurrentEditorInputsToSubsystem()
{
	if (!GetGameInstance()) return;
	UComputerProgressSubsystem* Sub = GetGameInstance()->GetSubsystem<UComputerProgressSubsystem>();
	if (!Sub) return;
	if (CurrentFile != EComputerFile::None)
	{
		FComputerFileRuntimeState& State = Sub->FileRuntimeStates.FindOrAdd(CurrentFile);
		State.AnswerTexts.Empty();

		if (IsNight2MusicMemoryFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(2);
			State.AnswerTexts[0] = SerializeMusicMemoryIndices(Night2MusicMemorySequence);
			State.AnswerTexts[1] = SerializeMusicMemoryIndices(Night2MusicMemoryPlayerInput);
		}
		else if (IsNight3CircuitFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight3CircuitState();
		}
		else if (IsNight3CubeFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight3CubeState();
		}
		else if (IsNight3FroggerFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight3FroggerState();
		}
		else if (IsNight3AsteroidsFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight3AsteroidsState();
		}
		else if (IsNight2TrapHallwayFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight2TrapHallwayState();
		}
		else if (IsNight2RedLightFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight2RedLightState();
		}
		else if (IsNight2WordleFile(CurrentFile))
		{
			State.AnswerTexts.SetNum(1);
			State.AnswerTexts[0] = SerializeNight2WordleState();
		}
		else if (AnswerBoxes.Num() > 0)
		{
			for (UEditableTextBox* Box : AnswerBoxes)
			{
				State.AnswerTexts.Add(Box ? Box->GetText().ToString() : FString());
			}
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

	if (IsNight2MusicMemoryFile(FileToShow))
	{
		EnsureNight2MusicMemoryStateInitialized();
		RefreshNight2MusicMemoryText();
		return;
	}

	if (IsNight3CircuitFile(FileToShow))
	{
		EnsureNight3CircuitStateInitialized();
		RefreshNight3CircuitBoard();
		return;
	}

	if (IsNight3CubeFile(FileToShow))
	{
		EnsureNight3CubeStateInitialized();
		RefreshNight3CubeBoard();
		return;
	}

	if (IsNight3FroggerFile(FileToShow))
	{
		EnsureNight3FroggerStateInitialized();
		RefreshNight3FroggerText();
		return;
	}

	if (IsNight3AsteroidsFile(FileToShow))
	{
		EnsureNight3AsteroidsStateInitialized();
		RefreshNight3AsteroidsBoard();
		return;
	}

	if (IsNight2TrapHallwayFile(FileToShow))
	{
		EnsureNight2TrapHallwayStateInitialized();
		RefreshNight2TrapHallwayText();
		return;
	}

	if (IsNight2RedLightFile(FileToShow))
	{
		EnsureNight2RedLightStateInitialized();
		RefreshNight2RedLightText();
		return;
	}

	if (IsNight2WordleFile(FileToShow))
	{
		EnsureNight2WordleStateInitialized();
		RefreshNight2WordleBoard();
		return;
	}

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
	if (NightObjectiveBypassButton)
	{
		NightObjectiveBypassButton->SetIsEnabled(false);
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
	if (NightObjectiveBypassButton)
	{
		NightObjectiveBypassButton->SetIsEnabled(true);
	}
}

void UComputerWidget::RefreshNightObjectiveUIState()
{
	if (!NightObjectivePrompt)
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

	if (ActiveNightNumber == 3)
	{
		NightObjectivePrompt->SetText(FText::FromString(TEXT("Enter the binary string from the puzzles to claim the bowl of rice.")));
		if (bNight3RiceBowlRewardGranted)
		{
			UpdateNightObjectiveFeedback(TEXT("Bowl of Rice acquired. Take it to the door."), FLinearColor(0.2f, 1.f, 0.3f, 1.f));
			ShowNightObjectiveCompletionBanner(TEXT("BOWL OF RICE ACQUIRED"));
		}
		else
		{
			HideNightObjectiveCompletionBanner();
		}
	}
	else
	{
		NightObjectivePrompt->SetText(FText::FromString(TEXT("Enter the binary string from the puzzles to complete the night.")));
		if (!bIsTutorialMode)
		{
			HideNightObjectiveCompletionBanner();
		}
	}
}

bool UComputerWidget::GrantNight3RiceBowlReward()
{
	if (bNight3RiceBowlRewardGranted)
	{
		RefreshNightObjectiveUIState();
		return true;
	}

	ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwningPlayerPawn());
	if (!Bryce)
	{
		UpdateNightObjectiveFeedback(TEXT("Reward failed: no player pawn."), FLinearColor(1.f, 0.3f, 0.3f, 1.f));
		HideNightObjectiveCompletionBanner();
		return false;
	}

	const bool bAdded = Bryce->GiveItemById(Bryce->GetBowlOfRiceItemId(), 1, Bryce->GetBowlOfRiceDisplayName());
	if (!bAdded)
	{
		UpdateNightObjectiveFeedback(TEXT("Inventory full: can't claim Bowl of Rice."), FLinearColor(1.f, 0.3f, 0.3f, 1.f));
		HideNightObjectiveCompletionBanner();
		return false;
	}

	bNight3RiceBowlRewardGranted = true;
	SaveProgress();
	PersistRuntimeState();
	ShowTutorialOverlay(TEXT("Check your Inventory"));
	Bryce->ShowGameNotification(FText::FromString(TEXT("Check your Inventory")));

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
		{
			Flow->SaveRuntimeProgressCheckpoint(Bryce);
		}
	}

	RefreshNightObjectiveUIState();
	return true;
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
