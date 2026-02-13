#include "ElapsedTimeCounter.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"

TSharedRef<SWidget> UNightClockOverlayWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	ClockText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ClockText"));
	ClockText->SetText(FText::FromString(TEXT("12:00 AM")));
	ClockText->SetJustification(ETextJustify::Right);
	ClockText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 1.0f, 0.90f, 1.0f)));
	ClockText->SetShadowOffset(FVector2D(1.5f, 1.5f));
	ClockText->SetShadowColorAndOpacity(FLinearColor::Black);

	FSlateFontInfo Font = ClockText->GetFont();
	Font.Size = 30;
	ClockText->SetFont(Font);

	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(ClockText);
	CanvasSlot->SetAnchors(FAnchors(1.f, 0.f, 1.f, 0.f));
	CanvasSlot->SetAlignment(FVector2D(1.f, 0.f));
	CanvasSlot->SetAutoSize(true);
	CanvasSlot->SetPosition(FVector2D(-28.f, 22.f));

	return Super::RebuildWidget();
}

void UNightClockOverlayWidget::SetClockText(const FString& InClockText)
{
	if (ClockText)
	{
		ClockText->SetText(FText::FromString(InClockText));
	}
}

void UElapsedTimeCounter::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ResetCounter(false);
	if (AutoStart && bEnabledForNight)
	{
		StartCounter();
	}

	if (bEnabledForNight && ShowClockOverlay)
	{
		EnsureClockOverlayWidget();
		UpdateClockOverlayText();
	}
	else
	{
		RemoveClockOverlayWidget();
	}
}

void UElapsedTimeCounter::Deinitialize()
{
	PauseCounter();
	RemoveClockOverlayWidget();
	Super::Deinitialize();
}

bool UElapsedTimeCounter::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UElapsedTimeCounter::Tick(float DeltaSeconds)
{
	if (!bEnabledForNight)
	{
		RemoveClockOverlayWidget();
		return;
	}

	if (ShowClockOverlay)
	{
		EnsureClockOverlayWidget();
	}
	else
	{
		RemoveClockOverlayWidget();
	}

	if (!Running || Completed || NightLengthSeconds <= KINDA_SMALL_NUMBER)
	{
		UpdateClockOverlayText();
		return;
	}

	ElapsedSeconds = FMath::Clamp(ElapsedSeconds + DeltaSeconds, 0.f, NightLengthSeconds);
	BroadcastUpdate();

	if (ElapsedSeconds >= NightLengthSeconds)
	{
		HandleNightCompleted();
	}
}

TStatId UElapsedTimeCounter::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UElapsedTimeCounter, STATGROUP_Tickables);
}

bool UElapsedTimeCounter::IsTickable() const
{
	return true;
}

void UElapsedTimeCounter::SetEnabledForNight(bool bEnable, bool bReset)
{
	if (bEnabledForNight == bEnable)
	{
		if (bReset && bEnabledForNight)
		{
			ResetCounter(false);
		}
		return;
	}

	bEnabledForNight = bEnable;

	if (!bEnabledForNight)
	{
		StopCounter();
		RemoveClockOverlayWidget();
		return;
	}

	// Enabled
	Completed = false;
	LastHourIndex = INDEX_NONE;
	if (bReset)
	{
		ResetCounter(false);
	}

	if (ShowClockOverlay)
	{
		EnsureClockOverlayWidget();
		UpdateClockOverlayText();
	}
}

void UElapsedTimeCounter::StopCounter()
{
	Running = false;
	Completed = false;
}

void UElapsedTimeCounter::StartCounter()
{
	if (!bEnabledForNight)
	{
		return;
	}

	Completed = false;
	Running = true;
	BroadcastUpdate();
}

void UElapsedTimeCounter::PauseCounter()
{
	Running = false;
}

void UElapsedTimeCounter::ResumeCounter()
{
	if (!bEnabledForNight)
	{
		return;
	}

	if (!Completed)
	{
		Running = true;
	}
}

void UElapsedTimeCounter::ResetCounter(bool StartAfterReset)
{
	ElapsedSeconds = 0.f;
	Completed = false;
	Running = StartAfterReset && bEnabledForNight;
	LastHourIndex = INDEX_NONE;
	BroadcastUpdate();
}

void UElapsedTimeCounter::AddElapsedSeconds(float SecondsToAdd)
{
	if (FMath::IsNearlyZero(SecondsToAdd))
	{
		return;
	}

	ElapsedSeconds = FMath::Clamp(ElapsedSeconds + SecondsToAdd, 0.f, NightLengthSeconds);
	BroadcastUpdate();

	if (ElapsedSeconds >= NightLengthSeconds)
	{
		HandleNightCompleted();
	}
}

void UElapsedTimeCounter::AddInGameMinutes(float InGameMinutes)
{
	AddElapsedSeconds(InGameMinutesToRealTime(InGameMinutes));
}

