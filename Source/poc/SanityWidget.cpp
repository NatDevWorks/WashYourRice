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
		World->GetTimerManager().ClearTimer(BrokenBlinkTimerHandle);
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
			bLastSanityChangeWasDrain = true;
			FlashDamageColor();
		}
		else if (NewSanity > PreviousSanity)
		{
			bLastSanityChangeWasDrain = false;
			FlashHealColor();
		}
	}
	else
	{
		bLastSanityChangeWasDrain = false;
	}

	RefreshBrokenBlinkFromContext();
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
		SanityProgressBar->SetFillColorAndOpacity(GetIdleBarColor());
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
		SanityProgressBar->SetFillColorAndOpacity(GetIdleBarColor());
	}
}

void USanityWidget::HandleSanityStateChanged(ESanityState NewState)
{
	RefreshBrokenBlinkFromContext();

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

void USanityWidget::RefreshBrokenBlinkFromContext()
{
	if (!SanityComp)
	{
		SetBrokenBlinkActive(false);
		return;
	}

	const bool bBroken = (SanityComp->GetSanityState() == ESanityState::Broken);
	const bool bResting = SanityComp->IsRestingActive();
	const bool bShouldBlink = bBroken && bLastSanityChangeWasDrain && !bResting;
	SetBrokenBlinkActive(bShouldBlink);
}

void USanityWidget::SetBrokenBlinkActive(bool bActive)
{
	if (bBrokenBlinkActive == bActive)
	{
		return;
	}

	bBrokenBlinkActive = bActive;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bBrokenBlinkActive)
	{
		bBrokenBlinkVisiblePhase = true;
		const bool bAnyFlashActive =
			World->GetTimerManager().IsTimerActive(DamageFlashTimerHandle) ||
			World->GetTimerManager().IsTimerActive(HealFlashTimerHandle);
		if (SanityProgressBar && !bAnyFlashActive)
		{
			SanityProgressBar->SetRenderOpacity(1.0f);
			SanityProgressBar->SetFillColorAndOpacity(GetIdleBarColor());
		}

		const float BlinkInterval = FMath::Max(0.05f, BrokenBlinkIntervalSeconds);
		World->GetTimerManager().SetTimer(
			BrokenBlinkTimerHandle,
			this,
			&USanityWidget::ToggleBrokenBlink,
			BlinkInterval,
			true);
	}
	else
	{
		World->GetTimerManager().ClearTimer(BrokenBlinkTimerHandle);
		bBrokenBlinkVisiblePhase = true;
		if (SanityProgressBar)
		{
			SanityProgressBar->SetRenderOpacity(1.0f);
			SanityProgressBar->SetFillColorAndOpacity(DefaultBarColor);
		}
	}
}

void USanityWidget::ToggleBrokenBlink()
{
	if (!bBrokenBlinkActive || !SanityProgressBar)
	{
		return;
	}

	bBrokenBlinkVisiblePhase = !bBrokenBlinkVisiblePhase;
	UWorld* World = GetWorld();
	const bool bAnyFlashActive =
		World &&
		(World->GetTimerManager().IsTimerActive(DamageFlashTimerHandle) ||
		 World->GetTimerManager().IsTimerActive(HealFlashTimerHandle));
	if (!bAnyFlashActive)
	{
		SanityProgressBar->SetRenderOpacity(bBrokenBlinkVisiblePhase ? 1.0f : BrokenBlinkOffOpacity);
		SanityProgressBar->SetFillColorAndOpacity(GetIdleBarColor());
	}
}

FLinearColor USanityWidget::GetIdleBarColor() const
{
	return DefaultBarColor;
}