#include "CrosshairWidget.h"

#include "EngineUtils.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetTree.h"

#include "RadarEnemy.h"
#include "JumpscareEnemy.h"

void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!EnemyIndicatorImage && WidgetTree)
	{
		if (UPanelWidget* RootPanel = Cast<UPanelWidget>(GetRootWidget()))
		{
			EnemyIndicatorImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("EnemyIndicatorImage_Auto"));
			if (EnemyIndicatorImage)
			{
				RootPanel->AddChild(EnemyIndicatorImage);
				if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(EnemyIndicatorImage->Slot))
				{
					CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
					CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
					CanvasSlot->SetPosition(FVector2D::ZeroVector);
					CanvasSlot->SetSize(EnemyIndicatorSize);
				}
			}
		}
	}

	ApplyBrush();
	UpdateDirectionalEnemyIndicator();
}

void UCrosshairWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (GetVisibility() == ESlateVisibility::Hidden || GetVisibility() == ESlateVisibility::Collapsed)
	{
		if (EnemyIndicatorImage)
		{
			EnemyIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
		}
		EnemyIndicatorAccumSeconds = 0.f;
		return;
	}

	EnemyIndicatorAccumSeconds += InDeltaTime;
	if (EnemyIndicatorAccumSeconds < FMath::Max(0.01f, EnemyIndicatorUpdateIntervalSeconds))
	{
		return;
	}

	EnemyIndicatorAccumSeconds = 0.f;
	UpdateDirectionalEnemyIndicator();
}

void UCrosshairWidget::ApplyBrush()
{
	if (CrosshairImage)
	{
		FSlateBrush CrosshairBrush;
		CrosshairBrush.SetResourceObject(CrosshairTexture);
		CrosshairBrush.ImageSize = CrosshairSize;
		CrosshairImage->SetBrush(CrosshairBrush);
	}

	if (EnemyIndicatorImage)
	{
		FSlateBrush IndicatorBrush;
		IndicatorBrush.SetResourceObject(EnemyIndicatorTexture);
		IndicatorBrush.ImageSize = EnemyIndicatorSize;
		EnemyIndicatorImage->SetBrush(IndicatorBrush);
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(EnemyIndicatorImage->Slot))
		{
			CanvasSlot->SetSize(EnemyIndicatorSize);
		}
		EnemyIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
	}
}

AActor* UCrosshairWidget::FindNearestEnemy() const
{
	UWorld* World = GetWorld();
	APawn* OwnerPawn = GetOwningPlayerPawn();
	if (!World || !OwnerPawn)
	{
		return nullptr;
	}

	const FVector PlayerLocation = OwnerPawn->GetActorLocation();
	AActor* NearestEnemy = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();

	for (TActorIterator<ARadarEnemy> It(World); It; ++It)
	{
		ARadarEnemy* Enemy = *It;
		if (!IsValid(Enemy))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(PlayerLocation, Enemy->GetActorLocation());
		if (DistSq < BestDistanceSq)
		{
			BestDistanceSq = DistSq;
			NearestEnemy = Enemy;
		}
	}

	for (TActorIterator<AJumpscareEnemy> It(World); It; ++It)
	{
		AJumpscareEnemy* Enemy = *It;
		if (!IsValid(Enemy))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(PlayerLocation, Enemy->GetActorLocation());
		if (DistSq < BestDistanceSq)
		{
			BestDistanceSq = DistSq;
			NearestEnemy = Enemy;
		}
	}

	return NearestEnemy;
}

void UCrosshairWidget::UpdateDirectionalEnemyIndicator()
{
	if (!EnemyIndicatorImage || !EnemyIndicatorTexture)
	{
		return;
	}

	APawn* OwnerPawn = GetOwningPlayerPawn();
	AActor* Enemy = FindNearestEnemy();
	if (!OwnerPawn || !Enemy)
	{
		EnemyIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	FVector ToEnemy = Enemy->GetActorLocation() - OwnerPawn->GetActorLocation();
	ToEnemy.Z = 0.f;

	if (ToEnemy.IsNearlyZero())
	{
		EnemyIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	ToEnemy.Normalize();

	const FRotator ViewRotation = OwnerPawn->GetViewRotation();
	FVector ViewForward = ViewRotation.Vector();
	ViewForward.Z = 0.f;
	if (!ViewForward.Normalize())
	{
		ViewForward = OwnerPawn->GetActorForwardVector();
		ViewForward.Z = 0.f;
		if (!ViewForward.Normalize())
		{
			EnemyIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
			return;
		}
	}

	const FVector ViewRight = FVector::CrossProduct(FVector::UpVector, ViewForward).GetSafeNormal();
	const float DotForward = FVector::DotProduct(ViewForward, ToEnemy);
	const float DotRight = FVector::DotProduct(ViewRight, ToEnemy);
	const float AngleRadians = FMath::Atan2(DotRight, DotForward);

	const FVector2D Offset(
		FMath::Sin(AngleRadians) * EnemyIndicatorDistance,
		-FMath::Cos(AngleRadians) * EnemyIndicatorDistance
	);

	EnemyIndicatorImage->SetRenderTranslation(Offset);
	EnemyIndicatorImage->SetRenderTransformAngle(FMath::RadiansToDegrees(AngleRadians) + EnemyIndicatorAngleOffsetDegrees);
	EnemyIndicatorImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCrosshairWidget::SetCrosshairVisible(bool bVisible)
{
	SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}