float UElapsedTimeCounter::InGameMinutesToRealTime(float InGameMinutes) const
{
	if (NightLengthSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	const int32 SafeHours = FMath::Max(1, NightEndHour);
	const float TotalInGameMinutes = static_cast<float>(SafeHours * 60);
	if (TotalInGameMinutes <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	return InGameMinutes * (NightLengthSeconds / TotalInGameMinutes);
}

float UElapsedTimeCounter::GetProgress() const
{
	if (NightLengthSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	return FMath::Clamp(ElapsedSeconds / NightLengthSeconds, 0.f, 1.f);
}

float UElapsedTimeCounter::GetRemainingSeconds() const
{
	return FMath::Max(0.f, NightLengthSeconds - ElapsedSeconds);
}

int32 UElapsedTimeCounter::GetCurrentHourIndex() const
{
	return ResolveHourIndex(ElapsedSeconds);
}

void UElapsedTimeCounter::GetCurrentClockTime(int32& OutHour24, int32& OutMinute) const
{
	const int32 SafeHours = FMath::Max(1, NightEndHour);
	const int32 TotalNightMinutes = SafeHours * 60;

	int32 PassedMinutes = FMath::Clamp(
		FMath::FloorToInt(GetProgress() * static_cast<float>(TotalNightMinutes)),
		0,
		TotalNightMinutes
	);

	if (ElapsedSeconds >= NightLengthSeconds)
	{
		PassedMinutes = TotalNightMinutes;
	}

	OutHour24 = (FMath::Clamp(StartHour24, 0, 23) + (PassedMinutes / 60)) % 24;
	OutMinute = PassedMinutes % 60;
}

FString UElapsedTimeCounter::GetCurrentClockLabel() const
{
	int32 Hour24 = 0;
	int32 Minute = 0;
	GetCurrentClockTime(Hour24, Minute);

	const bool bPM = Hour24 >= 12;
	int32 Hour12 = Hour24 % 12;
	if (Hour12 == 0)
	{
		Hour12 = 12;
	}

	return FString::Printf(TEXT("%02d:%02d %s"), Hour12, Minute, bPM ? TEXT("PM") : TEXT("AM"));
}

void UElapsedTimeCounter::BroadcastUpdate()
{
	const float Progress = GetProgress();
	const int32 HourIndex = GetCurrentHourIndex();
	const int32 Hour24 = ResolveHour24(HourIndex);

	OnNightTimeUpdated.Broadcast(ElapsedSeconds, Progress, HourIndex, Hour24);
	UpdateClockOverlayText();

	if (HourIndex != LastHourIndex)
	{
		LastHourIndex = HourIndex;
		OnNightHourChanged.Broadcast(HourIndex, Hour24);
	}
}

void UElapsedTimeCounter::HandleNightCompleted()
{
	Completed = true;
	Running = false;

	OnNightCompleted.Broadcast();

	if (LoopNight)
	{
		ResetCounter(true);
	}
}

int32 UElapsedTimeCounter::ResolveHourIndex(float InElapsedSeconds) const
{
	const int32 SafeHours = FMath::Max(1, NightEndHour);

	if (NightLengthSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0;
	}

	if (InElapsedSeconds >= NightLengthSeconds)
	{
		return SafeHours;
	}

	const float Segment = NightLengthSeconds / static_cast<float>(SafeHours);
	const int32 Index = FMath::FloorToInt(InElapsedSeconds / Segment);
	return FMath::Clamp(Index, 0, SafeHours - 1);
}

int32 UElapsedTimeCounter::ResolveHour24(int32 HourIndex) const
{
	const int32 SafeStart = FMath::Clamp(StartHour24, 0, 23);
	return (SafeStart + HourIndex) % 24;
}

void UElapsedTimeCounter::EnsureClockOverlayWidget()
{
	if (ClockOverlayWidget || !ShowClockOverlay || !bEnabledForNight)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	ClockOverlayWidget = CreateWidget<UNightClockOverlayWidget>(PC, UNightClockOverlayWidget::StaticClass());
	if (ClockOverlayWidget)
	{
		ClockOverlayWidget->AddToViewport(5000);
		ClockOverlayWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UElapsedTimeCounter::RemoveClockOverlayWidget()
{
	if (ClockOverlayWidget)
	{
		ClockOverlayWidget->RemoveFromParent();
		ClockOverlayWidget = nullptr;
	}
}

void UElapsedTimeCounter::UpdateClockOverlayText()
{
	if (ClockOverlayWidget)
	{
		ClockOverlayWidget->SetClockText(GetCurrentClockLabel());
	}
}

void UElapsedTimeCounter::StartNextNight()
{
	ResetCounter(true);
}

int32 UElapsedTimeCounter::GetCurrentMinute() const
{
	int32 Hour24 = 0;
	int32 Minute = 0;
	GetCurrentClockTime(Hour24, Minute);
	return Minute;
}

int32 UElapsedTimeCounter::GetCurrentHour() const
{
	int32 Hour24 = 0;
	int32 Minute = 0;
	GetCurrentClockTime(Hour24, Minute);
	return Hour24;
}
