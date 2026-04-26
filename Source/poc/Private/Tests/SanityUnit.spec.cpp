#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

#include "poc/SanityComponent.h"

namespace
{
	UWorld* GetAutomationWorldForSanityTest()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.World();
				if (World && (World->WorldType == EWorldType::PIE || World->WorldType == EWorldType::Game || World->WorldType == EWorldType::Editor))
				{
					return World;
				}
			}
		}

		return GWorld;
	}

	void ConfigureSanityForUnitTest(USanityComponent* Sanity)
	{
		if (!Sanity)
		{
			return;
		}

		Sanity->MaxSanity = 100.f;
		Sanity->CurrentSanity = 100.f;
		Sanity->PassiveDrainPerSecond = 0.f;
		Sanity->ShakenThreshold = 0.75f;
		Sanity->UnstableThreshold = 0.45f;
		Sanity->BrokenThreshold = 0.15f;
		Sanity->bHallucinationsEnabled = false;
	}
}

BEGIN_DEFINE_SPEC(
	FSanityUnitSpec,
	"POC.Sanity.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	USanityComponent* Sanity = nullptr;
END_DEFINE_SPEC(FSanityUnitSpec)

void FSanityUnitSpec::Define()
{
	BeforeEach([this]()
	{
		Sanity = NewObject<USanityComponent>();
		ConfigureSanityForUnitTest(Sanity);
	});

	AfterEach([this]()
	{
		Sanity = nullptr;
	});

	It("Clamps sanity and updates states at configured thresholds", [this]()
	{
		TestTrue("Sanity component exists", IsValid(Sanity));
		if (!Sanity)
		{
			return;
		}

		Sanity->ApplySanityDelta(-20.f);
		TestTrue("80 percent sanity stays stable", Sanity->GetSanityState() == ESanityState::Stable);
		TestTrue("Sanity is 80 after first delta", FMath::IsNearlyEqual(Sanity->CurrentSanity, 80.f));

		Sanity->ApplySanityDelta(-10.f);
		TestTrue("70 percent sanity enters shaken state", Sanity->GetSanityState() == ESanityState::Shaken);
		TestTrue("Sanity is 70 after second delta", FMath::IsNearlyEqual(Sanity->CurrentSanity, 70.f));

		Sanity->ApplySanityDelta(-30.f);
		TestTrue("40 percent sanity enters unstable state", Sanity->GetSanityState() == ESanityState::Unstable);
		TestTrue("Sanity is 40 after third delta", FMath::IsNearlyEqual(Sanity->CurrentSanity, 40.f));

		Sanity->ApplySanityDelta(-30.f);
		TestTrue("10 percent sanity enters broken state", Sanity->GetSanityState() == ESanityState::Broken);
		TestTrue("Sanity is 10 after fourth delta", FMath::IsNearlyEqual(Sanity->CurrentSanity, 10.f));

		Sanity->ApplySanityDelta(-50.f);
		TestTrue("Negative deltas clamp at zero", FMath::IsNearlyEqual(Sanity->CurrentSanity, 0.f));
		TestTrue("Zero sanity remains broken", Sanity->GetSanityState() == ESanityState::Broken);

		Sanity->ApplySanityDelta(500.f);
		TestTrue("Positive deltas clamp at max sanity", FMath::IsNearlyEqual(Sanity->CurrentSanity, 100.f));
		TestTrue("Full sanity returns to stable", Sanity->GetSanityState() == ESanityState::Stable);
	});

	It("Resting recovers on interval and persistent drain stops cleanly", [this]()
	{
		UWorld* World = GetAutomationWorldForSanityTest();
		TestNotNull("A valid automation world exists for registered component ticking", World);
		if (!World)
		{
			return;
		}

		AActor* Owner = World->SpawnActor<AActor>();
		TestNotNull("A test owner actor can be spawned", Owner);
		if (!Owner)
		{
			return;
		}

		USanityComponent* RegisteredSanity = NewObject<USanityComponent>(Owner);
		TestTrue("Registered sanity component exists", IsValid(RegisteredSanity));
		if (!RegisteredSanity)
		{
			Owner->Destroy();
			return;
		}

		Owner->AddInstanceComponent(RegisteredSanity);
		RegisteredSanity->RegisterComponent();
		TestTrue("Sanity component is registered before manual ticking", RegisteredSanity->IsRegistered());
		if (!RegisteredSanity->IsRegistered())
		{
			Owner->Destroy();
			return;
		}

		ConfigureSanityForUnitTest(RegisteredSanity);
		RegisteredSanity->CurrentSanity = 50.f;
		RegisteredSanity->SetRestingActive(true, 10.f, 10.f, 1.0f);
		TestTrue("Resting starts", RegisteredSanity->IsRestingActive());

		RegisteredSanity->TickComponent(0.5f, LEVELTICK_All, nullptr);
		TestTrue("Resting does not recover before the interval elapses", FMath::IsNearlyEqual(RegisteredSanity->CurrentSanity, 50.f));

		RegisteredSanity->TickComponent(0.5f, LEVELTICK_All, nullptr);
		TestTrue("Resting recovers the exact fixed rate after one interval", FMath::IsNearlyEqual(RegisteredSanity->CurrentSanity, 60.f));

		RegisteredSanity->SetRestingActive(false);
		TestFalse("Resting stops", RegisteredSanity->IsRestingActive());
		RegisteredSanity->TickComponent(2.0f, LEVELTICK_All, nullptr);
		TestTrue("Stopped resting no longer recovers sanity", FMath::IsNearlyEqual(RegisteredSanity->CurrentSanity, 60.f));

		RegisteredSanity->SetPersistentDrainActive(true, 5.f);
		RegisteredSanity->TickComponent(2.0f, LEVELTICK_All, nullptr);
		TestTrue("Persistent drain removes sanity over time", FMath::IsNearlyEqual(RegisteredSanity->CurrentSanity, 50.f));

		RegisteredSanity->SetPersistentDrainActive(false);
		RegisteredSanity->TickComponent(2.0f, LEVELTICK_All, nullptr);
		TestTrue("Disabled persistent drain does not keep draining later", FMath::IsNearlyEqual(RegisteredSanity->CurrentSanity, 50.f));

		RegisteredSanity->UnregisterComponent();
		Owner->Destroy();
	});
}

#endif
