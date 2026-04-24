#include "poc/Screens/LoadingGameMode.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/PlayerController.h"
#include "poc/UI/UIResponsiveUtils.h"
#include "poc/Notification/GameNotificationWidget.h"

ALoadingGameMode::ALoadingGameMode()
{

	struct FCandidate
	{
		const TCHAR* Path;
	};
	static const FCandidate Candidates[] =
	{
		// Old location
		{ TEXT("/Game/Widgets/WBP_Loading") },
		// Common newer locations
		{ TEXT("/Game/Ui/UserInterface/WBP_Loading") },
		{ TEXT("/Game/Ui/UserInterface/WBP_LoadingScreen") },
		{ TEXT("/Game/UI/UserInterface/WBP_Loading") },
		{ TEXT("/Game/UI/UserInterface/WBP_LoadingScreen") },
	};

	for (const FCandidate& C : Candidates)
	{
		if (LoadingWidgetClass)
		{
			break;
		}
		ConstructorHelpers::FClassFinder<UUserWidget> Finder(C.Path);
		if (Finder.Succeeded())
		{
			LoadingWidgetClass = Finder.Class;
			UE_LOG(LogTemp, Log, TEXT("[LoadingGameMode] Resolved Loading widget: %s"), C.Path);
			break;
		}
	}

	if (!LoadingWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LoadingGameMode] Could not resolve loading widget class. Set LoadingWidgetClass in a BP child of LoadingGameMode."));
	}
}

void ALoadingGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC)
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeUIOnly());
	}

	if (LoadingWidgetClass)
	{
		LoadingWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), LoadingWidgetClass);
		if (LoadingWidgetInstance)
		{
			LoadingWidgetInstance->AddToViewport(9999);
			PocUIResponsive::ApplyUniformRootScale(LoadingWidgetInstance, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
			PocUIResponsive::ApplyTextWrappingToTree(LoadingWidgetInstance, 0.42f, 220.f, 720.f, 18);

			LoadingAudioNoteInstance = CreateWidget<UGameNotificationWidget>(GetWorld(), UGameNotificationWidget::StaticClass());
			if (LoadingAudioNoteInstance)
			{
				LoadingAudioNoteInstance->AddToViewport(10000);
				LoadingAudioNoteInstance->SetBottomCenterUsesBlackBackground(true);
				LoadingAudioNoteInstance->SetBottomCenterVerticalOffset(-59.f);
				LoadingAudioNoteInstance->ShowCenteredNormal(
					FText::FromString(TEXT("Playing with audio is recommended because enemy spawn cues and puzzle noises are important.")),
					0.f);
			}
			UE_LOG(LogTemp, Log, TEXT("[LoadingGameMode] Loading widget added to viewport."));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[LoadingGameMode] Failed to create loading widget instance."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[LoadingGameMode] LoadingWidgetClass is null; black screen likely. Fix by assigning widget class in the LoadingScreen map's GameMode (or BP child)."));
	}
}
