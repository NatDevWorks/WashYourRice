// SanityWidget.cpp
#include "SanityWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "SanityComponent.h"

void USanityWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// If already bound in BeginPlay, leave that binding
	if (SanityComp)
	{
		HandleSanityChanged(SanityComp->CurrentSanity);
		HandleSanityStateChanged(SanityComp->GetSanityState());
	}
}

void USanityWidget::BindToSanityComponent(USanityComponent* InComponent)
{
	if (!InComponent) return;

	if (SanityComp)
	{
		// unbind previous
		SanityComp->OnSanityChanged.RemoveDynamic(this, &USanityWidget::HandleSanityChanged);
		SanityComp->OnSanityStateChanged.RemoveDynamic(this, &USanityWidget::HandleSanityStateChanged);
	}

	SanityComp = InComponent;
	SanityComp->OnSanityChanged.AddDynamic(this, &USanityWidget::HandleSanityChanged);
	SanityComp->OnSanityStateChanged.AddDynamic(this, &USanityWidget::HandleSanityStateChanged);

	// Initialize visuals
	HandleSanityChanged(SanityComp->CurrentSanity);
	HandleSanityStateChanged(SanityComp->GetSanityState());
}

void USanityWidget::HandleSanityChanged(float NewSanity)
{
	if (!SanityComp) return;
	if (SanityProgressBar)
	{
		const float frac = SanityComp->GetSanityFraction();
		SanityProgressBar->SetPercent(frac);
	}
}

void USanityWidget::HandleSanityStateChanged(ESanityState NewState)
{
	if (!SanityStateText) return;
	FText StateText = FText::FromString(TEXT("Stable"));
	switch (NewState)
	{
	case ESanityState::Stable:   StateText = FText::FromString(TEXT("Stable")); break;
	case ESanityState::Shaken:   StateText = FText::FromString(TEXT("Shaken")); break;
	case ESanityState::Unstable: StateText = FText::FromString(TEXT("Unstable")); break;
	case ESanityState::Broken:   StateText = FText::FromString(TEXT("Broken")); break;
	}
	SanityStateText->SetText(StateText);
}
