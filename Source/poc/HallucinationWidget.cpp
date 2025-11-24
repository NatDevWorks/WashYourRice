// HallucinationWidget.cpp
#include "HallucinationWidget.h"
#include "TimerManager.h"
#include "Engine/World.h"

void UHallucinationWidget::ShowForDuration(float Duration)
{
	if (!IsInViewport())
	{
		AddToViewport(200); // high z-order so it overlays
	}
	SetVisibility(ESlateVisibility::Visible);

	// Cancel any existing hide timers
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(HideTimerHandle);
		if (Duration > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(HideTimerHandle, this, &UHallucinationWidget::HideOverlay, Duration, false);
		}
	}
}

void UHallucinationWidget::HideOverlay()
{
	RemoveFromParent();
}
