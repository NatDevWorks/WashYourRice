#include "RadarWidget.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"

void URadarWidget::NativeConstruct()
{
    Super::NativeConstruct();

    TargetFreq = FMath::FRand();
    CurrentFreq = 0.5f;
    if (TunerSlider) { TunerSlider->SetValue(CurrentFreq); TunerSlider->OnValueChanged.AddDynamic(this, &URadarWidget::OnSliderChanged); }
    if (SubmitButton) { SubmitButton->OnClicked.AddDynamic(this, &URadarWidget::OnSubmit); }
    if (AnswerBox) { AnswerBox->SetText(FText::GetEmpty()); }

    bLocked = false;
    SetFreqLabel();
    BuildRandomRow();
    StartGarbleTimer(MaxInterval);
}

void URadarWidget::NativeDestruct()
{
    StopGarbleTimer();
    Super::NativeDestruct();
}

void URadarWidget::StartGarbleTimer(float Interval)
{
    StopGarbleTimer();
    if (!bLocked)
    {
        GetWorld()->GetTimerManager().SetTimer(GarbleTimer, this, &URadarWidget::TickGarble, Interval, true);
    }
}

void URadarWidget::StopGarbleTimer()
{
    GetWorld()->GetTimerManager().ClearTimer(GarbleTimer);
}

void URadarWidget::TickGarble()
{
    if (bLocked) return;
    BuildRandomRow();
}

void URadarWidget::SetFreqLabel()
{
    if (FreqText)
    {
        FreqText->SetText(FText::FromString(FString::Printf(TEXT("freq: %.3f"), CurrentFreq)));
    }
}

FString URadarWidget::RandBits(int32 Count) const
{
    FString S; S.Reserve(Count);
    for (int32 i=0;i<Count;++i) S.AppendChar(FMath::RandBool() ? TEXT('1') : TEXT('0'));
    return S;
}

void URadarWidget::BuildRandomRow()
{
    if (!LeftText || !RightText || !HighlightText) return;

    const int32 mid = TotalLen/2;
    const int32 leftLen = mid - (CodeLen/2);
    const int32 rightLen = TotalLen - leftLen - CodeLen;

    FString left = RandBits(leftLen);
    FString code = RandBits(CodeLen);
    FString right = RandBits(rightLen);

    LeftText->SetText(FText::FromString(left));
    HighlightText->SetText(FText::FromString(code));
    RightText->SetText(FText::FromString(right));
}

void URadarWidget::BuildLockedRow()
{
    if (!LeftText || !RightText || !HighlightText) return;

    const int32 mid = TotalLen/2;
    const int32 leftLen = mid - (CodeLen/2);
    const int32 rightLen = TotalLen - leftLen - CodeLen;

    FString left = RandBits(leftLen);
    FString right = RandBits(rightLen);

    LeftText->SetText(FText::FromString(left));
    HighlightText->SetText(FText::FromString(LockedCode));
    RightText->SetText(FText::FromString(right));
}

void URadarWidget::OnSliderChanged(float Val)
{
    CurrentFreq = Val;
    SetFreqLabel();

    const float diff = FMath::Abs(CurrentFreq - TargetFreq);
    const float t = FMath::Clamp(diff / 0.5f, 0.f, 1.f);
    const float interval = FMath::Lerp(MinInterval, MaxInterval, t);

    if (!bLocked)
    {
        StartGarbleTimer(interval);
        if (diff <= LockThresh)
        {
            bLocked = true;
            StopGarbleTimer();
            LockedCode = RandBits(CodeLen);
            BuildLockedRow();
        }
    }
}

void URadarWidget::OnSubmit()
{
    if (!AnswerBox) return;
    FString in = AnswerBox->GetText().ToString();
    in.TrimStartAndEndInline();
    in = in.Replace(TEXT(" "), TEXT(""));
    const bool ok = (bLocked && in.Len()==CodeLen && in == LockedCode);
    if (ok)
    {
        OnClosed.Broadcast();
    }
    else
    {
        ResetPuzzle();
    }
}

void URadarWidget::ResetPuzzle()
{
    bLocked = false;
    TargetFreq = FMath::FRand();
    LockedCode.Empty();
    if (AnswerBox) AnswerBox->SetText(FText::GetEmpty());
    BuildRandomRow();
    StartGarbleTimer(MaxInterval);
}
