#pragma once

#include "CoreMinimal.h"

class UUserWidget;
class UWidget;

namespace PocUIResponsive
{
	void ApplyUniformRootScale(UUserWidget* Widget, const FVector2D& DesignResolution = FVector2D(1920.f, 1080.f), float MinScale = 0.70f, float MaxScale = 1.0f);
	void ApplyTextWrappingToTree(UUserWidget* Widget, float ScreenWidthFraction = 0.55f, float MinWrapWidth = 220.f, float MaxWrapWidth = 900.f, int32 MinCharacters = 18);
	void ApplyTextWrappingRecursive(UWidget* Widget, float WrapAt, int32 MinCharacters = 18);
	bool ApplyResponsiveWidget(UUserWidget* Widget,
		const FVector2D& DesignResolution = FVector2D(1920.f, 1080.f),
		float MinScale = 0.70f,
		float MaxScale = 1.0f,
		float ScreenWidthFraction = 0.55f,
		float MinWrapWidth = 220.f,
		float MaxWrapWidth = 900.f,
		int32 MinCharacters = 18,
		bool bForce = false);
}
