//IC-SW.cpp
#include "SanityWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void USanityWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	//initialize visuals if already bound
	if (SanityComp)
	{
		HandleSanityChanged(SanityComp->CurrentSanity);
		HandleSanityStateChanged(SanityComp->GetSanityState());
	}
}

void USanityWidget::NativeDestruct()
{
	//unbind from sanity component
	if (SanityComp)
	{
		SanityComp->OnSanityChanged.RemoveDynamic(this, &USanityWidget::HandleSanityChanged);
		SanityComp->OnSanityStateChanged.RemoveDynamic(this, &USanityWidget::HandleSanityStateChanged);
	}
	
	Super::NativeDestruct();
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