#include "RadarWidget.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "poc/UI/UIResponsiveUtils.h"
#include "poc/Audio/PocAudioUtils.h"

void URadarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	TargetFreq = Round2(FMath::FRand());
	CurrentFreq = Round2(0.50f);
	GarbleAccum = 0.f;

	if (TunerSlider)
	{
		TunerSlider->SetValue(CurrentFreq);
		TunerSlider->OnValueChanged.AddDynamic(this, &URadarWidget::OnSliderChanged);
	}
	if (SubmitButton)
	{
		SubmitButton->OnClicked.RemoveDynamic(this, &URadarWidget::OnSubmit);
		SubmitButton->OnClicked.AddDynamic(this, &URadarWidget::OnSubmit);
	}
	if (BypassButton)
	{
		BypassButton->OnClicked.RemoveDynamic(this, &URadarWidget::OnBypassClicked);
		BypassButton->OnClicked.AddDynamic(this, &URadarWidget::OnBypassClicked);
	}
	if (AnswerBox)
	{
		AnswerBox->SetText(FText::GetEmpty());
	}

	bLocked = false;
	SetFreqLabel();
	BuildRandomRow();
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.42f, 1.0f, 0.45f, 220.f, 900.f, 18, true);

	if (RadarBeepSound && !PocAudioUtils::IsMasterVolumeMuted())
	{
		AudioComp = UGameplayStatics::SpawnSound2D(GetWorld(), RadarBeepSound, PocAudioUtils::ScaleByMasterVolume(1.0f));
	}
}

void URadarWidget::NativeDestruct()
{
	if (AudioComp)
	{
		AudioComp->Stop();
	}

	Super::NativeDestruct();
}

void URadarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.42f, 1.0f, 0.45f, 220.f, 900.f, 18);

	if (bLocked)
		return;
	
	const float Diff = FMath::Abs(CurrentFreq - TargetFreq);
	
	if (Diff <= LockThresh)
	{
		bLocked = true;
		LockedCode = RandBits(CodeLen);
		BuildLockedRow();
		return;
	}

	const float t = FMath::Clamp(Diff / SlowRadius, 0.f, 1.f);
	const float s = FMath::SmoothStep(0.f, 1.f, t);
	const float Interval = FMath::Lerp(MinInterval, MaxInterval, 1.f - s);

	GarbleAccum += InDeltaTime;
	if (GarbleAccum >= Interval)
	{
		GarbleAccum -= Interval;
		BuildRandomRow();
	}
}

void URadarWidget::SetFreqLabel()
{
	if (!FreqText) return;

	FString Label = FString::Printf(TEXT("freq: %.2f"), CurrentFreq);

	if (bLocked)
	{
		Label += TEXT("   [LOCKED]");
	}
	else
	{
		const float SignedDiff = TargetFreq - CurrentFreq;
		if (SignedDiff > LockThresh)
		{
			Label += TEXT("   >>> slide right >>>");
		}
		else if (SignedDiff < -LockThresh)
		{
			Label += TEXT("   <<< slide left <<<");
		}
	}

	FreqText->SetText(FText::FromString(Label));
}

FString URadarWidget::RandBits(int32 Count) const
{
	FString S; S.Reserve(Count);
	for (int32 i = 0; i < Count; ++i) S.AppendChar(FMath::RandBool() ? TEXT('1') : TEXT('0'));
	return S;
}

void URadarWidget::BuildRandomRow()
{
	if (!LeftText || !RightText || !HighlightText) return;

	const int32 mid = TotalLen / 2;
	const int32 leftLen = mid - (CodeLen / 2);
	const int32 rightLen = TotalLen - leftLen - CodeLen;

	const FString left = RandBits(leftLen);
	const FString code = RandBits(CodeLen);
	const FString right = RandBits(rightLen);

	LeftText->SetText(FText::FromString(left));
	HighlightText->SetText(FText::FromString(code));
	RightText->SetText(FText::FromString(right));
}

void URadarWidget::BuildLockedRow()
{
	if (!LeftText || !RightText || !HighlightText) return;

	const int32 mid = TotalLen / 2;
	const int32 leftLen = mid - (CodeLen / 2);
	const int32 rightLen = TotalLen - leftLen - CodeLen;

	const FString left = RandBits(leftLen);
	const FString right = RandBits(rightLen);

	LeftText->SetText(FText::FromString(left));
	HighlightText->SetText(FText::FromString(LockedCode));
	RightText->SetText(FText::FromString(right));
}

void URadarWidget::OnSliderChanged(float Val)
{
	CurrentFreq = Round2(Val);
	SetFreqLabel();

	if (bLocked)
	{
		const float Diff = FMath::Abs(CurrentFreq - TargetFreq);
		if (Diff > LockThresh)
		{
			bLocked = false;
			LockedCode.Empty();
			GarbleAccum = 0.f;
		}
	}
}

void URadarWidget::OnSubmit()
{
	if (!AnswerBox) return;

	FString in = AnswerBox->GetText().ToString();
	in.TrimStartAndEndInline();
	in = in.Replace(TEXT(" "), TEXT(""));

	const bool ok = (bLocked && in.Len() == CodeLen && in == LockedCode);
	if (ok)
	{
		if (AudioComp)
		{
			AudioComp->Stop();
		}

		OnClosed.Broadcast();
	}
	else
	{
		ResetPuzzle();
	}
}

void URadarWidget::OnBypassClicked()
{
	if (AudioComp)
	{
		AudioComp->Stop();
	}

	OnClosed.Broadcast();
}

void URadarWidget::ResetPuzzle()
{
	bLocked = false;
	TargetFreq = Round2(FMath::FRand());
	LockedCode.Empty();
	GarbleAccum = 0.f;
	if (AnswerBox) AnswerBox->SetText(FText::GetEmpty());
	BuildRandomRow();
	SetFreqLabel();
}