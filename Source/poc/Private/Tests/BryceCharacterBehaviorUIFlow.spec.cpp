#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"

#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"

#include "poc/BryceCharacter.h"
#include "poc/InventoryAppWidget.h"
#include "poc/Computer/ComputerWidget.h"

static int32 CountWidgetsInViewportOfClass(UWorld* World, UClass* WidgetClass)
{
    if (!World || !WidgetClass) return 0;

    TArray<UUserWidget*> Found;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, WidgetClass, /*TopLevelOnly*/ false);

    int32 Count = 0;
    for (UUserWidget* W : Found)
    {
        if (IsValid(W) && W->IsInViewport())
        {
            ++Count;
        }
    }
    return Count;
}

static bool GetWorldPCBryce(FAutomationTestBase* Test, UWorld*& OutWorld, APlayerController*& OutPC, ABryceCharacter*& OutBryce)
{
    OutWorld = AutomationCommon::GetAnyGameWorld();
    if (!OutWorld) { Test->AddError(TEXT("No World")); return false; }

    OutPC = UGameplayStatics::GetPlayerController(OutWorld, 0);
    if (!OutPC) { Test->AddError(TEXT("No PlayerController")); return false; }

    OutBryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(OutWorld, 0));
    if (!OutBryce) { Test->AddError(TEXT("No BryceCharacter")); return false; }

    return true;
}

static void SendSlateKeyPress(const FKey& Key, bool bFocusGameViewport)
{
    if (!FSlateApplication::IsInitialized())
    {
        return;
    }

    FSlateApplication& Slate = FSlateApplication::Get();

    if (bFocusGameViewport)
    {
        Slate.SetAllUserFocusToGameViewport();
    }

    const FModifierKeysState Mods;
    const uint32 UserIndex = 0;
    const bool bIsRepeat = false;
    const uint32 CharCode = 0;
    const uint32 KeyCode = 0;

    FKeyEvent KeyEvent(Key, Mods, UserIndex, bIsRepeat, CharCode, KeyCode);

    Slate.ProcessKeyDownEvent(KeyEvent);
    Slate.ProcessKeyUpEvent(KeyEvent);
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertWorldPCBryce, FAutomationTestBase*, Test);
bool FAssertWorldPCBryce::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;

    Test->TestTrue(TEXT("World/PC/Bryce exist"), GetWorldPCBryce(Test, World, PC, Bryce));
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FPressKey, FAutomationTestBase*, Test, FKey, Key, bool, FocusGameViewport);
bool FPressKey::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;

    if (!GetWorldPCBryce(Test, World, PC, Bryce))
    {
        return true;
    }

    SendSlateKeyPress(Key, FocusGameViewport);
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertBaselineClosed, FAutomationTestBase*, Test);
bool FAssertBaselineClosed::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());
    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());

    Test->TestTrue(TEXT("Baseline: computer closed"), CompCount == 0);
    Test->TestTrue(TEXT("Baseline: inventory closed"), InvCount == 0);
    Test->TestFalse(TEXT("Baseline: phone closed"), Bryce->bIsPhoneOpen);
    Test->TestFalse(TEXT("Baseline: not paused"), PC->IsPaused());

    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertComputerOpen_BlocksInvAndPhone, FAutomationTestBase*, Test);
bool FAssertComputerOpen_BlocksInvAndPhone::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());
    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());

    Test->TestTrue(TEXT("Computer: widget is in viewport"), CompCount > 0);
    Test->TestFalse(TEXT("Computer: game should not be paused"), PC->IsPaused());
    Test->TestTrue(TEXT("Computer: cursor visible"), PC->bShowMouseCursor);

    Test->TestTrue(TEXT("Computer blocks Inventory"), InvCount == 0);
    Test->TestFalse(TEXT("Computer blocks Phone"), Bryce->bIsPhoneOpen);

    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertComputerClosed_AfterEscape, FAutomationTestBase*, Test);
bool FAssertComputerClosed_AfterEscape::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());
    Test->TestTrue(TEXT("Computer closed after Escape"), CompCount == 0);
    
    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());
    Test->TestTrue(TEXT("Inventory still closed"), InvCount == 0);
    Test->TestFalse(TEXT("Phone still closed"), Bryce->bIsPhoneOpen);
    Test->TestFalse(TEXT("Not paused"), PC->IsPaused());
    Test->TestFalse(TEXT("Cursor hidden"), PC->bShowMouseCursor);

    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertInventoryOpen_BlocksComputerAndPhone, FAutomationTestBase*, Test);
