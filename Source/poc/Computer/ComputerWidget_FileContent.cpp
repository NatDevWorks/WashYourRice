// ComputerWidget_FileContent.cpp
#include "ComputerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/SizeBox.h"

/* sum.cpp layout */
void UComputerWidget::BuildSumCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("sum.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));
    AddCodeLine(CodeVBox, TEXT("\tint x = 3;"));
    AddCodeLine(CodeVBox, TEXT("\tint y = 7;\n"));

    UHorizontalBox* AnswerLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(AnswerLine);
    AddCodeSegment(AnswerLine, TEXT("\tint answer = "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(AnswerLine, TEXT("x+y"));
    }
    else
    {
        UEditableTextBox* AnswerBox = AddAnswerBox(AnswerLine);
        AnswerBoxes.Add(AnswerBox);
    }
    AddCodeSegment(AnswerLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("\n\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}

/* helloworld.py layout (tutorial only) */
void UComputerWidget::BuildHelloWorldPy(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("helloworld.py")));

    AddCodeLine(CodeVBox, TEXT("# helloworld.py"));
    AddCodeLine(CodeVBox, TEXT(""));

    UHorizontalBox* PrintLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(PrintLine);
    AddCodeSegment(PrintLine, TEXT("print(\"hello "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(PrintLine, TEXT("world"));
    }
    else
    {
        UEditableTextBox* AnswerBox = AddAnswerBox(PrintLine);
        AnswerBoxes.Add(AnswerBox);
    }
    AddCodeSegment(PrintLine, TEXT("\")"));

    AddCodeLine(CodeVBox, TEXT(""));

    UTextBlock* HintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    HintText->SetText(FText::FromString(TEXT("Hint: check the file name")));
    FSlateFontInfo HintFont = HintText->GetFont();
    HintFont.Size = 20;
    HintText->SetFont(HintFont);
    HintText->SetColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.5f, 1.f));
    CodeVBox->AddChildToVerticalBox(HintText);
}

/* fib.cpp layout */
void UComputerWidget::BuildFibCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("fib.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("int fib(int n) {"));
    AddCodeLine(CodeVBox, TEXT("\tif (n<=1) return n;"));

    UHorizontalBox* ReturnLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(ReturnLine);
    AddCodeSegment(ReturnLine, TEXT("\treturn "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(ReturnLine, TEXT("fib(n-1)+fib(n-2)"));
    }
    else
    {
        UEditableTextBox* ReturnBox = AddAnswerBox(ReturnLine);
        AnswerBoxes.Add(ReturnBox);
    }
    AddCodeSegment(ReturnLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("}\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));

    UHorizontalBox* NLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(NLine);
    AddCodeSegment(NLine, TEXT("\tint n = "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(NLine, TEXT("5"));
    }
    else
    {
        UEditableTextBox* NBox = AddAnswerBox(NLine);
        AnswerBoxes.Add(NBox);
    }
    AddCodeSegment(NLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("\tcout << fib(n);"));
    AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}

/* Seventeen.c layout - hangman variant: seventeen in binary (10001), one answer box per digit */
void UComputerWidget::BuildSeventeenC(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("Seventeen.c")));

    const int32 AsciiFontSize = 28;
    AddCodeLineWithFontSize(CodeVBox, TEXT("  +---+"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |   |"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |   O"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |  /|\\"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |  / \\"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  +---+"), AsciiFontSize);

    AddCodeLine(CodeVBox, TEXT(""));
    AddCodeLine(CodeVBox, TEXT("Seventeen in binary:"));

    UHorizontalBox* AnswerRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(AnswerRow);

    const TCHAR* CorrectDigits[] = { TEXT("1"), TEXT("0"), TEXT("0"), TEXT("0"), TEXT("1") };
    for (int32 i = 0; i < 5; ++i)
    {
        UVerticalBox* BoxColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

        if (bCompleted)
        {
            UTextBlock* Digit = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
            Digit->SetText(FText::FromString(CorrectDigits[i]));
            Digit->SetJustification(ETextJustify::Center);
            FSlateFontInfo DigitFont = Digit->GetFont();
            DigitFont.Size = 24;
            Digit->SetFont(DigitFont);
            Digit->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
            USizeBox* DigitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
            DigitSize->SetMinDesiredWidth(60.f);
            DigitSize->AddChild(Digit);
            BoxColumn->AddChildToVerticalBox(DigitSize);
        }
        else
        {
            UEditableTextBox* Box = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
            Box->SetHintText(FText::FromString(TEXT("?")));
            Box->SetJustification(ETextJustify::Center);

            FEditableTextBoxStyle Style = Box->WidgetStyle;
            FSlateFontInfo FontInfo = Style.TextStyle.Font;
            FontInfo.Size = 24;
            Style.TextStyle.SetFont(FontInfo);
            Style.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
            Box->WidgetStyle = Style;
            Box->OnTextChanged.AddDynamic(this, &UComputerWidget::OnSeventeenBoxTextChanged);

            USizeBox* SizeWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
            SizeWrapper->SetMinDesiredWidth(60.f);
            SizeWrapper->AddChild(Box);
            BoxColumn->AddChildToVerticalBox(SizeWrapper);

            UTextBlock* FeedbackIcon = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
            FeedbackIcon->SetText(FText::FromString(TEXT("")));
            FeedbackIcon->SetJustification(ETextJustify::Center);
            FSlateFontInfo IconFont = FeedbackIcon->GetFont();
            IconFont.Size = 28;
            FeedbackIcon->SetFont(IconFont);
            FeedbackIcon->SetVisibility(ESlateVisibility::Hidden);
            UVerticalBoxSlot* IconSlot = BoxColumn->AddChildToVerticalBox(FeedbackIcon);
            IconSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));

            FeedbackIcons.Add(FeedbackIcon);
            AnswerBoxes.Add(Box);
        }

        UHorizontalBoxSlot* ColSlot = AnswerRow->AddChildToHorizontalBox(BoxColumn);
        ColSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        ColSlot->SetPadding(FMargin(4.f, 0.f, 4.f, 0.f));
    }

    UButton* HintButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SeventeenHintButton"));
    HintButton->SetBackgroundColor(FLinearColor(0.4f, 0.6f, 0.9f, 1.f));
    UTextBlock* HintLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HintLabel"));
    HintLabel->SetText(FText::FromString(TEXT("Hint")));
    FSlateFontInfo HintFont = HintLabel->GetFont();
    HintFont.Size = 16;
    HintLabel->SetFont(HintFont);
    HintLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    HintLabel->SetJustification(ETextJustify::Center);
    HintButton->AddChild(HintLabel);
    HintButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSeventeenHintClicked);
    CodeVBox->AddChildToVerticalBox(HintButton);
}

/* prime.cpp layout */
void UComputerWidget::BuildPrimeCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("prime.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("bool isPrime(int n) {"));
    AddCodeLine(CodeVBox, TEXT("\tif (n <= 1) return false;"));

    UHorizontalBox* ForLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(ForLine);
    AddCodeSegment(ForLine, TEXT("\tfor (int i=2; i < "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(ForLine, TEXT("n"));
    }
    else
    {
        UEditableTextBox* Box = AddAnswerBox(ForLine);
        AnswerBoxes.Add(Box);
    }
    AddCodeSegment(ForLine, TEXT("; i++) {"));
    AddCodeLine(CodeVBox, TEXT("\t\tif (n % i == 0) return false;"));
    AddCodeLine(CodeVBox, TEXT("\t}"));
    AddCodeLine(CodeVBox, TEXT("\treturn true;"));
    AddCodeLine(CodeVBox, TEXT("}\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));
    AddCodeLine(CodeVBox, TEXT("\tint num = 17;"));
    AddCodeLine(CodeVBox, TEXT("\tif (isPrime(num)) cout << \"Prime\";"));
    AddCodeLine(CodeVBox, TEXT("\telse cout << \"Not Prime\";"));
    AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}
