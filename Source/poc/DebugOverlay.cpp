#include "DebugOverlay.h"

#include "Engine/Engine.h"
#include "HAL/PlatformMemory.h"
#include "Math/UnrealMathUtility.h"
#include "poc/GameFlow/NightFlowSubsystem.h"
#include "Engine/GameInstance.h"
#include "BryceCharacter.h"


UDebugOverlay::UDebugOverlay()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDebugOverlay::BeginPlay()
{
	Super::BeginPlay();
}

void UDebugOverlay::ClearOverlayLines() const
{
	if (!GEngine)
	{
		return;
	}
	
	GEngine->RemoveOnScreenDebugMessage(BaseMessageKey);
	
}

void UDebugOverlay::SetDevModeEnabled(bool bEnabled)
{
	bDevModeEnabled = bEnabled;
}

void UDebugOverlay::SetOverlayEnabled(bool bEnabled)
{

	bOverlayEnabled = bEnabled;

	if (!bOverlayEnabled)
	{
		ClearOverlayLines();
	}
}

void UDebugOverlay::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!GEngine)
	{
		return;
	}

	if (!bOverlayEnabled)
	{
		ClearOverlayLines();
		return;
	}

	const float InstantFPS = (DeltaTime > KINDA_SMALL_NUMBER) ? (1.0f / DeltaTime) : 0.0f;
	SmoothedFPS = FMath::FInterpTo(SmoothedFPS, InstantFPS, DeltaTime, 8.0f);

	const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
	const double UsedPhysicalMB = static_cast<double>(MemStats.UsedPhysical) / (1024.0 * 1024.0);
	const double UsedVirtualMB = static_cast<double>(MemStats.UsedVirtual) / (1024.0 * 1024.0);

	const TCHAR* DifficultyText = TEXT("Normal");

	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UNightFlowSubsystem* Flow = GI->GetSubsystem<UNightFlowSubsystem>())
			{
				switch (Flow->GetActiveDifficulty())
				{
				case EGameDifficulty::Easy:
					DifficultyText = TEXT("Easy");
					break;

				case EGameDifficulty::Hard:
					DifficultyText = TEXT("Hard");
					break;

				case EGameDifficulty::Normal:
				default:
					DifficultyText = TEXT("Normal");
					break;
				}
			}
		}
	}
	
	TArray<FString> Lines;

	Lines.Add(FString::Printf(TEXT("FPS: %.1f"), SmoothedFPS));
	Lines.Add(FString::Printf(TEXT("RAM (Physical): %.1f MB"), UsedPhysicalMB));
	Lines.Add(FString::Printf(TEXT("Memory (Virtual): %.1f MB"), UsedVirtualMB));
	Lines.Add(FString::Printf(TEXT("NoClip Mode: %s"), bDevModeEnabled ? TEXT("ENABLED") : TEXT("DISABLED")));
	if (const ABryceCharacter* Bryce = Cast<ABryceCharacter>(GetOwner()))
	{
		Lines.Add(FString::Printf(TEXT("God Mode: %s"), Bryce->IsGodModeEnabled() ? TEXT("ENABLED") : TEXT("DISABLED")));
	}
	Lines.Add(TEXT("Hint: use the Bypass buttons to skip puzzles or attacks"));
	Lines.Add(TEXT("Hint: N = NoClip, F12 = Toggle Debug Overlay"));
	Lines.Add(FString::Printf(TEXT("Difficulty: %s"), DifficultyText));

	if (bDevModeEnabled)
	{
		Lines.Add(TEXT("NoClip Controls: WASD = Fly"));
		Lines.Add(TEXT("NoClip Controls: Space = Up, LeftCtrl = Down"));
	}

	const FString OverlayText = FString::Join(Lines, TEXT("\n"));
	
	DrawLine(0, OverlayText, FColor::White);
}

void UDebugOverlay::DrawLine(int32 LineIndex, const FString& Text, const FColor& Color) const
{
	if (!GEngine)
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(
		BaseMessageKey + LineIndex,
		0.0f,
		Color,
		Text,
		false,
		FVector2D(1.0f, 1.0f)
	);
}
