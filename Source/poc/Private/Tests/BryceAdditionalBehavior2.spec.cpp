#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"

#include "poc/BryceCharacter.h"
#include "poc/Computer/ComputerWidget.h"
#include "poc/InteractableZone.h"
#include "poc/InventoryAppWidget.h"

#include "PocAutomationTestHelpers.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceInventoryEventBehaviorTest,
	"POC.Behavior.BryceCharacter.Inventory.EventsBroadcastOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceInventoryEventBehaviorTest::RunTest(const FString& Parameters)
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

		int32 OpenEvents = 0;
		int32 CloseEvents = 0;
		const FDelegateHandle OpenHandle = Bryce->OnPlayerOpenedInventory.AddLambda([&OpenEvents]()
		{
			++OpenEvents;
		});
		const FDelegateHandle CloseHandle = Bryce->OnPlayerClosedInventory.AddLambda([&CloseEvents]()
		{
			++CloseEvents;
		});

		TestEqual(
			TEXT("Inventory starts closed"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			0
		);

		Bryce->ToggleInventory();
		TestEqual(TEXT("Opening inventory broadcasts once"), OpenEvents, 1);
		TestEqual(TEXT("Opening inventory does not broadcast close"), CloseEvents, 0);
		TestTrue(TEXT("Inventory widget is visible after open event"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()) > 0);
		TestTrue(TEXT("Inventory open event leaves game paused"), PC->IsPaused());

		Bryce->ToggleInventory();
		TestEqual(TEXT("Closing inventory does not rebroadcast open"), OpenEvents, 1);
		TestEqual(TEXT("Closing inventory broadcasts once"), CloseEvents, 1);
		TestEqual(
			TEXT("Inventory widget is gone after close event"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass()),
			0
		);
		TestFalse(TEXT("Inventory close event leaves game unpaused"), PC->IsPaused());

		Bryce->OnPlayerOpenedInventory.Remove(OpenHandle);
		Bryce->OnPlayerClosedInventory.Remove(CloseHandle);
		return true;
	}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceComputerStateChangedBehaviorTest,
	"POC.Behavior.BryceCharacter.Computer.StateChangedBroadcastsOpenAndClose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceComputerStateChangedBehaviorTest::RunTest(const FString& Parameters)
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

		TArray<bool> StateEvents;
		const FDelegateHandle StateHandle = Bryce->OnComputerInterfaceStateChanged.AddLambda([&StateEvents](bool bIsOpen)
		{
			StateEvents.Add(bIsOpen);
		});

		ComputerZone->Test_OpenUI(PC);
		TestTrue(TEXT("Computer widget opens"), PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()) > 0);
		TestTrue(TEXT("Computer zone reports active widget"), ComputerZone->Test_IsUIOpen());
		TestEqual(TEXT("Opening broadcasts one state event"), StateEvents.Num(), 1);
		if (StateEvents.IsValidIndex(0))
		{
			TestTrue(TEXT("First computer state event is open"), StateEvents[0]);
		}

		ComputerZone->Test_CloseUI(PC);
		TestEqual(
			TEXT("Computer widget closes"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass()),
			0
		);
		TestFalse(TEXT("Computer zone no longer reports active widget"), ComputerZone->Test_IsUIOpen());
		TestEqual(TEXT("Closing broadcasts a second state event"), StateEvents.Num(), 2);
		if (StateEvents.IsValidIndex(1))
		{
			TestFalse(TEXT("Second computer state event is closed"), StateEvents[1]);
		}
		TestFalse(TEXT("Computer close restores unpaused gameplay"), PC->IsPaused());
		TestFalse(TEXT("Computer close hides cursor"), PC->bShowMouseCursor);

		Bryce->OnComputerInterfaceStateChanged.Remove(StateHandle);
		return true;
	}));

	return true;
}

#endif
