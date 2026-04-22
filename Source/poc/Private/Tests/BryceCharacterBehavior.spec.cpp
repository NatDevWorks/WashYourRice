#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"

#include "poc/BryceCharacter.h"
#include "poc/InventoryAppWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceInventoryBehaviorTest,
	"POC.Behavior.BryceCharacter.InventoryOpenClose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceInventoryBehaviorTest::RunTest(const FString& Parameters)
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

		TestEqual(
			TEXT("Inventory starts closed"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			0
		);

		Bryce->ToggleInventory();

		TestTrue(TEXT("Inventory opens"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()) > 0);
		TestTrue(TEXT("Opening inventory pauses the game"), PC->IsPaused());
		TestTrue(TEXT("Opening inventory shows the cursor"), PC->bShowMouseCursor);

		Bryce->ToggleInventory();

		TestEqual(
			TEXT("Inventory closes again"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			0
		);
		TestFalse(TEXT("Closing inventory unpauses the game"), PC->IsPaused());
		TestFalse(TEXT("Closing inventory hides the cursor"), PC->bShowMouseCursor);

		return true;
	}));

	return true;
}

#endif
