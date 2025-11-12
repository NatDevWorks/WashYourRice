// ComputerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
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

UENUM()
enum class EComputerFile : uint8
{
    None,
    SumCpp,
    FibCpp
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

private:
    FLinearColor ColorBg;        // #045c8f
    FLinearColor ColorPanel;     // #698aaf
    FLinearColor ColorLight;     // #f1f1f1
    FLinearColor ColorAccent;    // #f0b8b8

    UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
    UPROPERTY() UImage* BackgroundImage = nullptr;
    UPROPERTY() UWidgetSwitcher* ScreenSwitcher = nullptr;
    UPROPERTY() UCanvasPanel* HomeScreen = nullptr;
    UPROPERTY() UButton* OpenSumButton = nullptr;
    UPROPERTY() UButton* OpenFibButton = nullptr;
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

    EComputerFile CurrentFile = EComputerFile::None;

private:
    void BuildHomeScreen();
    void BuildEditorScreen();
    void ShowHome();
    void ShowEditor(EComputerFile FileToShow);
    void LoadFile(EComputerFile FileToShow);
    
    void AddCodeLine(UVerticalBox* Parent, const FString& Code);
    void AddCodeSegment(UHorizontalBox* Parent, const FString& Code);
    UEditableTextBox* AddAnswerBox(UHorizontalBox* Parent);
    
    bool ValidateAnswers();
    void ShowFeedback(bool bCorrect);
    
    UFUNCTION() void OnOpenSumClicked();
    UFUNCTION() void OnOpenFibClicked();
    UFUNCTION() void OnExitClicked();
    UFUNCTION() void OnCheckAnswerClicked();
    
    static FLinearColor Hex(const FString& HexStr);
};