#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "poc/Screens/TitleWidget.h"

static void GetTitleWidgets(UWorld* World, TArray<UUserWidget*>& OutAll,
	int32& OutInViewportCount)
{
	OutAll.Reset();
	OutInViewportCount = 0;

	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
		World, OutAll, UTitleWidget::StaticClass(), false);

	for (UUserWidget* W : OutAll)
	{
		if (W && W->IsInViewport())
		{
			OutInViewportCount++;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleGameModeWidgetAppearsTest,
	"POC.UI.Title.GameMode.WidgetAppears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleGameModeWidgetAppearsTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		UE_LOG(LogTemp, Log, TEXT("[TEST] Title MapName: %s"), *CurrentMapName);

		APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
		TestNotNull(TEXT("PlayerController exists"), PC);
		if (!PC) return true;

		TArray<UUserWidget*> TitleWidgets;
		int32 InViewportCount = 0;
		GetTitleWidgets(World, TitleWidgets, InViewportCount);

		UE_LOG(LogTemp, Log, TEXT("[TEST] UTitleWidget found: %d"), TitleWidgets.Num());
		UE_LOG(LogTemp, Log, TEXT("[TEST] UTitleWidget in viewport: %d"), InViewportCount);

		TestEqual(TEXT("Exactly one UTitleWidget exists"), TitleWidgets.Num(), 1);
		TestEqual(TEXT("Exactly one UTitleWidget is in viewport"), InViewportCount, 1);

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
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
		TestNotNull(TEXT("PlayerController exists"), PC);
		if (!PC) return true;

		TestTrue(TEXT("Mouse cursor visible on title screen"), PC->bShowMouseCursor);

		TArray<UUserWidget*> TitleWidgets;
		int32 InViewportCount = 0;
		GetTitleWidgets(World, TitleWidgets, InViewportCount);

		TestEqual(TEXT("Exactly one UTitleWidget is in viewport"), InViewportCount, 1);

		return true;
	}));

	return true;
}

#endif
