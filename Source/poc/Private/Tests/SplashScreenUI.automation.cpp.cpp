#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "poc/Screens/TitleWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSplashWidgetAppearsTest,
	"POC.UI.Splash.Appears",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FSplashWidgetAppearsTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Splash_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.35f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		UE_LOG(LogTemp, Warning, TEXT("[TEST] Appears MapName: %s"), *CurrentMapName);

		APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
		TestNotNull(TEXT("PlayerController exists"), PC);
		if (!PC) return true;

		TestFalse(TEXT("Cursor hidden on splash"), PC->bShowMouseCursor);

		TArray<UUserWidget*> AllWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
			World, AllWidgets, UUserWidget::StaticClass(), false);

		UE_LOG(LogTemp, Warning, TEXT("[TEST] Appears total UUserWidgets: %d"), AllWidgets.Num());
		TestTrue(TEXT("At least one widget exists (splash expected)"), AllWidgets.Num() > 0);

		int32 InViewportCount = 0;
		for (UUserWidget* W : AllWidgets)
		{
			if (W && W->IsInViewport())
			{
				InViewportCount++;
				UE_LOG(LogTemp, Warning, TEXT("[TEST] Appears InViewport: %s"), *W->GetName());
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("[TEST] Appears widgets in viewport: %d"), InViewportCount);
		TestTrue(TEXT("A widget is in viewport (splash expected)"), InViewportCount > 0);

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
	const FString MapPath = TEXT("/Game/Maps/Automation/Splash_TestMap");

	AutomationOpenMap(MapPath);

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(4.50f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists after splash"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition MapName: %s"), *CurrentMapName);

		TArray<UUserWidget*> AllWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
			World, AllWidgets, UUserWidget::StaticClass(), false);

		UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition total UUserWidgets: %d"), AllWidgets.Num());

		int32 ViewportWidgets = 0;
		for (UUserWidget* W : AllWidgets)
		{
			if (W && W->IsInViewport())
			{
				ViewportWidgets++;
				UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition InViewport: %s"), *W->GetName());
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition widgets in viewport: %d"), ViewportWidgets);

		TArray<UUserWidget*> TitleFound;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
			World,TitleFound,UTitleWidget::StaticClass(),false
		);

		UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition UTitleWidget found: %d"), TitleFound.Num());

		bool bTitleInViewport = false;
		for (UUserWidget* W : TitleFound)
		{
			if (W && W->IsInViewport())
			{
				bTitleInViewport = true;
				UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition TitleWidget in viewport: %s"), *W->GetName());
			}
			else if (W)
			{
				UE_LOG(LogTemp, Warning, TEXT("[TEST] Transition TitleWidget NOT in viewport: %s"), *W->GetName());
			}
		}

		TestTrue(TEXT("Title widget exists after splash transition"), TitleFound.Num() > 0);
		TestTrue(TEXT("Title widget is in viewport after splash transition"), bTitleInViewport);

		return true;
	}));

	return true;
}

#endif
