#include "poc/UI/UIResponsiveUtils.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/ContentWidget.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Containers/Map.h"

namespace PocUIResponsive
{
	void ApplyUniformRootScale(UUserWidget* Widget, const FVector2D& DesignResolution, float MinScale, float MaxScale)
	{
		if (!Widget)
		{
			return;
		}

		const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(Widget);
		if (ViewportSize.X <= KINDA_SMALL_NUMBER || ViewportSize.Y <= KINDA_SMALL_NUMBER
			|| DesignResolution.X <= KINDA_SMALL_NUMBER || DesignResolution.Y <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		const float UniformScale = FMath::Clamp(
			FMath::Min(ViewportSize.X / DesignResolution.X, ViewportSize.Y / DesignResolution.Y),
			MinScale,
			MaxScale);

		if (UWidget* RootWidget = Widget->GetRootWidget())
		{
			RootWidget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			RootWidget->SetRenderScale(FVector2D(UniformScale, UniformScale));
		}
	}

	void ApplyTextWrappingRecursive(UWidget* Widget, float WrapAt, int32 MinCharacters)
	{
		if (!Widget)
		{
			return;
		}

		if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
		{
			const FString CurrentText = TextBlock->GetText().ToString();
			if (CurrentText.Len() >= MinCharacters)
			{
				TextBlock->SetAutoWrapText(true);
				TextBlock->SetWrapTextAt(WrapAt);
			}
			return;
		}

		if (UContentWidget* ContentWidget = Cast<UContentWidget>(Widget))
		{
			ApplyTextWrappingRecursive(ContentWidget->GetContent(), WrapAt, MinCharacters);
		}

		if (UPanelWidget* PanelWidget = Cast<UPanelWidget>(Widget))
		{
			const int32 ChildCount = PanelWidget->GetChildrenCount();
			for (int32 ChildIndex = 0; ChildIndex < ChildCount; ++ChildIndex)
			{
				ApplyTextWrappingRecursive(PanelWidget->GetChildAt(ChildIndex), WrapAt, MinCharacters);
			}
		}
	}

	void ApplyTextWrappingToTree(UUserWidget* Widget, float ScreenWidthFraction, float MinWrapWidth, float MaxWrapWidth, int32 MinCharacters)
	{
		if (!Widget)
		{
			return;
		}

		const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(Widget);
		if (ViewportSize.X <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		const float WrapAt = FMath::Clamp(ViewportSize.X * ScreenWidthFraction, MinWrapWidth, MaxWrapWidth);
		ApplyTextWrappingRecursive(Widget->GetRootWidget(), WrapAt, MinCharacters);
	}

	bool ApplyResponsiveWidget(UUserWidget* Widget,
		const FVector2D& DesignResolution,
		float MinScale,
		float MaxScale,
		float ScreenWidthFraction,
		float MinWrapWidth,
		float MaxWrapWidth,
		int32 MinCharacters,
		bool bForce)
	{
		if (!Widget)
		{
			return false;
		}

		const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(Widget);
		if (ViewportSize.X <= KINDA_SMALL_NUMBER || ViewportSize.Y <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		static TMap<TWeakObjectPtr<UUserWidget>, FVector2D> LastViewportByWidget;
		TWeakObjectPtr<UUserWidget> Key(Widget);
		const FVector2D* LastViewport = LastViewportByWidget.Find(Key);
		if (!bForce && LastViewport && LastViewport->Equals(ViewportSize, 1.0f))
		{
			return false;
		}

		LastViewportByWidget.FindOrAdd(Key) = ViewportSize;

		ApplyUniformRootScale(Widget, DesignResolution, MinScale, MaxScale);
		ApplyTextWrappingToTree(Widget, ScreenWidthFraction, MinWrapWidth, MaxWrapWidth, MinCharacters);
		Widget->InvalidateLayoutAndVolatility();
		return true;
	}
}
