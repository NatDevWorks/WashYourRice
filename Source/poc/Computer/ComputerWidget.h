// ComputerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/SaveGame.h"
#include "ComputerWidget.generated.h"


class UCanvasPanel;
class UWidgetSwitcher;
class UButton;
class UTextBlock;
class UImage;
class UBorder;
class UVerticalBox;
class UHorizontalBox;
class UScrollBox;
class USizeBox;
class UEditableTextBox;
class UFileButtonWidget;

UENUM()
enum class EComputerFile : uint8
{
    None,	// Could be used for "Tutorial Puzzle" on new games -Allan
    SumCpp,
    FibCpp,
	FactCpp,
	PrimeCpp
};

// Computer Save Game Class
UCLASS()
class POC_API UComputerSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = Basic)
	int32 PuzzleProgress = 1;	// Puzzle Progress
	// Rewards
	UPROPERTY(VisibleAnywhere, Category = Basic)
	bool bSumBatteryRewardGranted = false;
	// Tutorial-only reward gating for the first puzzle (sum.cpp). Tutorial reward is Cable.
	UPROPERTY(VisibleAnywhere, Category = Basic)
	bool bTutorialCircuitRewardGranted = false;
};

UCLASS()
class POC_API UComputerWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UComputerWidget(const FObjectInitializer& ObjectInitializer);
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
    UFUNCTION(BlueprintCallable)
    void CloseComputer();
	TArray<UTextBlock*> FeedbackIcons;

	DECLARE_MULTICAST_DELEGATE(FOnComputerClosed);
	FOnComputerClosed OnComputerClosed;

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnPuzzleCompleted, EComputerFile);
	FOnPuzzleCompleted OnPuzzleCompleted;

	DECLARE_MULTICAST_DELEGATE(FOnAllPuzzlesCompleted);
	FOnAllPuzzlesCompleted OnAllPuzzlesCompleted;

	/** Broadcast when user submits answers: true = all correct, false = at least one wrong. Used for sanity feedback. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnAnswerValidated, bool);
	FOnAnswerValidated OnAnswerValidated;


private:
	// Computer Color Scheme
    FLinearColor ColorBg;        // #045c8f
    FLinearColor ColorPanel;     // #698aaf
    FLinearColor ColorLight;     // #f1f1f1
    FLinearColor ColorAccent;    // #f0b8b8
	FLinearColor ColorAnswerBoxText;

    UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
    UPROPERTY() UImage* BackgroundImage = nullptr;
    UPROPERTY() UWidgetSwitcher* ScreenSwitcher = nullptr;
    UPROPERTY() UCanvasPanel* HomeScreen = nullptr;
    UPROPERTY() UCanvasPanel* EditorScreen = nullptr;
    UPROPERTY() USizeBox* EditorSizeBox = nullptr;
    UPROPERTY() UBorder* EditorPanelBorder = nullptr;
    UPROPERTY() UHorizontalBox* TitleBar = nullptr;
    UPROPERTY() UTextBlock* FileTitleText = nullptr;
    UPROPERTY() UButton* ExitButton = nullptr;
    UPROPERTY() UScrollBox* CodeScroll = nullptr;
    UPROPERTY() UBorder* CodeBgBorder = nullptr;
    UPROPERTY() UTextBlock* FileBodyText = nullptr;
    UPROPERTY() TArray<UEditableTextBox*> AnswerBoxes;
    UPROPERTY() UTextBlock* FeedbackText = nullptr;
    UPROPERTY() UButton* CheckAnswerButton = nullptr;
	UPROPERTY() UButton* ShutDownButton = nullptr;
	UPROPERTY() UButton* ResetButton = nullptr;
	UPROPERTY() UTextBlock* ProgressText = nullptr;

	// How we track puzzle progression
	EComputerFile CurrentFile = EComputerFile::None;
	int32 CurrentProgress = 1;
	static constexpr int32 MaxPuzzleCount = static_cast<int32>(EComputerFile::PrimeCpp);
	// Reward gating (persisted in UComputerSaveGame)
	bool bSumBatteryRewardGranted = false;
	// Tutorial reward gating for sum.cpp (tutorial reward is Cable)
	bool bTutorialCircuitRewardGranted = false;
    void BuildHomeScreen();
    void BuildEditorScreen();
    void ShowHome();
    void LoadFile(EComputerFile FileToShow);

    void AddCorrectAnswerSegment(UHorizontalBox* Parent, const FString& AnswerText);

    // Per-File Build Functions
    void BuildSumCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildFibCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildFactCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildPrimeCpp(UVerticalBox* CodeVBox, bool bCompleted);

    void AddCodeLine(UVerticalBox* Parent, const FString& Code);
    void AddCodeSegment(UHorizontalBox* Parent, const FString& Code);
    UEditableTextBox* AddAnswerBox(UHorizontalBox* Parent);
    
    bool ValidateAnswers();
    void ShowFeedback(bool bCorrect, const TArray<bool>& BoxResults);
    void UpdateSubmitButtonVisibility();

    UFUNCTION() void OnExitClicked();
    UFUNCTION() void OnCheckAnswerClicked();
	
	// Computer Interface
	void PopulateHomeButtons();
	UFUNCTION() void OnShutDownClicked();
	UFUNCTION() void OnResetClicked();

public:
	static FLinearColor Hex(const FString& HexStr);
	FString GetFileName(EComputerFile File);
	void ShowEditor(EComputerFile FileToShow);

#if WITH_DEV_AUTOMATION_TESTS
	void InitTest();
	void ShowHomeTest();
	bool IsEditorVisibleTest() const;
	bool IsHomeVisibleTest() const;
	FString GetDisplayedFileNameTest() const;
	int32 GetAnswerBoxCountTest() const;
	void SetAnswerTextTest(int32 Index, const FString& Text);
	bool ValidateAnswersTest();
	bool CheckBypassTest() const;
	/** True when the submit button is visible (current file is the next puzzle to solve). */
	bool IsSubmitButtonVisibleTest() const;
#endif

private:
	// Progress
	void SaveProgress();
	bool CheckBypass() const;
};
