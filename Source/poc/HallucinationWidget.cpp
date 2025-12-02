//IC-HW.cpp
#include "HallucinationWidget.h"
#include "TimerManager.h"
#include "Engine/World.h" //

void UHallucinationWidget::ShowForDuration(float Duration)
{
	if (!IsInViewport())
	{
		AddToViewport(200); //high Z-order
	}
	
	SetVisibility(ESlateVisibility::Visible);

	//cancel existing hide timers
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(HideTimerHandle);
		
		if (Duration > 0.f)
		{
			World->GetTimerManager().SetTimer(HideTimerHandle, this, &UHallucinationWidget::HideOverlay, Duration, false);
		}
	}
}

void UHallucinationWidget::HideOverlay()
{
	SetVisibility(ESlateVisibility::Hidden);
	RemoveFromParent();
}

void UHallucinationWidget::NativeDestruct()
{
	//clean up timer
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(HideTimerHandle);
	}
	
	Super::NativeDestruct();
}