#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "poc/Computer/ComputerInterfaceController.h"
#include "poc/Computer/ComputerWidget.h"

BEGIN_DEFINE_SPEC(
	FComputerInterfaceUnitSpec,
	"POC.ComputerInterface.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	ComputerInterfaceController Controller;
END_DEFINE_SPEC(FComputerInterfaceUnitSpec)

BEGIN_DEFINE_SPEC(
	FComputerWidgetUnitSpec,
	"POC.ComputerWidget.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	UComputerWidget* Widget = nullptr;
END_DEFINE_SPEC(FComputerWidgetUnitSpec)

void FComputerInterfaceUnitSpec::Define()
{
	BeforeEach([this]()
	{
		Controller.Reset();
	});

	It("Starts closed and crosshair visible", [this]()
	{
		TestFalse("Closed", Controller.IsOpen());
		TestTrue("Crosshair visible", Controller.IsCrosshairVisible());
		TestTrue("Sanity HUD visible", Controller.IsSanityHudVisible());
		TestFalse("Exit not requested", Controller.DidRequestExit());
		TestEqual("Counter starts 0", Controller.GetCounter(), 0);
	});

	It("Open hides crosshair", [this]()
	{
		Controller.Open();
		TestTrue("Open", Controller.IsOpen());
		TestFalse("Crosshair hidden", Controller.IsCrosshairVisible());
	});

	It("Close restores crosshair", [this]()
	{
		Controller.Open();
		Controller.Close();
		TestFalse("Closed", Controller.IsOpen());
		TestTrue("Crosshair visible", Controller.IsCrosshairVisible());
	});

	It("Exit requests exit and closes", [this]()
	{
		Controller.Open();
		Controller.Exit();
		TestTrue("Exit requested", Controller.DidRequestExit());
		TestFalse("Closed after exit", Controller.IsOpen());
		TestTrue("Crosshair restored", Controller.IsCrosshairVisible());
	});

	It("Counter increments only when open", [this]()
	{
		Controller.IncrementCounter();
		TestEqual("No increment while closed", Controller.GetCounter(), 0);

		Controller.Open();
		Controller.IncrementCounter();
		Controller.IncrementCounter();
		TestEqual("Increment while open", Controller.GetCounter(), 2);
	});

	It("Sanity HUD hides while open and restores when closed", [this]()
	{
		TestTrue("Sanity HUD starts visible", Controller.IsSanityHudVisible());

		Controller.Open();
		TestFalse("Sanity HUD hidden while open", Controller.IsSanityHudVisible());

		Controller.SetSanityHudVisible(true);
		TestFalse("Sanity HUD stays hidden while open", Controller.IsSanityHudVisible());

		Controller.Close();
		TestTrue("Sanity HUD visible after close", Controller.IsSanityHudVisible());

		Controller.SetSanityHudVisible(false);
		TestFalse("Sanity HUD can be hidden while closed", Controller.IsSanityHudVisible());
	});

	It("Shutdown button closes the interface", [this]()
	{
		Controller.Open();
		Controller.PressShutdownButton();
		TestTrue("Shutdown requested", Controller.DidRequestShutdown());
		TestFalse("Closed after shutdown", Controller.IsOpen());
		TestTrue("Crosshair restored after shutdown", Controller.IsCrosshairVisible());
		TestTrue("Sanity HUD restored after shutdown", Controller.IsSanityHudVisible());
		TestFalse("Exit not requested by shutdown", Controller.DidRequestExit());
	});

	It("Reset button clears counter", [this]()
	{
		Controller.Open();
		Controller.IncrementCounter();
		Controller.IncrementCounter();
		TestEqual("Counter incremented", Controller.GetCounter(), 2);

		Controller.PressResetButton();
		TestTrue("Reset requested", Controller.DidRequestReset());
		TestEqual("Counter reset", Controller.GetCounter(), 0);
		TestTrue("Still open after reset", Controller.IsOpen());
	});
}

void FComputerWidgetUnitSpec::Define()
{
	BeforeEach([this]()
	{
		Widget = NewObject<UComputerWidget>();
		Widget->InitTest();
		Widget->ShowHomeTest();
	});

	AfterEach([this]()
	{
		Widget = nullptr;
	});

	It("Opens and closes files by switching screens", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestTrue("Editor visible after open", Widget->IsEditorVisibleTest());

		Widget->ShowHomeTest();
		TestTrue("Home visible after close", Widget->IsHomeVisibleTest());
	});

	It("Displays the correct file title when opened", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestEqual("sum.cpp title", Widget->GetDisplayedFileNameTest(), FString(TEXT("sum.cpp")));

		Widget->ShowEditor(EComputerFile::FibCpp);
		TestEqual("fib.cpp title", Widget->GetDisplayedFileNameTest(), FString(TEXT("fib.cpp")));

		Widget->ShowEditor(EComputerFile::SeventeenC);
		TestEqual("Seventeen.c title", Widget->GetDisplayedFileNameTest(), FString(TEXT("Seventeen.c")));

		Widget->ShowEditor(EComputerFile::PrimeCpp);
		TestEqual("prime.cpp title", Widget->GetDisplayedFileNameTest(), FString(TEXT("prime.cpp")));
	});

	It("Creates the expected number of answer boxes per file", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestEqual("sum.cpp answers", Widget->GetAnswerBoxCountTest(), 1);

		Widget->ShowEditor(EComputerFile::FibCpp);
		TestEqual("fib.cpp answers", Widget->GetAnswerBoxCountTest(), 2);

		Widget->ShowEditor(EComputerFile::SeventeenC);
		TestEqual("Seventeen.c answers", Widget->GetAnswerBoxCountTest(), 5);

		Widget->ShowEditor(EComputerFile::PrimeCpp);
		TestEqual("prime.cpp answers", Widget->GetAnswerBoxCountTest(), 1);
	});

	It("Validates correct and incorrect answers per file", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		TestTrue("sum.cpp correct", Widget->ValidateAnswersTest());
		Widget->SetAnswerTextTest(0, TEXT("x-y"));
		TestFalse("sum.cpp incorrect", Widget->ValidateAnswersTest());

		Widget->ShowEditor(EComputerFile::FibCpp);
		Widget->SetAnswerTextTest(0, TEXT("fib(n-1)+fib(n-2)"));
		Widget->SetAnswerTextTest(1, TEXT("5"));
		TestTrue("fib.cpp correct", Widget->ValidateAnswersTest());
		Widget->SetAnswerTextTest(0, TEXT("fib(n-1)+fib(n-3)"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		TestFalse("fib.cpp incorrect", Widget->ValidateAnswersTest());

		Widget->ShowEditor(EComputerFile::SeventeenC);
		Widget->SetAnswerTextTest(0, TEXT("1"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		Widget->SetAnswerTextTest(2, TEXT("0"));
		Widget->SetAnswerTextTest(3, TEXT("0"));
		Widget->SetAnswerTextTest(4, TEXT("1"));
		TestTrue("Seventeen.c correct", Widget->ValidateAnswersTest());
		Widget->SetAnswerTextTest(0, TEXT("0"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		Widget->SetAnswerTextTest(2, TEXT("0"));
		Widget->SetAnswerTextTest(3, TEXT("0"));
		Widget->SetAnswerTextTest(4, TEXT("0"));
		TestFalse("Seventeen.c incorrect", Widget->ValidateAnswersTest());

		Widget->ShowEditor(EComputerFile::PrimeCpp);
		Widget->SetAnswerTextTest(0, TEXT("n"));
		TestTrue("prime.cpp correct", Widget->ValidateAnswersTest());
		Widget->SetAnswerTextTest(0, TEXT("n-1"));
		TestFalse("prime.cpp incorrect", Widget->ValidateAnswersTest());
	});

	It("Bypass answer works for any file", [this]()
	{
		Widget->ShowEditor(EComputerFile::FibCpp);
		Widget->SetAnswerTextTest(0, TEXT("BYPASS"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		TestTrue("Bypass detected", Widget->CheckBypassTest());
		TestTrue("Bypass validates", Widget->ValidateAnswersTest());
	});

	It("OnAnswerValidated works properly", [this]()
	{
		TArray<bool> Results;
		auto Handler = [&Results](bool bCorrect) { Results.Add(bCorrect); };
		Widget->OnAnswerValidated.AddLambda(Handler);

		Widget->ShowEditor(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		Widget->ValidateAnswersTest();
		TestEqual("One result after correct", Results.Num(), 1);
		TestTrue("Correct result true", Results.Last());

		Widget->SetAnswerTextTest(0, TEXT("wrong"));
		Widget->ValidateAnswersTest();
		TestEqual("Two results after incorrect", Results.Num(), 2);
		TestFalse("Incorrect result false", Results.Last());
	});

	It("Submit button visibility", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestTrue("Submit visible for current puzzle", Widget->IsSubmitButtonVisibleTest());

		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		Widget->ValidateAnswersTest();
		TestFalse("Submit hidden after correct", Widget->IsSubmitButtonVisibleTest());
	});

	It("Completed files do not display answer box", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestEqual("sum.cpp has 1 answer box", Widget->GetAnswerBoxCountTest(), 1);
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		Widget->ValidateAnswersTest();

		Widget->ShowEditor(EComputerFile::SumCpp);
		TestEqual("Completed sum.cpp shows 0 answer boxes", Widget->GetAnswerBoxCountTest(), 0);
	});

	It("Bypass advances progress", [this]()
	{
		Widget->ShowEditor(EComputerFile::FibCpp);
		TestTrue("Submit visible before bypass", Widget->IsSubmitButtonVisibleTest());
		Widget->SetAnswerTextTest(0, TEXT("BYPASS"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		Widget->ValidateAnswersTest();
		TestFalse("Submit hidden after bypass", Widget->IsSubmitButtonVisibleTest());

		Widget->ShowEditor(EComputerFile::FibCpp);
		TestEqual("Completed fib.cpp shows 0 answer boxes", Widget->GetAnswerBoxCountTest(), 0);
	});

	It("Viewing completed files sumbit/answerbox visibility.", [this]()
	{
		Widget->ShowEditor(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		Widget->ValidateAnswersTest();
		Widget->ShowEditor(EComputerFile::FibCpp);
		Widget->ShowEditor(EComputerFile::SumCpp);
		TestFalse("Submit hidden when viewing completed file", Widget->IsSubmitButtonVisibleTest());
		TestEqual("No answer boxes when completed", Widget->GetAnswerBoxCountTest(), 0);
	});
}

#endif

// Sources:
// Partially generated by
//		1. ChatGPT 2.5
//		2. GPT Codex 5.2 via Cursor