#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "poc/InventoryComponent.h"

BEGIN_DEFINE_SPEC(
	FInventoryUnitSpec,
	"POC.Inventory.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	UInventoryComponent* Inventory = nullptr;
END_DEFINE_SPEC(FInventoryUnitSpec)

void FInventoryUnitSpec::Define()
{
	BeforeEach([this]()
	{
		Inventory = NewObject<UInventoryComponent>();
		Inventory->MaxSlots = 2;
	});

	AfterEach([this]()
	{
		Inventory = nullptr;
	});

	It("Add merges existing stacks and respects max slots", [this]()
	{
		TestTrue("Inventory object exists", IsValid(Inventory));
		if (!Inventory)
		{
			return;
		}

		TestTrue("First battery stack can be added", Inventory->Add(TEXT("battery"), 1));
		TestTrue("Second battery amount merges into the same stack", Inventory->Add(TEXT("battery"), 2));
		TestEqual("Merged battery stack has count 3", Inventory->GetCount(TEXT("battery")), 3);
		TestEqual("Merged adds do not consume another slot", Inventory->GetItems().Num(), 1);

		TestTrue("A second unique stack can fill the last slot", Inventory->Add(TEXT("broken_flashlight"), 1));
		TestFalse("A third unique stack is rejected at MaxSlots", Inventory->Add(TEXT("wooden_boards"), 1));
		TestFalse("Rejected item was not inserted", Inventory->Has(TEXT("wooden_boards"), 1));

		TestTrue("Existing stacks can still be incremented when slots are full", Inventory->Add(TEXT("battery"), 1));
		TestEqual("Battery stack increments while full", Inventory->GetCount(TEXT("battery")), 4);
	});

	It("Combine recipes are order independent and consume ingredients", [this]()
	{
		TestTrue("Inventory object exists", IsValid(Inventory));
		if (!Inventory)
		{
			return;
		}

		Inventory->RegisterRecipe(TEXT("battery"), TEXT("broken_flashlight"), TEXT("flashlight"));
		TestTrue("Battery can be added", Inventory->Add(TEXT("battery"), 1));
		TestTrue("Broken flashlight can be added", Inventory->Add(TEXT("broken_flashlight"), 1));

		bool bCombinedBroadcast = false;
		FName BroadcastItemA = NAME_None;
		FName BroadcastItemB = NAME_None;
		FName BroadcastResult = NAME_None;
		Inventory->OnInventoryCombined.AddLambda(
			[&bCombinedBroadcast, &BroadcastItemA, &BroadcastItemB, &BroadcastResult](FName ItemA, FName ItemB, FName Result)
			{
				bCombinedBroadcast = true;
				BroadcastItemA = ItemA;
				BroadcastItemB = ItemB;
				BroadcastResult = Result;
			}
		);

		TestTrue("Recipe works in reversed ingredient order", Inventory->Combine(TEXT("broken_flashlight"), TEXT("battery")));
		TestFalse("Battery ingredient is consumed", Inventory->Has(TEXT("battery"), 1));
		TestFalse("Broken flashlight ingredient is consumed", Inventory->Has(TEXT("broken_flashlight"), 1));
		TestTrue("Flashlight result is added", Inventory->Has(TEXT("flashlight"), 1));

		TestTrue("Combine broadcast fired", bCombinedBroadcast);
		TestTrue("Broadcast preserves submitted item A", BroadcastItemA == FName(TEXT("broken_flashlight")));
		TestTrue("Broadcast preserves submitted item B", BroadcastItemB == FName(TEXT("battery")));
		TestTrue("Broadcast reports flashlight result", BroadcastResult == FName(TEXT("flashlight")));
	});
}

#endif
