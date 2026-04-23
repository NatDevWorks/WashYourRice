#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "GameFramework/PlayerController.h"
#include "Components/Button.h"
#include "Components/Overlay.h"

#include "poc/BryceCharacter.h"
#include "poc/Screens/PauseMenuWidget.h"

#include "PocAutomationTestHelpers.h"

namespace
{
	UPauseMenuWidget* GetPauseMenuForTest(FAutomationTestBase* Test, UWorld* World)
	{
		UPauseMenuWidget* PauseMenu = PocAutomationTest::FindFirstWidgetInViewport<UPauseMenuWidget>(World);
		if (!PauseMenu)
		{
			Test->AddError(TEXT("No visible pause menu widget found."));
		}
		return PauseMenu;
	}

	template <typename TWidget>
	TWidget* GetPauseChildWidget(FAutomationTestBase* Test, UPauseMenuWidget* PauseMenu, const TCHAR* WidgetName)
	{
		if (!PauseMenu)
		{
			return nullptr;
		}

		TWidget* Widget = Cast<TWidget>(PauseMenu->GetWidgetFromName(WidgetName));
		if (!Widget)
		{
			Test->AddError(FString::Printf(TEXT("Pause menu child widget '%s' was not found."), WidgetName));
		}
		return Widget;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBrycePauseMenuBehaviorTest,
	"POC.Behavior.BryceCharacter.PauseMenu.ResumeSettingsBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FBrycePauseMenuBehaviorTest::RunTest(const FString& Parameters)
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
			TEXT("Pause menu starts closed"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UPauseMenuWidget::StaticClass()),
			0
		);

		Bryce->TogglePauseMenu();

		UPauseMenuWidget* PauseMenu = GetPauseMenuForTest(this, World);
		TestNotNull(TEXT("Pause menu opens"), PauseMenu);
		TestTrue(TEXT("Opening pause menu pauses the game"), PC->IsPaused());
		TestTrue(TEXT("Opening pause menu shows the cursor"), PC->bShowMouseCursor);

		UButton* ResumeButton = GetPauseChildWidget<UButton>(this, PauseMenu, TEXT("Btn_Resume"));
		TestNotNull(TEXT("Resume button is present"), ResumeButton);
		if (!ResumeButton)
		{
			return true;
		}

		ResumeButton->OnClicked.Broadcast();

		TestEqual(
			TEXT("Resume closes the pause menu"),
			PocAutomationTest::CountWidgetsInViewportOfClass(World, UPauseMenuWidget::StaticClass()),
			0
		);
		TestFalse(TEXT("Resume unpauses the game"), PC->IsPaused());
		TestFalse(TEXT("Resume hides the cursor again"), PC->bShowMouseCursor);

		Bryce->TogglePauseMenu();

		PauseMenu = GetPauseMenuForTest(this, World);
		TestNotNull(TEXT("Pause menu reopens"), PauseMenu);
		if (!PauseMenu)
		{
			return true;
		}

		UButton* SettingsButton = GetPauseChildWidget<UButton>(this, PauseMenu, TEXT("Btn_Settings"));
		UButton* BackButton = GetPauseChildWidget<UButton>(this, PauseMenu, TEXT("Btn_Back"));
		UOverlay* PauseOverlay = GetPauseChildWidget<UOverlay>(this, PauseMenu, TEXT("PauseOverlay"));
		UOverlay* SettingsOverlay = GetPauseChildWidget<UOverlay>(this, PauseMenu, TEXT("SettingsOverlay"));

		TestNotNull(TEXT("Settings button is present"), SettingsButton);
		TestNotNull(TEXT("Back button is present"), BackButton);
		TestNotNull(TEXT("Pause overlay is present"), PauseOverlay);
		TestNotNull(TEXT("Settings overlay is present"), SettingsOverlay);
		if (!SettingsButton || !BackButton || !PauseOverlay || !SettingsOverlay)
		{
			return true;
		}

		SettingsButton->OnClicked.Broadcast();

		TestTrue(TEXT("Settings button shows settings overlay"), SettingsOverlay->GetVisibility() == ESlateVisibility::Visible);
		TestTrue(TEXT("Settings button hides pause overlay"), PauseOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		TestTrue(TEXT("Game stays paused while settings is open"), PC->IsPaused());

		BackButton->OnClicked.Broadcast();

		TestTrue(TEXT("Back button restores pause overlay"), PauseOverlay->GetVisibility() == ESlateVisibility::Visible);
		TestTrue(TEXT("Back button hides settings overlay"), SettingsOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		TestTrue(TEXT("Game stays paused after returning from settings"), PC->IsPaused());

		Bryce->ClosePauseMenu();
		return true;
	}));

	return true;
}

#endif
