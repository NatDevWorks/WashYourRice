#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "poc/Screens/MazeGame.h"

BEGIN_DEFINE_SPEC(
	FMazeGameUnitSpec,
	"POC.MazeGame.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	FMazeGame MazeGame;
END_DEFINE_SPEC(FMazeGameUnitSpec)

void FMazeGameUnitSpec::Define()
{
	BeforeEach([this]()
	{
		MazeGame.Reset();
	});

	It("Scales remap countdown based on the configured interval", [this]()
	{
		MazeGame.Reset(10.f);
		MazeGame.Tick(2.f);
		TestTrue(TEXT("Easy interval leaves 8 seconds after 2 seconds"), FMath::IsNearlyEqual(MazeGame.GetSecondsUntilRemap(), 8.f, KINDA_SMALL_NUMBER));

		MazeGame.Reset(7.5f);
		MazeGame.Tick(2.f);
		TestTrue(TEXT("Normal interval leaves 5.5 seconds after 2 seconds"), FMath::IsNearlyEqual(MazeGame.GetSecondsUntilRemap(), 5.5f, KINDA_SMALL_NUMBER));

		MazeGame.Reset(5.f);
		MazeGame.Tick(2.f);
		TestTrue(TEXT("Hard interval leaves 3 seconds after 2 seconds"), FMath::IsNearlyEqual(MazeGame.GetSecondsUntilRemap(), 3.f, KINDA_SMALL_NUMBER));
	});

	It("ForceComplete marks the maze as completed", [this]()
	{
		TestFalse(TEXT("Maze starts incomplete"), MazeGame.IsCompleted());
		MazeGame.ForceComplete();
		TestTrue(TEXT("ForceComplete completes the maze"), MazeGame.IsCompleted());
	});
}

#endif
