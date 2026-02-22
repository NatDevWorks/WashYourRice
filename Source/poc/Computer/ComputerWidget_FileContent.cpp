// ComputerWidget_FileContent.cpp
#include "ComputerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
// #include "Components/EditableTextBox.h"      unused?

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

/* fact.cpp layout */
void UComputerWidget::BuildFactCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("fact.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("int fact(int n) {"));
    AddCodeLine(CodeVBox, TEXT("\tif ( n <= 1 ) return 1;"));

    UHorizontalBox* ReturnLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(ReturnLine);
    AddCodeSegment(ReturnLine, TEXT("\treturn "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(ReturnLine, TEXT("n*fact(n-1)"));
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
        AddCorrectAnswerSegment(NLine, TEXT("3"));
    }
    else
    {
        UEditableTextBox* NBox = AddAnswerBox(NLine);
        AnswerBoxes.Add(NBox);
    }
    AddCodeSegment(NLine, TEXT(";"));
    AddCodeLine(CodeVBox, TEXT("\tcout << fact(n);"));
    AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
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