bool FAssertInventoryOpen_BlocksComputerAndPhone::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());
    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());

    Test->TestTrue(TEXT("Inventory: widget is in viewport"), InvCount > 0);
    Test->TestTrue(TEXT("Inventory: game paused"), PC->IsPaused());
    Test->TestTrue(TEXT("Inventory: cursor visible"), PC->bShowMouseCursor);

    Test->TestTrue(TEXT("Inventory blocks Computer"), CompCount == 0);
    Test->TestFalse(TEXT("Inventory blocks Phone"), Bryce->bIsPhoneOpen);

    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertInventoryStillOpen_NoComputer_NoPhone, FAutomationTestBase*, Test);
bool FAssertInventoryStillOpen_NoComputer_NoPhone::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());
    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());

    Test->TestTrue(TEXT("Inventory remains open"), InvCount > 0);
    Test->TestTrue(TEXT("Still paused"), PC->IsPaused());

    Test->TestTrue(TEXT("Computer did NOT open"), CompCount == 0);
    Test->TestFalse(TEXT("Phone did NOT open"), Bryce->bIsPhoneOpen);

    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAssertInventoryClosed_AfterToggle, FAutomationTestBase*, Test);
bool FAssertInventoryClosed_AfterToggle::Update()
{
    UWorld* World = nullptr;
    APlayerController* PC = nullptr;
    ABryceCharacter* Bryce = nullptr;
    if (!GetWorldPCBryce(Test, World, PC, Bryce)) return true;

    const int32 InvCount  = CountWidgetsInViewportOfClass(World, UInventoryAppWidget::StaticClass());
    const int32 CompCount = CountWidgetsInViewportOfClass(World, UComputerWidget::StaticClass());

    Test->TestTrue(TEXT("Inventory closed after I"), InvCount == 0);
    Test->TestFalse(TEXT("Not paused"), PC->IsPaused());
    Test->TestTrue(TEXT("Computer still closed"), CompCount == 0);
    Test->TestFalse(TEXT("Phone still closed"), Bryce->bIsPhoneOpen);
    
    Test->TestFalse(TEXT("Cursor hidden"), PC->bShowMouseCursor);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FBryceUIFlowKeyboardOnlyBehaviorTest,
    "POC.Behavior.BryceCharacter.UIFlow.KeyboardOnly",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBryceUIFlowKeyboardOnlyBehaviorTest::RunTest(const FString& Parameters)
{
    const FString MapPath = TEXT("/Game/Maps/Automation/BryceBehavior_TestMap");
    AutomationOpenMap(MapPath);

    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.50f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertWorldPCBryce(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    // Baseline sanity
    ADD_LATENT_AUTOMATION_COMMAND(FAssertBaselineClosed(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));
    
    // case 1 - Computer opens, blocks Inventory (I) and Phone (Tab), Escape closes Computer

    // E press 
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::E, /*FocusGameViewport*/ true));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.20f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertComputerOpen_BlocksInvAndPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    // While computer is open, try I and Tab 
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::I,   /*FocusGameViewport*/ false));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertComputerOpen_BlocksInvAndPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::Tab, /*FocusGameViewport*/ false));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertComputerOpen_BlocksInvAndPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    // Press Escape to close computer 
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::Escape, /*FocusGameViewport*/ false));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.25f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertComputerClosed_AfterEscape(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));

 
    // case 2 - Inventory opens, blocks Computer (E) and Phone (Tab), I closes Inventory.

    // I to open inv.
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::I, /*FocusGameViewport*/ true));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.20f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertInventoryOpen_BlocksComputerAndPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    // While inventory is open, try E and Tab 
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::E,   /*FocusGameViewport*/ true));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertInventoryStillOpen_NoComputer_NoPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::Tab, /*FocusGameViewport*/ true));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertInventoryStillOpen_NoComputer_NoPhone(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    // Press I to close inventory
    ADD_LATENT_AUTOMATION_COMMAND(FPressKey(this, EKeys::I, /*FocusGameViewport*/ true));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.20f));
    ADD_LATENT_AUTOMATION_COMMAND(FAssertInventoryClosed_AfterToggle(this));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.10f));

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
