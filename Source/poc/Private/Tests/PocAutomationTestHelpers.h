#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

#include "poc/BryceCharacter.h"

namespace PocAutomationTest
{
	static const FString TitleMapPath   = TEXT("/Game/Maps/TitleScreen");
	static const FString SplashMapPath  = TEXT("/Game/Maps/SplashScreen");
	static const FString LoadingMapPath = TEXT("/Game/Maps/LoadingScreen");
	static const FString MainMapPath    = TEXT("/Game/Maps/MainMap");

	inline UWorld* GetWorld()
	{
		return AutomationCommon::GetAnyGameWorld();
	}

	inline FString GetCurrentMapName(UWorld* World)
	{
		return World ? World->GetMapName() : FString();
	}

	inline int32 CountWidgetsInViewportOfClass(UWorld* World, UClass* WidgetClass)
	{
		if (!World || !WidgetClass)
		{
			return 0;
		}

		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, WidgetClass, false);

		int32 Count = 0;
		for (UUserWidget* Widget : Found)
		{
			if (IsValid(Widget) && Widget->IsInViewport())
			{
				++Count;
			}
		}
		return Count;
	}

	template <typename TWidget>
	inline TWidget* FindFirstWidgetInViewport(UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}

		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, TWidget::StaticClass(), false);

		for (UUserWidget* Widget : Found)
		{
			if (TWidget* Typed = Cast<TWidget>(Widget))
			{
				if (Typed->IsInViewport())
				{
					return Typed;
				}
			}
		}

		return nullptr;
	}

	template <typename TActorType>
	inline TActorType* FindFirstActor(UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}

		for (TActorIterator<TActorType> It(World); It; ++It)
		{
			return *It;
		}

		return nullptr;
	}

	inline bool GetBryceContext(FAutomationTestBase* Test, UWorld*& OutWorld, APlayerController*& OutPC, ABryceCharacter*& OutBryce)
	{
		OutWorld = GetWorld();
		if (!OutWorld)
		{
			Test->AddError(TEXT("No active automation world."));
			return false;
		}

		OutPC = UGameplayStatics::GetPlayerController(OutWorld, 0);
		if (!OutPC)
		{
			Test->AddError(TEXT("No PlayerController found."));
			return false;
		}

		OutBryce = Cast<ABryceCharacter>(UGameplayStatics::GetPlayerCharacter(OutWorld, 0));
		if (!OutBryce)
		{
			Test->AddError(TEXT("Player character is not ABryceCharacter."));
			return false;
		}

		return true;
	}
}

#endif
