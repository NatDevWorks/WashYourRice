#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLoadingGameMode_WidgetAppearsTest,
	"POC.UI.Loading.GameMode.WidgetAppears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FLoadingGameMode_WidgetAppearsTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Loading_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		UE_LOG(LogTemp, Log, TEXT("[TEST] Loading MapName: %s"), *CurrentMapName);

		TArray<UUserWidget*> AllWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
			World, AllWidgets, UUserWidget::StaticClass(), false);

		int32 InViewportCount = 0;
		for (UUserWidget* W : AllWidgets)
		{
			if (W && W->IsInViewport())
			{
				InViewportCount++;
			}
		}

		TestEqual(TEXT("Exactly one widget exists on loading screen"), AllWidgets.Num(), 1);
		TestEqual(TEXT("Exactly one widget is in viewport on loading screen"), InViewportCount, 1);

		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLoadingGameMode_TransitionsToMainMapTest,
	"POC.UI.Loading.GameMode.TransitionsToMainMap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FLoadingGameMode_TransitionsToMainMapTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Loading_TestMap");

	AutomationOpenMap(MapPath);

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(3.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists after loading"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		UE_LOG(LogTemp, Log, TEXT("[TEST] After loading MapName: %s"), *CurrentMapName);

		TestTrue(TEXT("Opened MainMap after loading duration"), CurrentMapName.Contains(TEXT("MainMap")));

		return true;
	}));

	return true;
}

#endif
