//IC-SW.cpp
#include "SanityWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "TimerManager.h"
#include "Engine/World.h"

void USanityWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (SanityProgressBar)
	{
		DefaultBarColor = SanityProgressBar->GetFillColorAndOpacity();
	}

	if (SanityComp)
	{
		PreviousSanity = SanityComp->CurrentSanity;
		HandleSanityChanged(SanityComp->CurrentSanity);
		HandleSanityStateChanged(SanityComp->GetSanityState());
	}
}

void USanityWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealEffectTimerHandle);
		World->GetTimerManager().ClearTimer(DamageFlashTimerHandle);
		World->GetTimerManager().ClearTimer(HealFlashTimerHandle);
	}
	if (SanityComp)
	{
		SanityComp->OnSanityChanged.RemoveDynamic(this, &USanityWidget::HandleSanityChanged);
		SanityComp->OnSanityStateChanged.RemoveDynamic(this, &USanityWidget::HandleSanityStateChanged);
	}
	Super::NativeDestruct();
}

void USanityWidget::PlayRevealEffect()
{
	SetRenderScale(FVector2D(1.55f, 1.55f));
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(RevealEffectTimerHandle);
		World->GetTimerManager().SetTimer(
			RevealEffectTimerHandle,
			this,
			&USanityWidget::EndRevealEffect,
			0.2f,
			false);
	}
}

void USanityWidget::EndRevealEffect()
{
	SetRenderScale(FVector2D(1.f, 1.f));
}

void USanityWidget::BindToSanityComponent(USanityComponent* InComponent)
{
	if (!InComponent)
	{
		return;
	}

	//unbind from previous
	if (SanityComp)
	{
		SanityComp->OnSanityChanged.RemoveDynamic(this, &USanityWidget::HandleSanityChanged);
		SanityComp->OnSanityStateChanged.RemoveDynamic(this, &USanityWidget::HandleSanityStateChanged);
	}

	//bind to new
	SanityComp = InComponent;
	SanityComp->OnSanityChanged.AddDynamic(this, &USanityWidget::HandleSanityChanged);
	SanityComp->OnSanityStateChanged.AddDynamic(this, &USanityWidget::HandleSanityStateChanged);

	//initialize vis
	HandleSanityChanged(SanityComp->CurrentSanity);
	HandleSanityStateChanged(SanityComp->GetSanityState());
}

void USanityWidget::HandleSanityChanged(float NewSanity)
{
	if (!SanityComp || !SanityProgressBar)
	{
		return;
	}

	const float Fraction = SanityComp->GetSanityFraction();
	SanityProgressBar->SetPercent(Fraction);

	if (PreviousSanity >= 0.f)
	{
		if (NewSanity < PreviousSanity)
		{
			FlashDamageColor();
		}
		else if (NewSanity > PreviousSanity)
		{
			FlashHealColor();
		}
	}
	PreviousSanity = NewSanity;
}

void USanityWidget::FlashDamageColor()
{
	if (!SanityProgressBar) return;

	SanityProgressBar->SetFillColorAndOpacity(DamageFlashColor);

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DamageFlashTimerHandle);
		World->GetTimerManager().SetTimer(
			DamageFlashTimerHandle,
			this,
			&USanityWidget::EndDamageFlash,
			DamageFlashDurationSeconds,
			false);
	}
}

void USanityWidget::EndDamageFlash()
{
	if (SanityProgressBar)
	{
		SanityProgressBar->SetFillColorAndOpacity(DefaultBarColor);
	}
}

void USanityWidget::FlashHealColor()
{
	if (!SanityProgressBar) return;

	SanityProgressBar->SetFillColorAndOpacity(HealFlashColor);

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(HealFlashTimerHandle);
		World->GetTimerManager().SetTimer(
			HealFlashTimerHandle,
			this,
			&USanityWidget::EndHealFlash,
			HealFlashDurationSeconds,
			false);
	}
}

void USanityWidget::EndHealFlash()
{
	if (SanityProgressBar)
	{
		SanityProgressBar->SetFillColorAndOpacity(DefaultBarColor);
	}
}

void USanityWidget::HandleSanityStateChanged(ESanityState NewState)
{
	if (!SanityStateText)
	{
		return;
	}
	
	FText StateText;
	switch (NewState)
	{
	case ESanityState::Stable:
		StateText = FText::FromString(TEXT("Stable"));
		break;
	case ESanityState::Shaken:
		StateText = FText::FromString(TEXT("Shaken"));
		break;
	case ESanityState::Unstable:
		StateText = FText::FromString(TEXT("Unstable"));
		break;
	case ESanityState::Broken:
		StateText = FText::FromString(TEXT("Broken"));
		break;
	default:
		StateText = FText::FromString(TEXT("Unknown"));
		break;
	}
	
	SanityStateText->SetText(StateText);
}