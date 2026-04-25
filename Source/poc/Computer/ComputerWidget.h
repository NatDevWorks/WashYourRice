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
class USoundBase;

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

	UPROPERTY(VisibleAnywhere, Category = Basic)
	bool bNight2WoodenBoardsRewardGranted = false;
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
    virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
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
	UPROPERTY() UButton* BypassButton = nullptr;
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
	UPROPERTY() TArray<UFileButtonWidget*> HomeFileButtons;
	bool bMazeModeActive = false;
	FMazeGame MazeGame;


	// night 1 binary stuff
	UPROPERTY() UTextBlock* NightObjectivePrompt = nullptr;
	UPROPERTY() UEditableTextBox* NightObjectiveInput = nullptr;
	UPROPERTY() UButton* NightObjectiveBypassButton = nullptr;
	UPROPERTY() UTextBlock* NightObjectiveFeedback = nullptr;
	UPROPERTY() UTextBlock* NightObjectiveCompletionText = nullptr;

	// How we track puzzle progression
	EComputerFile CurrentFile = EComputerFile::None;
	int32 CurrentProgress = 1;
#if WITH_DEV_AUTOMATION_TESTS
	int32 TestNightNumberOverride = 0;
	bool bTestSkipWorldDependentRewards = false;
#endif
	static constexpr int32 MaxPuzzleCount = static_cast<int32>(EComputerFile::SlideCpp);
	static constexpr int32 AllPuzzlesCompleteProgressValue = MaxPuzzleCount + 1;
	// Reward gating (persisted in UComputerSaveGame)
	bool bSumBatteryRewardGranted = false;
	// Tutorial reward gating for sum.cpp (tutorial reward is Cable)
	bool bTutorialCircuitRewardGranted = false;
	bool bNight2WoodenBoardsRewardGranted = false;
	bool bNight3RiceBowlRewardGranted = false;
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
	void BuildNight2MusicMemory(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight2Riddle(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight2TrapHallway(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight2RedLight(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight2Wordle(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight3Circuit(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight3Cube(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight3Frogger(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight3Asteroids(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildNight3FinalRiddle(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildHelloWorldPy(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildFibCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildSeventeenC(UVerticalBox* CodeVBox, bool bCompleted);
	void AddCodeLineWithFontSize(UVerticalBox* Parent, const FString& Code, int32 FontSize);
	void BuildPrimeCpp(UVerticalBox* CodeVBox, bool bCompleted);
	void BuildSlideCpp(UVerticalBox* CodeVBox, bool bCompleted);
	bool IsNight2MusicMemoryFile(EComputerFile File) const;
	bool IsNight2RiddleFile(EComputerFile File) const;
	bool IsNight2TrapHallwayFile(EComputerFile File) const;
	bool IsNight2RedLightFile(EComputerFile File) const;
	bool IsNight2WordleFile(EComputerFile File) const;
	bool IsNight3CircuitFile(EComputerFile File) const;
	bool IsNight3CubeFile(EComputerFile File) const;
	bool IsNight3FroggerFile(EComputerFile File) const;
	bool IsNight3AsteroidsFile(EComputerFile File) const;
	bool IsNight3FinalRiddleFile(EComputerFile File) const;
	int32 GetActiveNightNumberForComputer() const;
	void EnsureNight2MusicMemoryStateInitialized();
	void QueueNight2MusicMemoryInitialPlayback();
	void StartNight2MusicMemoryPlayback();
	void StopNight2MusicMemoryPlayback();
	void RefreshNight2MusicMemoryText();
	void UpdateNight2MusicMemoryButtonVisuals();
	void HighlightNight2MusicMemoryButton(int32 ButtonIndex, float HighlightDuration);
	void ClearNight2MusicMemoryHighlight();
	void PlayNight2MusicMemoryButtonSound(int32 ButtonIndex);
	void HandleNight2MusicMemoryButtonPressed(int32 ButtonIndex);
	void EvaluateNight2MusicMemoryInput();
	void EnsureNight2TrapHallwayStateInitialized();
	void ResetNight2TrapHallwayState(bool bResetElapsedTime);
	void TickNight2TrapHallway(float InDeltaTime);
	void RefreshNight2TrapHallwayText();
	void CompleteNight2TrapHallway();
	void EnsureNight2RedLightStateInitialized();
	void ResetNight2RedLightState(bool bResetElapsedTime);
	void TickNight2RedLight(float InDeltaTime);
	void RefreshNight2RedLightText();
	void CompleteNight2RedLight();
	void EnsureNight2WordleStateInitialized();
	void EnsureNight3CircuitStateInitialized();
	void EnsureNight3CubeStateInitialized();
	void EnsureNight3FroggerStateInitialized();
	void ResetNight3FroggerState(bool bResetDeathsAndLanes);
	void TickNight3Frogger(float InDeltaTime);
	void RefreshNight3FroggerText();
	void EnsureNight3AsteroidsStateInitialized();
	void ResetNight3AsteroidsState(bool bResetDestroyedCount);
	void TickNight3Asteroids(float InDeltaTime);
	void RefreshNight3AsteroidsBoard();
	void StartNewNight2WordleRound(bool bChooseDifferentWord);
	void RefreshNight2WordleBoard();
	void SubmitNight2WordleGuess(const FString& GuessText);
	void CompleteNight2Wordle();
	void CompleteNight3Circuit();
	void CompleteNight3Cube();
	void CompleteNight3Frogger();
	void CompleteNight3Asteroids();
	TArray<int32> EvaluateNight2WordleGuess(const FString& GuessText) const;
	bool IsNight2RedLightCurrentlyRed() const;
	FString SerializeMusicMemoryIndices(const TArray<int32>& InValues) const;
	FString SerializeNight2TrapHallwayState() const;
	void DeserializeNight2TrapHallwayState(const FString& InText);
	FString SerializeNight2RedLightState() const;
	void DeserializeNight2RedLightState(const FString& InText);
	FString SerializeNight2WordleState() const;
	void DeserializeNight2WordleState(const FString& InText);
	FString SerializeNight3CircuitState() const;
	FString SerializeNight3CubeState() const;
	FString SerializeNight3FroggerState() const;
	FString SerializeNight3AsteroidsState() const;
	void DeserializeNight3CircuitState(const FString& InText);
	void DeserializeNight3CubeState(const FString& InText);
	void DeserializeNight3FroggerState(const FString& InText);
	void DeserializeNight3AsteroidsState(const FString& InText);
	void RefreshNight3CircuitBoard();
	void RefreshNight3CubeBoard();
	void HandleNight3CircuitTileClicked(int32 TileIndex);
	void HandleNight3CubePieceClicked(int32 PieceIndex);
	void MoveNight3Frogger(int32 DeltaX, int32 DeltaRow);
	void HandleNight3AsteroidClicked(int32 AsteroidIndex);
	TArray<int32> DeserializeMusicMemoryIndices(const FString& InText) const;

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
    UFUNCTION() void OnBypassClicked();
    UFUNCTION() void OnSeventeenHintClicked();
	UFUNCTION() void OnSeventeenBoxTextChanged(const FText& Text);
	UFUNCTION() void OnNight2MusicMemoryReplayClicked();
	UFUNCTION() void OnNight2MusicMemoryClearClicked();
	UFUNCTION() void OnNight2MusicMemoryBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void OnNight2TrapHallwayBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void OnNight2RedLightBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void OnNight2WordleGuessCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void OnNight2WordleBypassCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	
	// Computer Interface
	void PopulateHomeButtons();
	UFUNCTION() void OnShutDownClicked();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnNightObjectiveCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void OnNightObjectiveBypassClicked();

public:
	static FLinearColor Hex(const FString& HexStr);
	FString GetFileName(EComputerFile File);
	void ShowEditor(EComputerFile FileToShow);

#if WITH_DEV_AUTOMATION_TESTS
	void InitTest();
	void ShowHomeTest();
	void ShowEditorTest(EComputerFile FileToShow);
	void SetTestNightNumber(int32 NightNumber);
	void SetTestCurrentProgress(int32 InProgress);
	void SetTestSkipWorldDependentRewards(bool bSkip);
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
	bool CanBypassCurrentPuzzle() const;
	void BypassCurrentPuzzle();

	// night objective codes
	void EnsureBinaryCodeArrayInitialized();
	FString GenerateRandom4BitCode() const;
	FString GetBinaryCodeForFile(EComputerFile File) const;
	FString EnsureBinaryCodeForFile(EComputerFile File);
	FString BuildExpectedBinaryString() const;
	void UpdateNightObjectiveFeedback(const FString& Msg, const FLinearColor& Color);
	void ShowNightObjectiveCompletionBanner(const FString& Msg);
	void HideNightObjectiveCompletionBanner();
	void RefreshNightObjectiveUIState();
	bool GrantNight3RiceBowlReward();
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


	UPROPERTY(EditDefaultsOnly, Category="Computer|Night2|Riddle", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UTexture2D> Night2RiddleImageTexture = nullptr;
	UPROPERTY() UTextBlock* Night2TrapHallwayStatusText = nullptr;
	UPROPERTY() UTextBlock* Night2TrapHallwayRenderText = nullptr;
	UPROPERTY() UEditableTextBox* Night2TrapHallwayBypassInput = nullptr;
	float Night2TrapHallwayPlayerX = 2.0f;
	float Night2TrapHallwayPlayerY = 0.0f;
	float Night2TrapHallwayVelocityY = 0.0f;
	float Night2TrapHallwayElapsed = 0.0f;
	int32 Night2TrapHallwayDeaths = 0;
	bool bNight2TrapHallwayInitialized = false;
	bool bNight2TrapHallwayMoveLeft = false;
	bool bNight2TrapHallwayMoveRight = false;

	UPROPERTY() UTextBlock* Night2RedLightStatusText = nullptr;
	UPROPERTY() UTextBlock* Night2RedLightRenderText = nullptr;
	UPROPERTY() UEditableTextBox* Night2RedLightBypassInput = nullptr;
	float Night2RedLightProgress = 0.0f;
	float Night2RedLightElapsed = 0.0f;
	float Night2RedLightPhaseElapsed = 0.0f;
	float Night2RedLightPhaseDuration = 2.5f;
	int32 Night2RedLightStrikes = 0;
	bool bNight2RedLightInitialized = false;
	bool bNight2RedLightIsMoving = false;
	bool bNight2RedLightPhaseIsRed = false;

	UPROPERTY() UTextBlock* Night2WordleStatusText = nullptr;
	UPROPERTY() UUniformGridPanel* Night2WordleGrid = nullptr;
	UPROPERTY() TArray<UBorder*> Night2WordleTileBorders;
	UPROPERTY() TArray<UTextBlock*> Night2WordleTileTexts;
	UPROPERTY() UEditableTextBox* Night2WordleGuessInput = nullptr;
	UPROPERTY() UEditableTextBox* Night2WordleBypassInput = nullptr;
	TArray<FString> Night2WordleGuesses;
	int32 Night2WordleCurrentWordIndex = INDEX_NONE;
	int32 Night2WordlePreviousWordIndex = INDEX_NONE;
	bool bNight2WordleInitialized = false;

	UPROPERTY(EditDefaultsOnly, Category="Computer|Night2|Music Memory", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<USoundBase>> Night2MusicMemorySounds;
	UPROPERTY() UUniformGridPanel* Night2MusicMemoryGrid = nullptr;
	UPROPERTY() TArray<UButton*> Night2MusicMemoryButtons;
	UPROPERTY() TArray<UTextBlock*> Night2MusicMemoryButtonTexts;
	UPROPERTY() UTextBlock* Night2MusicMemoryStatusText = nullptr;
	UPROPERTY() UTextBlock* Night2MusicMemoryInputText = nullptr;
	UPROPERTY() UButton* Night2MusicMemoryReplayButton = nullptr;
	UPROPERTY() UButton* Night2MusicMemoryClearButton = nullptr;
	UPROPERTY() UEditableTextBox* Night2MusicMemoryBypassInput = nullptr;
	TArray<int32> Night2MusicMemorySequence;
	TArray<int32> Night2MusicMemoryPlayerInput;
	TArray<FLinearColor> Night2MusicMemoryButtonBaseColors;
	FTimerHandle Night2MusicMemoryPlaybackTimerHandle;
	FTimerHandle Night2MusicMemoryHighlightTimerHandle;
	int32 Night2MusicMemoryPlaybackIndex = INDEX_NONE;
	int32 Night2MusicMemoryHighlightedIndex = INDEX_NONE;
	bool bNight2MusicMemoryInitialPlaybackQueued = false;
	bool bNight2MusicMemoryIsPlaying = false;

	UFUNCTION() void OnNight2MusicMemoryButton0();
	UFUNCTION() void OnNight2MusicMemoryButton1();
	UFUNCTION() void OnNight2MusicMemoryButton2();
	UFUNCTION() void OnNight2MusicMemoryButton3();
	UFUNCTION() void OnNight2MusicMemoryButton4();
	UFUNCTION() void OnNight2MusicMemoryButton5();
	UFUNCTION() void OnNight2MusicMemoryButton6();
	UFUNCTION() void OnNight2MusicMemoryButton7();
	UFUNCTION() void OnNight2MusicMemoryButton8();
	UFUNCTION() void OnNight3CircuitTile1();
	UFUNCTION() void OnNight3CircuitTile9();
	UFUNCTION() void OnNight3CircuitTile11();
	UFUNCTION() void OnNight3CubePiece0();
	UFUNCTION() void OnNight3CubePiece1();
	UFUNCTION() void OnNight3CubePiece2();
	UFUNCTION() void OnNight3CubePiece3();
	UFUNCTION() void OnNight3Asteroid0();
	UFUNCTION() void OnNight3Asteroid1();
	UFUNCTION() void OnNight3Asteroid2();
	UFUNCTION() void OnNight3Asteroid3();
	UFUNCTION() void OnNight3Asteroid4();
	UFUNCTION() void OnNight3Asteroid5();

	UPROPERTY() UTextBlock* Night3CircuitStatusText = nullptr;
	UPROPERTY() UUniformGridPanel* Night3CircuitGrid = nullptr;
	UPROPERTY() TArray<UButton*> Night3CircuitButtons;
	UPROPERTY() TArray<UBorder*> Night3CircuitBorders;
	UPROPERTY() TArray<UTextBlock*> Night3CircuitTexts;
	TArray<int32> Night3CircuitRotations;
	bool bNight3CircuitInitialized = false;

	UPROPERTY() UTextBlock* Night3CubeStatusText = nullptr;
	UPROPERTY() TArray<UCanvasPanel*> Night3CubePieceLayers;
	UPROPERTY() TArray<UButton*> Night3CubeRotateButtons;
	UPROPERTY() TArray<UTextBlock*> Night3CubeRotateButtonTexts;
	TArray<int32> Night3CubeRotations;
	bool bNight3CubeInitialized = false;

	UPROPERTY() UTextBlock* Night3FroggerStatusText = nullptr;
	UPROPERTY() UTextBlock* Night3FroggerRenderText = nullptr;
	float Night3FroggerPlayerX = 0.0f;
	int32 Night3FroggerPlayerRow = 0;
	int32 Night3FroggerDeaths = 0;
	TArray<float> Night3FroggerLaneOffsets;
	bool bNight3FroggerInitialized = false;

	UPROPERTY() UTextBlock* Night3AsteroidsStatusText = nullptr;
	UPROPERTY() UCanvasPanel* Night3AsteroidsCanvas = nullptr;
	UPROPERTY() TArray<UButton*> Night3AsteroidButtons;
	UPROPERTY() TArray<UTextBlock*> Night3AsteroidTexts;
	int32 Night3AsteroidsDestroyed = 0;
	TArray<float> Night3AsteroidXs;
	TArray<float> Night3AsteroidYs;
	TArray<float> Night3AsteroidSpeeds;
	TArray<float> Night3AsteroidSizes;
	TArray<float> Night3AsteroidAngles;
	TArray<float> Night3AsteroidSpinSpeeds;
	bool bNight3AsteroidsInitialized = false;
};
