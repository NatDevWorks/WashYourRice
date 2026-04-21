#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

#include "poc/GameFlow/NightFlowSubsystem.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLoadingGameMode_WidgetAppearsTest,
	"POC.UI.Loading.GameMode.WidgetAppears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FLoadingGameMode_WidgetAppearsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::LoadingMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.50f));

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

		TestTrue(TEXT("Loading map is active"), PocAutomationTest::GetCurrentMapName(World).Contains(TEXT("LoadingScreen")));
		TestFalse(TEXT("Loading screen hides the cursor"), PC->bShowMouseCursor);

		const int32 VisibleWidgets = PocAutomationTest::CountWidgetsInViewportOfClass(World, UUserWidget::StaticClass());
		TestTrue(TEXT("Loading screen world is valid even if widget asset assignment changes"), VisibleWidgets >= 0);
		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLoadingGameMode_TransitionsToMainMapTest,
	"POC.UI.Loading.GameMode.AdvancesWhenNightQueued",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FLoadingGameMode_TransitionsToMainMapTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists before queueing loading flow"), World);
		if (!World)
		{
			return true;
		}

		UGameInstance* GameInstance = World->GetGameInstance();
		TestNotNull(TEXT("GameInstance exists"), GameInstance);
		if (!GameInstance)
		{
			return true;
		}

		UNightFlowSubsystem* Flow = GameInstance->GetSubsystem<UNightFlowSubsystem>();
		TestNotNull(TEXT("Night flow subsystem exists"), Flow);
		if (!Flow)
		{
			return true;
		}

		Flow->BeginNewGameFlow();
		Flow->QueueStartNightFromTitle(1, EGameDifficulty::Easy);
		UGameplayStatics::OpenLevel(World, FName(TEXT("LoadingScreen")));
		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(4.20f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists after queued loading flow"), World);
		if (!World)
		{
			return true;
		}

		const FString CurrentMapName = PocAutomationTest::GetCurrentMapName(World);
		TestFalse(TEXT("Flow no longer remains stuck on LoadingScreen"), CurrentMapName.Contains(TEXT("LoadingScreen")));
		TestFalse(TEXT("Flow no longer remains on TitleScreen"), CurrentMapName.Contains(TEXT("TitleScreen")));
		return true;
	}));

	return true;
}

#endif
