#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"

#include "poc/BryceCharacter.h"
#include "poc/InventoryAppWidget.h"

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FBryceOpenInventoryAndAssert, FAutomationTestBase*, Test);
bool FBryceOpenInventoryAndAssert::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	Test->TestNotNull(TEXT("World exists"), World);
	if (!World) return true;

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	Test->TestNotNull(TEXT("PlayerController exists"), PC);
	if (!PC) return true;

	ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	Test->TestNotNull(TEXT("BryceCharacter exists as player character"), Bryce);
	if (!Bryce) return true;
	
	Bryce->ToggleInventory();

	Test->TestTrue(TEXT("Game is paused after opening inventory"), PC->IsPaused());
	Test->TestTrue(TEXT("Mouse cursor visible after opening inventory"), PC->bShowMouseCursor);
	
	TArray<UUserWidget*> Found;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UInventoryAppWidget::StaticClass(), /*TopLevelOnly*/ false);
	Test->TestTrue(TEXT("Inventory widget exists after opening inventory"), Found.Num() > 0);
	
	int32 InViewportCount = 0;
	for (UUserWidget* W : Found)
	{
		if (IsValid(W) && W->IsInViewport())
		{
			InViewportCount++;
		}
	}
	Test->TestTrue(TEXT("Inventory widget is in viewport after opening inventory"), InViewportCount > 0);

	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FBryceCloseInventoryAndAssert, FAutomationTestBase*, Test);
bool FBryceCloseInventoryAndAssert::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	Test->TestNotNull(TEXT("World exists"), World);
	if (!World) return true;

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	Test->TestNotNull(TEXT("PlayerController exists"), PC);
	if (!PC) return true;

	ABryceCharacter* Bryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	Test->TestNotNull(TEXT("BryceCharacter exists as player character"), Bryce);
	if (!Bryce) return true;
	
	Bryce->ToggleInventory();
	
	Test->TestFalse(TEXT("Game is NOT paused after closing inventory"), PC->IsPaused());
	TArray<UUserWidget*> Found;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UInventoryAppWidget::StaticClass(), /*TopLevelOnly*/ false);

	int32 InViewportCount = 0;
	for (UUserWidget* W : Found)
	{
		if (IsValid(W) && W->IsInViewport())
		{
			InViewportCount++;
		}
	}

	Test->TestTrue(TEXT("Inventory widget is not in viewport after closing inventory"), InViewportCount == 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBryceInventoryBehaviorTest,
	"POC.Behavior.BryceCharacter.InventoryOpenClose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceInventoryBehaviorTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/BryceBehavior_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.35f));
	ADD_LATENT_AUTOMATION_COMMAND(FBryceOpenInventoryAndAssert(this));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.25f));
	ADD_LATENT_AUTOMATION_COMMAND(FBryceCloseInventoryAndAssert(this));

	return true;
}

#endif
