#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "poc/Computer/ComputerWidget.h"

BEGIN_DEFINE_SPEC(
	FComputerPuzzleUnitSpec,
	"POC.ComputerPuzzle.Unit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)
	UComputerWidget* Widget = nullptr;
END_DEFINE_SPEC(FComputerPuzzleUnitSpec)

void FComputerPuzzleUnitSpec::Define()
{
	BeforeEach([this]()
	{
		Widget = NewObject<UComputerWidget>();
		Widget->InitTest();
		Widget->SetTestNightNumber(1);
		Widget->SetTestSkipWorldDependentRewards(true);
		Widget->ShowHomeTest();
	});

	AfterEach([this]()
	{
		Widget = nullptr;
	});

	It("Opens and closes files by switching screens", [this]()
	{
		Widget->ShowEditorTest(EComputerFile::SumCpp);
		TestTrue("Editor visible after open", Widget->IsEditorVisibleTest());

		Widget->ShowHomeTest();
		TestTrue("Home visible after close", Widget->IsHomeVisibleTest());
	});

	It("Validates all core puzzle files", [this]()
	{
		Widget->ShowEditorTest(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		TestTrue("sum.cpp accepts correct answer", Widget->ValidateAnswersTest());

		Widget->ShowEditorTest(EComputerFile::SeventeenC);
		Widget->SetAnswerTextTest(0, TEXT("1"));
		Widget->SetAnswerTextTest(1, TEXT("0"));
		Widget->SetAnswerTextTest(2, TEXT("0"));
		Widget->SetAnswerTextTest(3, TEXT("0"));
		Widget->SetAnswerTextTest(4, TEXT("1"));
		TestTrue("Seventeen.c accepts correct bits", Widget->ValidateAnswersTest());

		Widget->ShowEditorTest(EComputerFile::PrimeCpp);
		Widget->SetAnswerTextTest(0, TEXT("n"));
		TestTrue("prime.cpp accepts correct answer", Widget->ValidateAnswersTest());
	});

	It("Rejects malformed Fib second answer", [this]()
	{
		Widget->SetTestNightNumber(2);
		Widget->ShowEditorTest(EComputerFile::FibCpp);
		Widget->SetAnswerTextTest(0, TEXT("drawer"));
		TestFalse("Night 2 riddle rejects wrong answer", Widget->ValidateAnswersTest());

		Widget->SetAnswerTextTest(0, TEXT("coffin"));
		TestTrue("Night 2 riddle accepts correct answer", Widget->ValidateAnswersTest());
	});

	It("Bypass is case-insensitive and trims spaces", [this]()
	{
		Widget->ShowEditorTest(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("  bypass  "));
		TestTrue("Bypass text is detected", Widget->CheckBypassTest());
		TestTrue("Bypass validates and advances", Widget->ValidateAnswersTest());
	});

	It("Submit button is only visible for current unsolved puzzle", [this]()
	{
		Widget->ShowEditorTest(EComputerFile::SeventeenC);
		TestFalse("Hidden on out-of-order puzzle", Widget->IsSubmitButtonVisibleTest());

		Widget->ShowEditorTest(EComputerFile::SumCpp);
		TestTrue("Visible on current puzzle", Widget->IsSubmitButtonVisibleTest());
		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		Widget->ValidateAnswersTest();
		TestFalse("Hidden after solving current puzzle", Widget->IsSubmitButtonVisibleTest());

		Widget->ShowEditorTest(EComputerFile::FibCpp);
		TestFalse("Maze step does not use a submit button", Widget->IsSubmitButtonVisibleTest());

		Widget->SetTestCurrentProgress(static_cast<int32>(EComputerFile::SeventeenC));
		Widget->ShowEditorTest(EComputerFile::SeventeenC);
		TestTrue("Visible once Seventeen.c is explicitly made current", Widget->IsSubmitButtonVisibleTest());
	});

	It("Completed puzzle hides answer boxes on revisit", [this]()
	{
		Widget->ShowEditorTest(EComputerFile::SumCpp);
		TestEqual("sum.cpp starts with one answer box", Widget->GetAnswerBoxCountTest(), 1);

		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		TestTrue("sum.cpp solved", Widget->ValidateAnswersTest());

		Widget->ShowEditorTest(EComputerFile::SumCpp);
		TestEqual("Completed sum.cpp has no answer boxes", Widget->GetAnswerBoxCountTest(), 0);
		TestFalse("Submit hidden for completed file", Widget->IsSubmitButtonVisibleTest());
	});

	It("OnAnswerValidated reports both failure and success", [this]()
	{
		TArray<bool> Results;
		Widget->OnAnswerValidated.AddLambda([&Results](bool bCorrect) { Results.Add(bCorrect); });

		Widget->ShowEditorTest(EComputerFile::SumCpp);
		Widget->SetAnswerTextTest(0, TEXT("wrong"));
		TestFalse("wrong answer returns false", Widget->ValidateAnswersTest());

		Widget->SetAnswerTextTest(0, TEXT("x+y"));
		TestTrue("correct answer returns true", Widget->ValidateAnswersTest());

		TestEqual("Two results are broadcast", Results.Num(), 2);
		TestFalse("First result is failure", Results[0]);
		TestTrue("Second result is success", Results[1]);
	});
}

#endif
