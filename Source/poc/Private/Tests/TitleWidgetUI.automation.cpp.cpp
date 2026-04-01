#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "poc/Screens/TitleWidget.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/Button.h"

static UTitleWidget* GetTitleWidgetInViewport(UWorld* World)
{
	TArray<UUserWidget*> Found;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
		World, Found, UTitleWidget::StaticClass(), false);

	for (UUserWidget* W : Found)
	{
		UTitleWidget* Title = Cast<UTitleWidget>(W);
		if (Title && Title->IsInViewport())
		{
			return Title;
		}
	}
	return nullptr;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTitleWidget_DefaultStatesTest,
	"POC.UI.Title.Widget.DefaultStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FTitleWidget_DefaultStatesTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		TestNotNull(TEXT("DifficultyOverlay is bound"), Title->DifficultyOverlay);
		if (Title->DifficultyOverlay)
		{
			TestTrue(
				TEXT("DifficultyOverlay starts collapsed"),
				Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Collapsed
			);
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
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		TestNotNull(TEXT("DifficultyOverlay is bound"), Title->DifficultyOverlay);
		if (!Title->DifficultyOverlay) return true;

		Title->OnNewGameClicked();

		TestTrue(
			TEXT("DifficultyOverlay becomes visible after NewGameClicked"),
			Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Visible
		);

		Title->OnDifficultyBack();

		TestTrue(
			TEXT("DifficultyOverlay collapses after DifficultyBack"),
			Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Collapsed
		);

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
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		TestNotNull(TEXT("SettingsOverlay is bound"), Title->SettingsOverlay);
		if (!Title->SettingsOverlay) return true;

		Title->OnSettingsClicked();

		TestTrue(
			TEXT("SettingsOverlay visible after SettingsClicked"),
			Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Visible
		);

		Title->OnExitSettingsClicked();

		TestTrue(
			TEXT("SettingsOverlay collapsed after ExitSettingsClicked"),
			Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Collapsed
		);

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
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		Title->OnDifficultyEasy();

		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists after level load"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		TestTrue(
			TEXT("Opened LoadingScreen map"),
			CurrentMapName.Contains(TEXT("LoadingScreen"))
		);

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
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		TestNotNull(TEXT("DifficultyOverlay bound"), Title->DifficultyOverlay);
		TestNotNull(TEXT("Btn_Easy bound"), Title->Btn_Easy);
		TestNotNull(TEXT("Btn_Normal bound"), Title->Btn_Normal);
		TestNotNull(TEXT("Btn_Hard bound"), Title->Btn_Hard);
		TestNotNull(TEXT("Btn_DifficultyBack bound"), Title->Btn_DifficultyBack);

		if (!Title->DifficultyOverlay) return true;

		Title->OnNewGameClicked();

		TestTrue(
			TEXT("DifficultyOverlay visible after NewGameClicked"),
			Title->DifficultyOverlay->GetVisibility() == ESlateVisibility::Visible
		);

		Title->OnDifficultyNormal();

		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists after level load"), World);
		if (!World) return true;

		const FString CurrentMapName = World->GetMapName();
		TestTrue(
			TEXT("Opened LoadingScreen map after choosing difficulty"),
			CurrentMapName.Contains(TEXT("LoadingScreen"))
		);

		return true;
	}));

	return true;
}

bool FTitleWidget_SettingsInnerControlsTest::RunTest(const FString& Parameters)
{
	const FString MapPath = TEXT("/Game/Maps/Automation/Title_TestMap");

	AutomationOpenMap(MapPath);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.60f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		TestNotNull(TEXT("World exists"), World);
		if (!World) return true;

		UTitleWidget* Title = GetTitleWidgetInViewport(World);
		TestNotNull(TEXT("TitleWidget exists in viewport"), Title);
		if (!Title) return true;

		TestNotNull(TEXT("SettingsOverlay bound"), Title->SettingsOverlay);
		TestNotNull(TEXT("Btn_Exit bound"), Title->Btn_Exit);
		TestNotNull(TEXT("ResolutionDropdown bound"), Title->getResolutionDropdown());
		TestNotNull(TEXT("BrightnessSlider bound"), Title->getBrightnessSlider());
		TestNotNull(TEXT("VolumeSlider bound"), Title->getVolumeSlider());
		TestNotNull(TEXT("Btn_ResetDefault bound"), Title->getResetDefaultButton());

		if (!Title->SettingsOverlay ||
			!Title->getResolutionDropdown() ||
			!Title->getBrightnessSlider() ||
			!Title->getVolumeSlider())
		{
			return true;
		}

		Title->OnSettingsClicked();

		TestTrue(
			TEXT("SettingsOverlay visible after SettingsClicked"),
			Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Visible
		);

		Title->OnResetDefault();

		TestEqual(
			TEXT("Resolution reset to 1920x1080"),
			Title->getResolutionDropdown()->GetSelectedOption(),
			FString("1920x1080")
		);

		TestEqual(
			TEXT("Brightness reset to 0.5"),
			Title->getBrightnessSlider()->GetValue(),
			0.5f
		);

		TestEqual(
			TEXT("Volume reset to 0.75"),
			Title->getVolumeSlider()->GetValue(),
			0.75f
		);

		Title->OnExitSettingsClicked();

		TestTrue(
			TEXT("SettingsOverlay collapsed after ExitSettingsClicked"),
			Title->SettingsOverlay->GetVisibility() == ESlateVisibility::Collapsed
		);

		return true;
	}));

	return true;
}


#endif
