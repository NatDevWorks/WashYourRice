#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"

#include "poc/BryceCharacter.h"
#include "poc/InteractableZone.h"
#include "poc/InventoryAppWidget.h"
#include "poc/Computer/ComputerWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceUIFlowBehaviorTest,
	"POC.Behavior.BryceCharacter.UIFlow.CurrentRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceUIFlowBehaviorTest::RunTest(const FString& Parameters)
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

		AInteractableZone* ComputerZone = nullptr;
		for (TActorIterator<AInteractableZone> It(World); It; ++It)
		{
			if (It->GetZoneType() == EInteractableZoneType::Computer)
			{
				ComputerZone = *It;
				break;
			}
		}
		TestNotNull(TEXT("Found a computer interactable zone in the map"), ComputerZone);
		if (!ComputerZone)
		{
			return true;
		}

		TestEqual(TEXT("Computer starts closed"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()), 0);
		TestEqual(TEXT("Inventory starts closed"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()), 0);

		Bryce->ToggleInventory();
		TestTrue(TEXT("Inventory opens normally"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()) > 0);
		TestTrue(TEXT("Inventory pauses the game"), PC->IsPaused());

		ComputerZone->Test_OpenUI(PC);
		TestTrue(TEXT("Opening the computer closes inventory first"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()) == 0);
		TestTrue(TEXT("Computer widget is now visible"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()) > 0);
		TestTrue(TEXT("Computer zone reports itself open"), ComputerZone->Test_IsUIOpen());
		TestFalse(TEXT("Computer UI does not leave the game paused"), PC->IsPaused());
		TestTrue(TEXT("Computer UI shows the cursor"), PC->bShowMouseCursor);

		Bryce->ToggleInventory();
		TestEqual(TEXT("Inventory cannot be opened while the computer is already open"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()), 0);
		TestTrue(TEXT("Computer remains open after inventory toggle attempt"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()) > 0);

		ComputerZone->Test_CloseUI(PC);
		TestEqual(TEXT("Computer closes cleanly"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()), 0);
		TestFalse(TEXT("Game stays unpaused after computer closes"), PC->IsPaused());
		TestFalse(TEXT("Cursor is hidden again after computer closes"), PC->bShowMouseCursor);

		return true;
	}));

	return true;
}

#endif
