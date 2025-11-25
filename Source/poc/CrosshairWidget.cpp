#include "CrosshairWidget.h"
#include "Components/Image.h"

void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyBrush();
}

void UCrosshairWidget::ApplyBrush()
{
	if (!CrosshairImage) return;

	FSlateBrush Brush;
	Brush.SetResourceObject(CrosshairTexture);
	Brush.ImageSize = CrosshairSize;
	CrosshairImage->SetBrush(Brush);
}

void UCrosshairWidget::SetCrosshairVisible(bool bVisible)
{
	SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}
