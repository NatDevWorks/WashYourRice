#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include "poc/Screens/TitleWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleGameModeWidgetAppearsTest,
	"POC.UI.Title.GameMode.WidgetAppears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleGameModeWidgetAppearsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World)
		{
			return true;
		}

		TestTrue(TEXT("Title map is active"), PocAutomationTest::GetCurrentMapName(World).Contains(TEXT("TitleScreen")));
		TestNotNull(TEXT("A title widget is in the viewport"), PocAutomationTest::FindFirstWidgetInViewport<UTitleWidget>(World));
		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleGameModeInputStateTest,
	"POC.UI.Title.GameMode.InputState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleGameModeInputStateTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World)
		{
			return true;
		}

		APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
		TestNotNull(TEXT("PlayerController exists"), PC);
		if (!PC)
		{
			return true;
		}

		TestTrue(TEXT("Mouse cursor is visible on the title screen"), PC->bShowMouseCursor);
		TestNotNull(TEXT("Title widget remains visible while input is UI-only"), PocAutomationTest::FindFirstWidgetInViewport<UTitleWidget>(World));
		return true;
	}));

	return true;
}

#endif
