#include "MazeGame.h"

FMazeGame::FMazeGame()
{
    Reset();
}

void FMazeGame::Reset(float InRemapIntervalSeconds)
{
    RemapIntervalSeconds = FMath::Max(1.f, InRemapIntervalSeconds);

    MazeRows = {
        TEXT("###############"),
        TEXT("#S....#.......#"),
        TEXT("###.#.#.#####.#"),
        TEXT("#...#.#...#...#"),
        TEXT("#.###.###.#.###"),
        TEXT("#...#.....#...#"),
        TEXT("#.#.#########.#"),
        TEXT("#.#...........#"),
        TEXT("#.###########.#"),
        TEXT("#...........#E#"),
        TEXT("###############")
    };

    PlayerPos = FIntPoint(1, 1);
    ExitPos = FIntPoint(13, 9);

    for (int32 Y = 0; Y < MazeRows.Num(); ++Y)
    {
        const FString& Row = MazeRows[Y];
        for (int32 X = 0; X < Row.Len(); ++X)
        {
            if (Row[X] == 'S') PlayerPos = FIntPoint(X, Y);
            else if (Row[X] == 'E') ExitPos = FIntPoint(X, Y);
        }
    }

    KeyGroupMap = { EDirection::Up, EDirection::Left, EDirection::Down, EDirection::Right };
    RemapCountdown = RemapIntervalSeconds;
    bCompleted = false;
}

void FMazeGame::Tick(float DeltaSeconds)
{
    if (bCompleted) return;

    RemapCountdown -= DeltaSeconds;
    while (RemapCountdown <= 0.f)
    {
        RandomizeControls();
        RemapCountdown += RemapIntervalSeconds;
    }
}

bool FMazeGame::HandleKey(const FKey& Key)
{
    if (bCompleted) return false;

    EDirection Direction;
    if (!KeyToDirection(Key, Direction)) return false;

    Move(Direction);
    return true;
}

void FMazeGame::ForceComplete()
{
    PlayerPos = ExitPos;
    bCompleted = true;
}

void FMazeGame::RandomizeControls()
{
    TArray<EDirection> NewMap = { EDirection::Up, EDirection::Left, EDirection::Down, EDirection::Right };
    for (int32 i = NewMap.Num() - 1; i > 0; --i)
    {
        const int32 Swap = FMath::RandRange(0, i);
        NewMap.Swap(i, Swap);
    }
    KeyGroupMap = MoveTemp(NewMap);
}

bool FMazeGame::KeyToDirection(const FKey& Key, EDirection& OutDirection) const
{
    int32 Group = INDEX_NONE;
    if (Key == EKeys::W || Key == EKeys::Up) Group = 0;
    else if (Key == EKeys::A || Key == EKeys::Left) Group = 1;
    else if (Key == EKeys::S || Key == EKeys::Down) Group = 2;
    else if (Key == EKeys::D || Key == EKeys::Right) Group = 3;

    if (!KeyGroupMap.IsValidIndex(Group)) return false;
    OutDirection = KeyGroupMap[Group];
    return true;
}

void FMazeGame::Move(EDirection Direction)
{
    FIntPoint Delta(0, 0);
    switch (Direction)
    {
    case EDirection::Up: Delta = FIntPoint(0, -1); break;
    case EDirection::Right: Delta = FIntPoint(1, 0); break;
    case EDirection::Down: Delta = FIntPoint(0, 1); break;
    case EDirection::Left: Delta = FIntPoint(-1, 0); break;
    default: return;
    }

    const FIntPoint Next = PlayerPos + Delta;
    if (!MazeRows.IsValidIndex(Next.Y)) return;

    const FString& Row = MazeRows[Next.Y];
    if (Next.X < 0 || Next.X >= Row.Len()) return;
    if (Row[Next.X] == '#') return;

    PlayerPos = Next;
    if (PlayerPos == ExitPos) bCompleted = true;
}

FString FMazeGame::DirectionToString(EDirection Direction) const
{
    switch (Direction)
    {
    case EDirection::Up: return TEXT("Up");
    case EDirection::Right: return TEXT("Right");
    case EDirection::Down: return TEXT("Down");
    case EDirection::Left: return TEXT("Left");
    default: return TEXT("Unknown");
    }
}

FString FMazeGame::BuildControlsText() const
{
    return FString::Printf(
        TEXT("Controls:\nW / Up -> %s\nA / Left -> %s\nS / Down -> %s\nD / Right -> %s"),
        *DirectionToString(KeyGroupMap[0]),
        *DirectionToString(KeyGroupMap[1]),
        *DirectionToString(KeyGroupMap[2]),
        *DirectionToString(KeyGroupMap[3]));
}

FString FMazeGame::BuildGridText() const
{
    if (MazeRows.Num() == 0)
    {
        return FString();
    }

    const int32 CellWidth = 5;

    FString Out;

    for (int32 Y = 0; Y < MazeRows.Num(); ++Y)
    {
        const FString& Row = MazeRows[Y];
        FString ExpandedRow;
        ExpandedRow.Reserve(Row.Len() * CellWidth);

        for (int32 X = 0; X < Row.Len(); ++X)
        {
            const bool bIsPlayer = (X == PlayerPos.X && Y == PlayerPos.Y);
            const bool bIsExit = (X == ExitPos.X && Y == ExitPos.Y);
            const bool bIsWall = (Row[X] == '#');

            const TCHAR Base = bIsWall ? '#' : '.';
            FString Cell;
            Cell.Reserve(CellWidth);

            for (int32 i = 0; i < CellWidth; ++i)
            {
                Cell.AppendChar(Base);
            }

            const int32 Mid = CellWidth / 2;
            if (bIsPlayer) Cell[Mid] = 'P';
            else if (bIsExit) Cell[Mid] = 'E';

            ExpandedRow += Cell;
        }

        Out += ExpandedRow;
        if (Y < MazeRows.Num() - 1)
        {
            Out.AppendChar('\n');
        }

    }

    return Out;
}

FString FMazeGame::BuildRenderText() const
{
    return FString::Printf(
        TEXT("%s\n\nNext remap in: %.1f s\n\n%s"),
        *BuildControlsText(),
        GetSecondsUntilRemap(),
        *BuildGridText());
}
