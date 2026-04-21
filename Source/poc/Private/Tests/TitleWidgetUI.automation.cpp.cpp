#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"

#include "poc/Screens/TitleWidget.h"

#include "PocAutomationTestHelpers.h"

static UTitleWidget* GetTitleWidgetForTest(FAutomationTestBase* Test)
{
	UWorld* World = PocAutomationTest::GetWorld();
	if (!World)
	{
		Test->AddError(TEXT("No active world for title widget test."));
		return nullptr;
	}

	UTitleWidget* Title = PocAutomationTest::FindFirstWidgetInViewport<UTitleWidget>(World);
	if (!Title)
	{
		Test->AddError(TEXT("No visible title widget found."));
	}
	return Title;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_DefaultStatesTest,
	"POC.UI.Title.Widget.DefaultStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_DefaultStatesTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title)
		{
			return true;
		}

		TestNotNull(TEXT("Difficulty overlay is bound"), Title->DifficultyOverlay);
		if (Title->DifficultyOverlay)
		{
			TestTrue(TEXT("Difficulty overlay starts collapsed"), Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_NewGameShowsDifficultyTest,
	"POC.UI.Title.Widget.NewGameShowsDifficulty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_NewGameShowsDifficultyTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title || !Title->DifficultyOverlay)
		{
			return true;
		}

		Title->OnNewGameClicked();
		TestTrue(TEXT("New Game reveals the difficulty overlay"), Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Visible);

		Title->OnDifficultyBack();
		TestTrue(TEXT("Difficulty back hides the difficulty overlay"), Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_SettingsShowHideTest,
	"POC.UI.Title.Widget.SettingsShowHide",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_SettingsShowHideTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title || !Title->SettingsOverlay)
		{
			return true;
		}

		Title->OnSettingsClicked();
		TestTrue(TEXT("Settings overlay becomes visible"), Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Visible);

		Title->OnExitSettingsClicked();
		TestTrue(TEXT("Exit Settings collapses the settings overlay"), Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_DifficultyLoadsLoadingScreenTest,
	"POC.UI.Title.Widget.DifficultyLoadsLoadingScreen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_DifficultyLoadsLoadingScreenTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title)
		{
			return true;
		}

		Title->OnNewGameClicked();
		Title->OnDifficultyEasy();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.30f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists after selecting difficulty"), World);
		if (!World)
		{
			return true;
		}

		const FString CurrentMapName = PocAutomationTest::GetCurrentMapName(World);
		TestFalse(TEXT("Choosing a difficulty leaves the title screen"), CurrentMapName.Contains(TEXT("TitleScreen")));
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_SettingsInnerControlsTest,
	"POC.UI.Title.Widget.Settings.InnerControlsAndReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_NewGameThenDifficultyLoadsLoadingTest,
	"POC.UI.Title.Widget.NewGameThenDifficultyLoadsLoading",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_NewGameThenDifficultyLoadsLoadingTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title)
		{
			return true;
		}

		TestNotNull(TEXT("Difficulty overlay is bound"), Title->DifficultyOverlay);
		TestNotNull(TEXT("Easy button is bound"), Title->Btn_Easy);
		TestNotNull(TEXT("Normal button is bound"), Title->Btn_Normal);
		TestNotNull(TEXT("Hard button is bound"), Title->Btn_Hard);
		TestNotNull(TEXT("Difficulty back button is bound"), Title->Btn_DifficultyBack);

		Title->OnNewGameClicked();
		if (Title->DifficultyOverlay)
		{
			TestTrue(TEXT("Difficulty overlay becomes visible after New Game"), Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Visible);
		}

		Title->OnDifficultyNormal();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.30f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = PocAutomationTest::GetWorld();
		TestNotNull(TEXT("World exists after choosing Normal"), World);
		if (!World)
		{
			return true;
		}

		TestFalse(TEXT("Normal difficulty also leaves the title screen"), PocAutomationTest::GetCurrentMapName(World).Contains(TEXT("TitleScreen")));
		return true;
	}));
	return true;
}

bool FTitleWidget_SettingsInnerControlsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(PocAutomationTest::TitleMapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UTitleWidget* Title = GetTitleWidgetForTest(this);
		if (!Title)
		{
			return true;
		}

		TestNotNull(TEXT("Settings overlay is bound"), Title->SettingsOverlay);
		TestNotNull(TEXT("Settings exit button is bound"), Title->Btn_Exit);
		TestNotNull(TEXT("Resolution dropdown exists"), Title->getResolutionDropdown());
		TestNotNull(TEXT("Brightness slider exists"), Title->getBrightnessSlider());
		TestNotNull(TEXT("Volume slider exists"), Title->getVolumeSlider());
		TestNotNull(TEXT("Reset button exists"), Title->getResetDefaultButton());
		if (!Title->SettingsOverlay || !Title->getResolutionDropdown() || !Title->getBrightnessSlider() || !Title->getVolumeSlider())
		{
			return true;
		}

		Title->OnSettingsClicked();
		TestTrue(TEXT("Settings overlay is visible before reset"), Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Visible);

		Title->OnResetDefault();

		TestEqual(TEXT("Resolution resets to 1920x1080"), Title->getResolutionDropdown()->GetSelectedOption(), FString(TEXT("1920x1080")));
		TestTrue(TEXT("Brightness resets to 0.5"), FMath::IsNearlyEqual(Title->getBrightnessSlider()->GetValue(), 0.5f, KINDA_SMALL_NUMBER));
		TestTrue(TEXT("Volume resets to 0.75"), FMath::IsNearlyEqual(Title->getVolumeSlider()->GetValue(), 0.75f, KINDA_SMALL_NUMBER));

		Title->OnExitSettingsClicked();
		TestTrue(TEXT("Settings overlay collapses after exit"), Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Collapsed);
		return true;
	}));
	return true;
}

#endif
