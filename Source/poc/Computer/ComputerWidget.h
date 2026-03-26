// ComputerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/SaveGame.h"
#include "ComputerTypes.h"
#include "Types/SlateEnums.h"
#include "../Screens/MazeGame.h"
#include "ComputerWidget.generated.h"


class UCanvasPanel;
class UCanvasPanelSlot;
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
class UUniformGridPanel;
class UTexture2D;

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
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
    UFUNCTION(BlueprintCallable)
    void CloseComputer();
	
	UFUNCTION(BlueprintCallable)
	void PersistRuntimeState();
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

	/** If set, used as the computer background; otherwise solid ColorBg. Defaults to /Game/Images/desktop when not set. */
	UPROPERTY(EditDefaultsOnly, Category = "Computer|Appearance")
	TObjectPtr<UTexture2D> BackgroundTexture = nullptr;

	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
    UPROPERTY() UImage* BackgroundImage = nullptr;
    UPROPERTY() UWidgetSwitcher* ScreenSwitcher = nullptr;
    UPROPERTY() UCanvasPanel* HomeScreen = nullptr;
    UPROPERTY() UCanvasPanel* EditorScreen = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* EditorCanvasSlot = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* NotepadCanvasSlot = nullptr;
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
	UPROPERTY() UTextBlock* MazeRenderText = nullptr;
	UPROPERTY() UBorder* TutorialOverlayBorder = nullptr;
	UPROPERTY() UTextBlock* TutorialOverlayText = nullptr;
	
	UPROPERTY() USizeBox* NotepadSizeBox = nullptr;
	UPROPERTY() UBorder* NotepadBorder = nullptr;
	UPROPERTY() UTextBlock* NotepadTitleText = nullptr;
	UPROPERTY() UTextBlock* NotepadBodyText = nullptr;
	UPROPERTY() USizeBox* HomeFileListSizeBox = nullptr;
	UPROPERTY() UScrollBox* HomeFileScrollBox = nullptr;
	UPROPERTY() UVerticalBox* HomeFileListBox = nullptr;
	UPROPERTY() UVerticalBox* ObjectiveBox = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* HomeFileListCanvasSlot = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* ObjectiveBoxCanvasSlot = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* ProgressTextCanvasSlot = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* BottomBarCanvasSlot = nullptr;
	UPROPERTY(Transient) UCanvasPanelSlot* CompletionBannerCanvasSlot = nullptr;
	UPROPERTY() TArray<UFileButtonWidget*> HomeFileButtons;
	bool bMazeModeActive = false;
	FMazeGame MazeGame;


	// night 1 binary stuff
	UPROPERTY() UTextBlock* NightObjectivePrompt = nullptr;
	UPROPERTY() UEditableTextBox* NightObjectiveInput = nullptr;
	UPROPERTY() UTextBlock* NightObjectiveFeedback = nullptr;
	UPROPERTY() UTextBlock* NightObjectiveCompletionText = nullptr;

	// How we track puzzle progression
	EComputerFile CurrentFile = EComputerFile::None;
	int32 CurrentProgress = 1;
	static constexpr int32 MaxPuzzleCount = static_cast<int32>(EComputerFile::SlideCpp);
	static constexpr int32 AllPuzzlesCompleteProgressValue = MaxPuzzleCount + 1;
	// Reward gating (persisted in UComputerSaveGame)
	bool bSumBatteryRewardGranted = false;
	// Tutorial reward gating for sum.cpp (tutorial reward is Cable)
	bool bTutorialCircuitRewardGranted = false;
	bool bIsTutorialMode = false;
    void BuildHomeScreen();
    void BuildEditorScreen();
	void BuildNotepadPanel();
	void UpdateResponsiveLayout(bool bForce = false);
    void ShowHome();
    void LoadFile(EComputerFile FileToShow);

    void AddCorrectAnswerSegment(UHorizontalBox* Parent, const FString& AnswerText);

    // Per-File Build Functions
    void BuildSumCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildHelloWorldPy(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildFibCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildSeventeenC(UVerticalBox* CodeVBox, bool bCompleted);
	void AddCodeLineWithFontSize(UVerticalBox* Parent, const FString& Code, int32 FontSize);
	void BuildPrimeCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildSlideCpp(UVerticalBox* CodeVBox, bool bCompleted);

    void AddCodeLine(UVerticalBox* Parent, const FString& Code);
    void AddCodeSegment(UHorizontalBox* Parent, const FString& Code);
    UEditableTextBox* AddAnswerBox(UHorizontalBox* Parent);
	
	void EnterMazeMode();
	void ExitMazeMode();
	void UpdateMazeRender();
    
    bool ValidateAnswers();
    void ShowFeedback(bool bCorrect, const TArray<bool>& BoxResults);
    void UpdateSubmitButtonVisibility();

    UFUNCTION() void OnExitClicked();
    UFUNCTION() void OnCheckAnswerClicked();
    UFUNCTION() void OnSeventeenHintClicked();
	UFUNCTION() void OnSeventeenBoxTextChanged(const FText& Text);
	
	// Computer Interface
	void PopulateHomeButtons();
	UFUNCTION() void OnShutDownClicked();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnNightObjectiveCommitted(const FText& Text, ETextCommit::Type CommitMethod);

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

	// night objective codes
	void EnsureBinaryCodeArrayInitialized();
	FString GenerateRandom4BitCode() const;
	FString GetBinaryCodeForFile(EComputerFile File) const;
	FString EnsureBinaryCodeForFile(EComputerFile File);
	FString BuildExpectedBinaryString() const;
	void UpdateNightObjectiveFeedback(const FString& Msg, const FLinearColor& Color);
	void ShowNightObjectiveCompletionBanner(const FString& Msg);
	void HideNightObjectiveCompletionBanner();
	void CompleteNightFromComputerObjective();

	FVector2D LastViewportSize = FVector2D::ZeroVector;
	float LastViewportScale = -1.0f;
	void ShowTutorialOverlay(const FString& Msg);
	void HideTutorialOverlay();

	// runtime UI persistence
	void CacheCurrentEditorInputsToSubsystem();
	void RestoreCachedInputsForFile(EComputerFile FileToShow);
	void SetLastScreenHomeInSubsystem();
	void SetLastScreenEditorInSubsystem(EComputerFile FileToShow);

	// sliding puzzle
	static constexpr int32 SlidingEmptyTileId = 8;
	UPROPERTY(EditDefaultsOnly, Category="Computer|Sliding Puzzle", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UTexture2D>> SlidingTileTextures;
	UPROPERTY(EditDefaultsOnly, Category="Computer|Sliding Puzzle", meta=(AllowPrivateAccess="true"))
	bool bUseSlidingTileTextures = false;

	UPROPERTY() UUniformGridPanel* SlidingGrid = nullptr;
	UPROPERTY() TArray<UButton*> SlidingButtons;
	UPROPERTY() TArray<UBorder*> SlidingTileBorders;
	UPROPERTY() TArray<UTextBlock*> SlidingTileLabels;
	TArray<int32> SlidingTileOrder;
	int32 SlidingEmptyIndex = 8;
	
	TMap<int32, int32> SlidingTileLastChoiceDir;
	
	UPROPERTY() UEditableTextBox* SlideBypassInput = nullptr;

	void EnsureSlidingStateInitialized();
	void ScrambleSlidingPuzzle(int32 NumMoves);
	bool IsSlidingPuzzleSolved() const;
	void UpdateSlidingPuzzleVisuals(bool bInteractable);
	void HandleSlideTileClicked(int32 ClickedIndex);
	void CacheSlidingStateToSubsystem();
	FLinearColor GetSlidingTileColor(int32 TileId) const;

	UFUNCTION() void OnSlideBypassCommitted(const FText& Text, ETextCommit::Type CommitType);

	UFUNCTION() void OnSlideTile0();
	UFUNCTION() void OnSlideTile1();
	UFUNCTION() void OnSlideTile2();
	UFUNCTION() void OnSlideTile3();
	UFUNCTION() void OnSlideTile4();
	UFUNCTION() void OnSlideTile5();
	UFUNCTION() void OnSlideTile6();
	UFUNCTION() void OnSlideTile7();
	UFUNCTION() void OnSlideTile8();
	UFUNCTION() void OnSlideShuffleClicked();
	UPROPERTY() UButton* SlideShuffleButton = nullptr;
};