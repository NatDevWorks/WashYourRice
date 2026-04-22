#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include "poc/Screens/TitleWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSplashWidgetAppearsTest,
	"POC.UI.Splash.Appears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FSplashWidgetAppearsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::SplashMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.40f));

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

		TestTrue(TEXT("Splash map is active"), PocAutomationTest::GetCurrentMapName(World).Contains(TEXT("SplashScreen")));
		TestFalse(TEXT("Cursor is hidden on the splash screen"), PC->bShowMouseCursor);
		TestTrue(TEXT("A splash widget is in the viewport"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UUserWidget::StaticClass()) > 0);
		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSplashTransitionsToTitleTest,
	"POC.UI.Splash.TransitionsToTitle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FSplashTransitionsToTitleTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::SplashMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(4.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists after splash transition"), World);
		if (!World)
		{
			return true;
		}

		TestTrue(TEXT("Splash transitions to the title map"), PocAutomationTest::GetCurrentMapName(World).Contains(TEXT("TitleScreen")));
		TestNotNull(TEXT("Title widget is visible after the splash finishes"), PocAutomationTest::FindFirstWidgetInViewport<UTitleWidget>(World));
		return true;
	}));

	return true;
}

#endif
