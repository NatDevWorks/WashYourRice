#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"

#include "poc/BryceCharacter.h"
#include "poc/InventoryAppWidget.h"
#include "poc/Screens/PauseMenuWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceDevGiveFlashlightBehaviorTest,
	"POC.Behavior.BryceCharacter.DevGiveFlashlight.AutoActivates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceDevGiveFlashlightBehaviorTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::MainMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = nullptr;
		APlayerController* PC = nullptr;
		ABryceCharacter* Bryce = nullptr;
		TestTrue(TEXT("Bryce context exists"), PocAutomationTest::GetBryceContext(this, World, PC, Bryce));
		if (!World || !PC || !Bryce)
		{
			return true;
		}

		Bryce->DevGiveFlashlight();

		TestTrue(TEXT("DevGiveFlashlight grants the repaired flashlight item"), Bryce->HasItem(Bryce->GetFlashlightItemId(), 1));
		TestFalse(TEXT("DevGiveFlashlight removes the broken flashlight if it was present"), Bryce->HasItem(Bryce->GetBrokenFlashlightItemId(), 1));
		TestTrue(TEXT("DevGiveFlashlight auto-activates the flashlight"), Bryce->IsFlashlightOn());

		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBrycePauseMenuKeepsInventoryPausedBehaviorTest,
	"POC.Behavior.BryceCharacter.PauseMenu.CloseKeepsInventoryPaused",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBrycePauseMenuKeepsInventoryPausedBehaviorTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::MainMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = nullptr;
		APlayerController* PC = nullptr;
		ABryceCharacter* Bryce = nullptr;
		TestTrue(TEXT("Bryce context exists"), PocAutomationTest::GetBryceContext(this, World, PC, Bryce));
		if (!World || !PC || !Bryce)
		{
			return true;
		}

		Bryce->ToggleInventory();
		TestTrue(TEXT("Inventory opens before pause menu"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()) > 0);
		TestTrue(TEXT("Inventory pauses the game"), PC->IsPaused());
		TestTrue(TEXT("Inventory shows the cursor"), PC->bShowMouseCursor);

		Bryce->OpenPauseMenu();
		TestTrue(TEXT("Pause menu opens over inventory"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UPauseMenuWidget::StaticClass()) > 0);
		TestTrue(TEXT("Game is paused while pause menu is open"), PC->IsPaused());

		Bryce->ClosePauseMenu();
		TestEqual(
			TEXT("Closing pause menu leaves inventory open"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			1
		);
		TestTrue(TEXT("Closing pause menu keeps game paused because inventory is still open"), PC->IsPaused());
		TestTrue(TEXT("Cursor stays visible for inventory after pause menu closes"), PC->bShowMouseCursor);

		Bryce->ToggleInventory();
		TestEqual(
			TEXT("Inventory closes cleanly at end of test"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			0
		);
		TestFalse(TEXT("Closing remaining inventory unpauses the game"), PC->IsPaused());

		return true;
	}));

	return true;
}

#endif
